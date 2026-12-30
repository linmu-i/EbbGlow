# EbbGlow 视觉小说脚本层

> 本文档描述 `EbbGlow/include/EbbGlow/VisualNovel/Script` 当前提供给 Lua 的接口和约定。
> 当前代码只提供“宿主驱动的脚本原语”和资源句柄创建；脚本运行时（PC/语句调度）、存读档和按钮回调尚未实现。

## 1. 文件与职责

| 文件 | 职责 |
| --- | --- |
| `Script/InitScript.h/.cpp` | `LuaState` 封装、`InitScript`、`ImportVN`（建立 `ebbglow` 模块表） |
| `Script/Utility.h/.cpp` | 脚本层公共辅助：取 `Context`、`LuaError`、读取 options 字段、写组件 |
| `Script/World.h/.cpp` | `ebbglow.world.GetNewId`（`DeleteUnit` 已声明但尚未实现/注册） |
| `Script/YUI.h/.cpp` | `ebbglow.yui`：YUI 组件的创建、父子挂接、数据设置 |
| `Script/Log.h/.cpp` | `ebbglow.log`：日志函数 |
| `Script/RevealTextBox.h/.cpp` | `ebbglow.revealTextBox`：创建、重置、追加 |
| `Script/Resources.h/.cpp` | `ebbglow.resources`：资源句柄、`__gc` 元表和 `InitResources` |
| `Type/Context.h` | `Context { world, virtualCanvas, defaultFont }` |

宿主必须先调用 `ui::yui::ApplyYUI(world)`；用到 RevealTextBox 时还要调用
`visualnovel::ApplyRevealTextBox(world)`。`InitScript` 自己不会负责注册这些组件池和系统。

Lua 入口统一挂在全局 `ebbglow` 表下：

| 模块 | 函数 |
| --- | --- |
| `ebbglow.world` | `GetNewId` |
| `ebbglow.log` | `Debug`, `Info`, `Warning`, `Error` |
| `ebbglow.yui` | 去掉 `YUI` 前缀的组件/设置函数（`CreateTextBox`、`SetPosition` 等） |
| `ebbglow.revealTextBox` | `Create`, `Reset`, `Append` |
| `ebbglow.resources` | `CreateTexture`, `CreateDynamicFont`, `CreateMusic` |

## 2. 初始化、生命周期与宿主驱动

```cpp
visualnovel::Context ctx{ .world = &world, .defaultFont = dyFont };
auto L = visualnovel::script::InitScript(ctx);

auto* co = lua_newthread(L.get());
int coRef = luaL_ref(L.get(), LUA_REGISTRYINDEX); // 需要时为协程保留 registry 引用

if (luaL_loadfile(co, "script/main.lua") != LUA_OK)
{
    // lua_tostring(co, -1) 是错误信息
}

int nres = 0;
int status = lua_resume(co, nullptr, 0, &nres);
// LUA_OK / LUA_YIELD 正常；其他状态用 lua_tostring(co, -1) 取错误
```

- `InitScript` 会：
  - 创建 Lua 状态（失败时记录 Error 日志）；
  - 分配并创建 `ctx.virtualCanvas` 实体（只有 `TransformCom`、`ControlCom`、`ViewPortCom`）；
  - 调用 `ImportVN` 建立 `ebbglow` 模块表，并把 `Context*` 以 lightuserdata 形式存入 Lua registry；`InitResources` 注册资源模块和元表；
  - 只打开 `coroutine` 标准库（`luaL_requiref(L, "coroutine", luaopen_coroutine, 1)`）；
  - 记录一条 `InitScript: Lua state initialized.` 的 Info 日志。
