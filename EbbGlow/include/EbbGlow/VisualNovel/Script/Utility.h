#pragma once

#include <lua.hpp>
#include <optional>
#include <string>
#include <string_view>

#include <EbbGlow/VisualNovel/Type/Context.h>
#include <EbbGlow/Utils/Types.h>

namespace ebbglow::visualnovel::script
{
	Context& GetContext(lua_State* L);

	// 记录一条 Error 日志，然后在栈顶构造带脚本位置的错误串并交给 lua_error 抛出
	[[noreturn]] void LuaError(lua_State* L, std::string_view message);

	core::entity GetEntityArg(lua_State* L, int index);
	int PushEmptyOptionsTable(lua_State* L);

	// 从 options 表中读取字段：字段不存在（或为 nil）时返回 nullopt；
	// 字段存在但类型不对时记 Warning 并返回 nullopt。
	std::optional<float> ReadNumberField(lua_State* L, int tableIndex, const char* key);
	std::optional<bool> ReadBoolField(lua_State* L, int tableIndex, const char* key);
	std::optional<std::string> ReadStringField(lua_State* L, int tableIndex, const char* key);
	std::optional<Color> ReadColorField(lua_State* L, int tableIndex, const char* key);
	std::optional<core::entity> ReadEntityField(lua_State* L, int tableIndex, const char* key);

	// 直接读取一个 Rect 表字段；不是表时记 Warning 并返回默认 Rect
	Rect ReadRectField(lua_State* L, int tableIndex, const char* key);

	// 读取可选的 Rect 字段：
	//   外层 nullopt        = 字段为 nil（不修改）
	//   外层有值、内层空    = 字段为 bool（显式清空）
	//   外层有值、内层有值  = 字段为表（设置）
	std::optional<std::optional<Rect>> ReadRectOptField(lua_State* L, int tableIndex, const char* key);

	// 写组件：同帧刚创建、还在 waitAdd 中时返回 waitAdd 里的对象；否则返回 inactive 池中的对象
	template<typename T>
	T* GetWritableComponent(core::World2D& world, core::entity id)
	{
		if (auto* component = world.getWaitAdd<T>(id))
		{
			return component;
		}
		auto* doubleBuffer = world.getDoubleBuffer<T>();
		if (!doubleBuffer)
		{
			return nullptr;
		}
		return doubleBuffer->inactive()->get(id);
	}
}