- **`InitScript` 不会执行任何脚本**。它只返回主 `lua_State`，需要宿主自己创建协程、`luaL_loadfile`、`lua_resume`。
- 当前 `Test/src/Test.cpp` 只是一个临时宿主：脚本加载到一个协程，启动时 `lua_resume` 一次；窗口上有一个全屏不可见按钮，点击时回调里再 `lua_resume`。
- `Context` 里的 `world` 指针必须有效，且生命周期要长于 Lua 状态：`lua_close` 会跑终结器，之后才销毁 `Context`。
- `LuaState` 是只可移动的 RAII；析构时调用 `lua_close`。协程由主状态持有，`lua_close(L)` 会一并释放，无需单独关闭协程。
- 目前只打开 `coroutine` 库。**没有** `base`、`table`、`string`、`math`、`utf8`、`io`、`os`、`package`、`debug`。因此脚本里没有
  `print`、`pcall`、`error`、`assert`、`type`、`tostring`、`tonumber`、`pairs`、`string.format` 等。
  需要时在 `InitScript` 里用 `luaL_requiref` / `luaL_openlibs` 自行打开。
- `Context` 现在存放在 Lua registry 中，脚本不可见。脚本层额外暴露的全局入口只有 `ebbglow` 表；模块里的函数可以被脚本覆盖，注意不要意外改写。

## 3. 通用约定

### 3.1 options 表

大多数函数接收一个 options 表：

- `ebbglow.yui.Create*Com(id, options?)`：options 可以省略/为 `nil`，使用默认值；如果既不是表也不是 `nil` 会报 Lua 错误。
- `ebbglow.yui.Set*(id, options)`：options 必须是表，否则报 Lua 错误。
- 未知字段会被忽略。
- 字段缺失或值为 `nil`：创建时使用默认值，设置时保持原值不变。
- 数字/字符串/颜色/实体字段类型不对时：记录一条 **Warning**，按“未提供”处理（不报错）。
- `layer` 字段类型或取值不对、`panelId` 缺失、组件不存在、id 不是整数等契约错误：记录 **Error** 并抛 Lua 错误。

### 3.2 实体 id

- 实体 id 是从 `ebbglow.world.GetNewId()` 或打包创建函数返回的**整数**；脚本侧只应保证它是整数。不要把它转成浮点数。
- 实体 id 是当前这一次运行内的句柄。Lua 里存 entity 不能作为长期存档数据；跨存档引用将来应使用逻辑名
  （目前没有逻辑名接口）。
- `ebbglow.world.GetNewId()` 只分配 id，不创建任何组件；不创建组件的 id 就是一个不可见的空实体。目前 Lua 没有删除实体的接口。

### 3.3 颜色

颜色字段接受两种写法：

```lua
textColor = 0xffff80ff              -- 0xRRGGBBAA
textColor = { r = 255, g = 128, b = 0, a = 255 }
```

表的 `a` 省略时为 255；每个分量限制在 0..255。

### 3.4 Rect

矩形表字段为 `x`、`y`、`width`、`height`，缺失的分量按 0 处理。

可选矩形字段（`ControlCom.interactiveArea`、`ViewPortCom.rect`）在两个层级上有不同含义：

- 创建时：缺失或 `nil` 表示“没有这个可选值”；`bool`（目前不区分 true/false）也得到空值；表表示设置。
- 设置时：
  - 字段缺失或 `nil` → **保持原值不变**
  - 字段为 `bool`（目前不区分 true/false）→ **清成空（nullopt）**
  - 字段为表 → 设置为该矩形
  - 其他类型 → Warning，保持原值不变

这是为了区分“没有写这个字段”和“显式清空”；Lua 表无法区分“键不存在”和“键值为 nil”。

### 3.5 写入时机

- `getWaitAdd` 查到组件（同一帧刚创建、还没进池）时，创建和修改的组件数据会留在待添加缓冲区，下一次
  `World2D::update()` 时随实体一起进入双缓冲池。设置函数遵循同样的规则：先查 `waitAdd`，否则写 `inactive()` 池。
- 对已经进池的实体，`ebbglow.yui.Set*` 写的是 `inactive()`（写池）；本帧的系统仍然读 `active()`，**下一帧**才看到修改。
- 因此应由宿主在合适的时机调用 `lua_resume`：当前测试是在按钮回调（系统阶段）里 resume；初始化首帧前也只会操作
  还在 `waitAdd` 里的对象。如果宿主在 `World2D::update()` 之外对已经进池的实体调用 setter，写入可能在下次 `sync`
  时被覆盖，这一点由宿主保证。

## 4. API 参考

所有脚本函数都在 `ebbglow` 表下；Lua 名称 = 模块 + 去掉 C++ 前缀后的函数名（区分大小写）。Lua 报错信息里仍显示 C++ 注册名（例如 `YUISetTransform: ...`）。

### 4.1 World

#### `ebbglow.world.GetNewId() -> integer`

分配一个新的实体 id。不创建组件。

### 4.2 Logging

#### `ebbglow.log.Debug(msg)` / `ebbglow.log.Info(msg)` / `ebbglow.log.Warning(msg)` / `ebbglow.log.Error(msg)`

- `msg` 通过 `luaL_checkstring` 转成字符串；不能转成字符串的参数会直接抛 Lua 错误（不会经过 `LuaError` 记日志）。
- 内部调用 `utils::WriteLog`，再走 raylib 的 `TraceLog`；等级前缀由 raylib 输出，时间戳由 EbbGlow 日志系统输出。
- 日志等级由 C++ 侧 `utils::SetLogLevel` 控制，默认 Info；Debug 默认不显示。
- C++ 侧的格式化日志接口见 `EbbGlow/Utils/Log.h`（`PrintLog` / `WriteLog`）。

### 4.3 YUI 基础组件

这些函数都只创建**目标组件**，不创建实体、不创建其他组件。第一个参数是已有的 `id`，返回 0。

| 函数 | options 字段及默认值 |
| --- | --- |
| `ebbglow.yui.CreateTransformCom(id, options?)` | `x=0`, `y=0`, `pivotX=0`, `pivotY=0`, `rotation=0`（弧度）, `scale=1` |
| `ebbglow.yui.CreateControlCom(id, options?)` | `interactiveArea`（可选 Rect）, `isActive=true`, `isVisible=true` |
| `ebbglow.yui.CreateViewPortCom(id, options?)` | `rect`（可选 Rect） |
| `ebbglow.yui.CreateLayerCom(id, options?)` | 若第二参数是数字，直接作为 priority，layer 为 UI 层；若为表：`priority=0`, `layer="ui"`（可取 `"ui"` / `"units"`）；省略时默认 UI 层、priority 0 |
| `ebbglow.yui.CreateTextBoxCom(id, options?)` | `text=""`, `textSize`（别名 `fontSize`）=32, `spacing=3`, `textColor`（别名 `color`）=白色；字体固定为 `Context.defaultFont` |
| `ebbglow.yui.CreateScrollContainerCom(id, options)` | `panelId`（**必填**，整数实体 id）、`direction`（`"vertical"` 默认 / `"horizontal"`，也接受整数 0=vertical、1=horizontal）、`height`, `maxOffsetY`, `minOffsetY`, `offsetY`, `width`, `maxOffsetX`, `minOffsetX`, `offsetX`（均默认 0）、`speed=1.0` |

`ebbglow.yui.CreateScrollContainerCom` 只创建 `ScrollContainer` 组件本身，不创建 Transform/Control/ViewPort/Layer；通常应配合
`ebbglow.yui.Create*Com` 或使用打包函数。

别名同时出现时，`textSize` 优先于 `fontSize`，`textColor` 优先于 `color`。

父节点字段（`parent`）不在这里传入，由下面的 Attach 函数设置。

#### `ebbglow.yui.TransformAttachTo(child, parent)` / `ebbglow.yui.ControlAttachTo(child, parent)` / `ebbglow.yui.ViewPortAttachTo(child, parent)`

把对应组件的 `parent` 字段设为 `parent` 实体的 id。三个组件各自维护父链，通常三个都要调用。

- Attach 会在 `inactive()` 和 `waitAdd` 中查找子组件，所以同一帧创建后立刻 Attach 也是有效的。
- 找不到子组件时底层函数会静默返回，**不会**抛 Lua 错误；`parent` 是否存在也不校验。
- 不提供 `LayerAttachTo`（LayerCom 没有父链）。

### 4.4 YUI 打包创建

打包函数会分配新实体 id，创建 Transform/Control/ViewPort/Layer 以及目标组件，把 Transform/Control/ViewPort
挂接到 `parent`（默认 `Context.virtualCanvas`），并返回新 id。

#### `ebbglow.yui.CreateTextBox(options?) -> integer`

options 是上面组件字段的并集，另外支持 `parent`（实体 id，默认 `Context.virtualCanvas`）：

- Transform：`x`, `y`, `pivotX`, `pivotY`, `rotation`, `scale`
- Control：`interactiveArea`, `isActive`, `isVisible`
- ViewPort：`rect`
- Layer：`priority`, `layer`
- TextBox：`text`, `textSize` / `fontSize`, `spacing`, `textColor` / `color`
- `parent`

字体取 `Context.defaultFont`。没有 `width`/`height` 之类的简写；需要交互区域请用 `interactiveArea` 表。

#### `ebbglow.yui.CreateScrollContainer(options?) -> integer`

与 `ebbglow.yui.CreateTextBox` 相同的基类 options，加上：
`panelId`（**必填**）、`direction`、`height`、`maxOffsetY`、`minOffsetY`、`offsetY`、`width`、`maxOffsetX`、`minOffsetX`、`offsetX`、`speed`。

`panelId` 指向的实体**必须**拥有 `TransformCom`：`ScrollContainerSystem` 会直接写它的 position，缺少会在下一帧空指针崩溃。
如果还想让 ScrollContainer 实体自己的 `interactiveArea` / `rect` 作用于内容，panel 还应拥有空的 `ControlCom`、`ViewPortCom`，
并通过 Attach 把这三条链挂到 ScrollContainer 实体下面。`panelId` 只校验“不是 InvalidEntity”，不校验面板是否存在或拥有这些组件。

这是底层组件：panel 的创建、挂接和内容绑定都由脚本自己完成；更方便的滚动列表封装（例如 ScrollList）尚未实现。

### 4.5 YUI 数据设置（部分更新）

所有 `ebbglow.yui.Set*` 都要求实体上对应的组件存在，否则记录 Error 并抛 Lua 错误。options 必须为表；未提供的字段保持不变。
设置写入 `waitAdd`（同帧新建）否则写 `inactive()`，下一帧生效。

| 函数 | 可更新字段 |
| --- | --- |
| `ebbglow.yui.SetTransform(id, options)` | `x`, `y`, `pivotX`, `pivotY`, `rotation`, `scale` |
| `ebbglow.yui.SetControl(id, options)` | `interactiveArea`（表设置 / `bool` 清空）、`isActive`, `isVisible` |
| `ebbglow.yui.SetViewPort(id, options)` | `rect`（表设置 / `bool` 清空） |
| `ebbglow.yui.SetLayer(id, options)` | `priority`, `layer`（`"ui"` / `"units"`） |
| `ebbglow.yui.SetTextBox(id, options)` | `text`, `textSize` / `fontSize`, `spacing`, `textColor` / `color` |
| `ebbglow.yui.SetScrollContainer(id, options)` | `panelId`（不能设为 InvalidEntity）、`direction`, `height`, `maxOffsetY`, `minOffsetY`, `offsetY`, `width`, `maxOffsetX`, `minOffsetX`, `offsetX`, `speed` |

布尔字段按 Lua 真值处理；`interactiveArea`/`rect` 省略或 `nil` 表示不动原值。注意这两个可选 Rect 字段目前传**任何 bool** 都会清空，不是只有 `false` 才清空。

便捷设置函数：

| 函数 | 等价操作 |
| --- | --- |
| `ebbglow.yui.SetPosition(id, x, y)` | 设置 `TransformCom.transform.position`；x、y 必须是数字 |
| `ebbglow.yui.SetVisible(id, visible)` | 设置 `ControlCom.isVisible`（按 Lua 真值） |
| `ebbglow.yui.SetActive(id, active)` | 设置 `ControlCom.isActive`（按 Lua 真值） |
| `ebbglow.yui.SetText(id, text)` | 设置 `TextBox.text`；text 必须是字符串 |

### 4.6 RevealTextBox

#### `ebbglow.revealTextBox.Create(table) -> integer` 或 `ebbglow.revealTextBox.Create(x, y, width, fontSize, priority) -> integer`

创建一个 RevealTextBox 实体并返回 id。它包含 Transform/Control/ViewPort/Layer/RevealTextBox，并挂到
`Context.virtualCanvas`。

- 表形式字段：`x`, `y`, `width`, `fontSize`, `priority`；通过 `lua_gettop(L) == 1` 判断是否为表形式。
- 位置参数形式：`x, y, width, fontSize, priority`。
- `width` 是自动换行的行宽（内部 `lineWidth`），不是控件宽度。
- 字体固定为 `Context.defaultFont`；构造时的参数固定为 `lineGap=5`、`spacing=1`、`speed=2000`、`textColor=白色`。

#### `ebbglow.revealTextBox.Reset(id, text)` / `ebbglow.revealTextBox.Append(id, text)`

重置/追加 RevealTextBox 文本。`text` 必须是字符串；找不到组件时抛 Lua 错误。写入逻辑同样先 `waitAdd` 后
`inactive()`。

### 4.7 Resources

`InitResources` 创建 `ebbglow.resources` 子表，以及三个用于 userdata 的 metatable：
`ebbglow.resources.texture`、`ebbglow.resources.dynamicFont`、`ebbglow.resources.music`。

它们只负责 `__gc`：Lua GC 时对 userdata 里的资源对象调用析构，释放 GPU/音频或字体数据。返回的是不透明 userdata；
目前还没有把贴图/字体传给 YUI 或播放音乐的上层接口。

#### `ebbglow.resources.CreateTexture(path) -> userdata`

加载贴图。`path` 必须是字符串；失败时先打印带路径的 Error 日志，再抛 `Fail to load texture.`（`LuaError` 会附脚本位置）。
metatable 在有效性检查前已经设置，所以失败路径里的 userdata 也会被 GC 正常析构。

#### `ebbglow.resources.CreateDynamicFont(path, size?) -> userdata`

加载动态字体（当前固定 SDF 类型）。

- `path`：字体文件路径。
- `size`：可选；整数像素字号，`"low"` = 32，`"high"` = 96，默认 64。
- 线程池当前取 `Context.world->getThreadPool()`；为空时字形同步生成。后续可能改为使用外部 TP。
- 失败时打印带路径的日志并抛 `Fail to load dyfont.`。

#### `ebbglow.resources.CreateMusic(path) -> userdata`

加载音乐流（需要先初始化音频设备；`ebbglow::Init` 会做这件事）。失败时打印带路径的日志并抛 Lua 错误。

资源没有缓存/去重：同一路径调用两次会创建两份底层资源。ImageBox、TextBox 字体、音乐播放等使用这些句柄的上层接口尚未实现。

## 5. 示例

### 5.1 打包创建并设置

```lua
local id = ebbglow.yui.CreateTextBox({
    x = 100, y = 100,
    priority = 80,
    text = "hello",
    textSize = 36,
    textColor = { r = 255, g = 255, b = 255, a = 255 },
    interactiveArea = { x = 0, y = 0, width = 300, height = 60 }
})

ebbglow.yui.SetPosition(id, 160, 260)
ebbglow.yui.SetTextBox(id, { text = "world", fontSize = 42, color = 0xffff00ff })
ebbglow.yui.SetVisible(id, false)
ebbglow.yui.SetVisible(id, true)
```

### 5.2 底层组装并挂接

```lua
local parent = ebbglow.world.GetNewId()
ebbglow.yui.CreateTransformCom(parent, { x = 100, y = 100 })
ebbglow.yui.CreateControlCom(parent)
ebbglow.yui.CreateViewPortCom(parent)

local child = ebbglow.world.GetNewId()
ebbglow.yui.CreateTransformCom(child, { x = 20, y = 20 })
ebbglow.yui.CreateControlCom(child)
ebbglow.yui.CreateViewPortCom(child)
ebbglow.yui.CreateLayerCom(child, 90)
ebbglow.yui.CreateTextBoxCom(child, { text = "child" })

ebbglow.yui.TransformAttachTo(child, parent)
ebbglow.yui.ControlAttachTo(child, parent)
ebbglow.yui.ViewPortAttachTo(child, parent)

ebbglow.yui.SetPosition(parent, 300, 100)   -- child 最终位置 (320,120)
```

### 5.3 ScrollContainer

```lua
local panel = ebbglow.world.GetNewId()
ebbglow.yui.CreateTransformCom(panel)
ebbglow.yui.CreateControlCom(panel)
ebbglow.yui.CreateViewPortCom(panel)

local sc = ebbglow.yui.CreateScrollContainer({
    panelId = panel,
    x = 100, y = 100,
    rect = { x = 0, y = 0, width = 400, height = 300 },
    interactiveArea = { x = 0, y = 0, width = 400, height = 300 },
    direction = "vertical",
    minOffsetY = -600, maxOffsetY = 0,
    speed = 40
})

-- panel 是 ScrollContainer 的内容面板，必须挂到 scroll 实体下面
ebbglow.yui.TransformAttachTo(panel, sc)
ebbglow.yui.ControlAttachTo(panel, sc)
ebbglow.yui.ViewPortAttachTo(panel, sc)

-- 内容再挂到 panel；打包创建时用 parent 选项即可
local label = ebbglow.yui.CreateTextBox({ parent = panel, text = "item" })
```

### 5.4 错误处理

Lua 侧的 `LuaError` 先写 Error 日志，再以带脚本位置的消息 `lua_error`：

```
ERROR: ... script/main.lua:178: YUISetTransform: TransformCom not found.
```

错误会抛回最近的保护调用（`lua_resume` 或 `lua_pcall`）。可以用嵌套协程捕获（当前没有 `pcall`）：

```lua
local co = coroutine.create(function() ebbglow.yui.SetTransform(emptyId, { x = 1 }) end)
local ok, err = coroutine.resume(co)
if not ok then ebbglow.log.Info("caught: " .. err) end
```

宿主的 `lua_resume` 若也记录错误，会看到同样内容的第二条日志；是否保留由宿主决定。

## 6. 扩展脚本层（C++）

公共辅助都在 `Script/Utility.h`：

- `GetContext(L)`：从 Lua registry 的 `Context` key 取 `Context&`；无效时 `LuaError`。
- `LuaError(L, message)`：写 Error 日志并 `lua_error`，错误串带 `luaL_where(L, 1)` 的位置。
  - 它用 `longjmp` 退出，调用时栈上的 C++ 非平凡局部对象不会析构。校验和抛错应放在构造 `std::string` 等对象之前，
    或者在抛错前手动销毁/离开其作用域。
  - 位置是**直接调用方**的 Lua 位置；经过 Lua 包装函数时，行号会指向包装函数内部。
- `GetEntityArg(L, idx)`：整型实参校验并生成 `core::entity`。
- `PushEmptyOptionsTable(L)`：options 为 `nil` 时压入空表。
- `ReadNumberField` / `ReadBoolField` / `ReadStringField` / `ReadColorField` / `ReadEntityField`：返回
  `std::optional`；缺失/`nil` 或类型错误时返回空（类型错误会 Warning）。
- `ReadRectField`：直接返回 `Rect`；`ReadRectOptField`：返回 `std::optional<std::optional<Rect>>`，外层空 =
  不修改，外层有值内层空 = 清空，外层有值内层有值 = 设置。
- `GetWritableComponent<T>(world, id)`：先找 `waitAdd`，再找 `inactive()` 写池。

新增一个 Lua 函数时：

1. 在对应的 `Script/*.h` 声明 `int Foo(lua_State* L);`，在 `*.cpp` 实现。
2. 在 `InitScript.cpp` 对应模块的 `luaL_Reg` 数组里加 `{"Foo", Foo}`；资源函数加在 `Resources.cpp` 的
   `ResourceFunctions` 中，元表加在 `gc` 表里。新增模块时，用 `RegisterModule(L, "name", array)` 挂到 `ebbglow` 下。
3. 如新增源文件，在 `EbbGlow/CMakeLists.txt` 的 `VISUALNOVEL_SOURCES` 中加入。

写组件数据的推荐流程：先完成所有可能 `LuaError` 的检查（options 类型、实体 id、组件是否存在、`layer` 等），
再读取字符串/构造 C++ 对象并写回；使用 `GetWritableComponent<T>`，不要直接写 `active()`。

## 7. 当前未实现 / 已知限制

- 没有 Lua 侧按钮组件（`ButtonLogic` / `ButtonMessage` / `ButtonCallback` / 三种 Visual）及打包按钮创建函数；
  `ButtonCallback` 涉及 Lua 回调/宿主命令，设计尚未落地。
- 没有 ImageBox 的 Lua 接口；它只有贴图字段，还没有贴图句柄到组件的绑定层。
- 资源接口目前只创建并持有句柄（`ebbglow.resources.*`），没有缓存/去重，也没有把贴图/字体接到 ImageBox/TextBox 或播放音乐的上层接口。
- `World.h` 声明了 `DeleteUnit`，但没有实现，也没有注册。
- 没有读取组件数据的 getter；没有“设置字体/贴图”的接口。
- 没有脚本运行时/语句调度器、没有 PC/存档恢复；当前由宿主直接 `lua_resume`。
- `Context.virtualCanvas` 的 id 没有暴露给 Lua。底层组装如果要挂到它下面，目前做不到；可以自己用
  `ebbglow.world.GetNewId` 建一个根再 Attach（见示例）。
- `ebbglow.yui.TransformAttachTo` 等 Attach 函数对不存在的组件静默失败。
- `ScrollContainerSystem` 当前只使用 `panelId`、`direction`、各 `offset`、`minOffset`/`maxOffset`、`speed`；
  `width`/`height` 只是组件中保存的数据，系统目前不读取。
- ScrollContainer 目前是底层组件：panel 的创建、挂到 ScrollContainer 实体下、内容绑定都要脚本自己做；
  panel 缺少 `TransformCom` 会在系统更新时空指针崩溃。更上层的滚动列表封装（例如 ScrollList）尚未实现。
- Lua 标准库只打开了 `coroutine`。

## 8. 设计方向（讨论过，尚未实现）

- 脚本仍由宿主驱动：C++ 决定何时 `lua_resume`，并通过 resume 传值/命令（例如“继续”“打开保存页”）；Lua 侧用
  封装函数把这些命令写入约定位置，再由驱动循环处理。
- 脚本计划按“逐语句函数表 + 显式下一键/PC”组织，驱动循环是 `Run(pc)` 而不是依赖 Lua 递归或协程栈保存位置；
  这样读档不需要重新执行被保存的那条语句，也不要求语句幂等。
- 主要游戏状态放在 C++；Lua 只保留显式持久化状态和 PC。跨存档的实体引用使用逻辑名，不使用 Lua 里的原始 entity id。
- UI 元素/状态是否整体序列化、场景重建入口、保存界面动态创建、ECS 持久化、逻辑名表和资源缓存/上层绑定都还没实现。
- `ebbglow.world.GetNewId`/ECS 显式 id 重建、`entity` 持久化等设计已有讨论，但当前代码尚未接入。

## 9. 本地测试

`Test/working_dir/script/main.lua`（本地工作副本，未纳入版本控制）是当前的逐步测试脚本：
启动时一次性创建基线元素，之后每点击一次执行一个操作，共 28 步；最后一步故意触发错误并由嵌套协程捕获。
测试产生的截图和日志在 `out/yui_capture/`。
