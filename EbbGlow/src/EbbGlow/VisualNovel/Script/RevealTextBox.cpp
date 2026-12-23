#include <EbbGlow/VisualNovel/Script/RevealTextBox.h>

#include <EbbGlow/VisualNovel/UI/RevealTextBox/RevealTextBox.h>
#include <EbbGlow/VisualNovel/Type/Context.h>
#include <EbbGlow/VisualNovel/Script/Global.h>
#include <EbbGlow/Utils/Log.h>

#include <cstdlib>
#include <string_view>

namespace
{
	using namespace ebbglow;

	[[noreturn]] void LuaError(lua_State* L, std::string_view message)
	{
		// luaL_where 得到调用方在脚本中的位置，例如 "script.lua:12: "
		luaL_where(L, 1);
		lua_pushlstring(L, message.data(), message.size());
		lua_concat(L, 2);

		if (const char* fullMessage = lua_tostring(L, -1))
		{
			utils::WriteLog(utils::LogLevel::Error, fullMessage);
		}

		// 栈顶就是完整的错误串，直接交给 Lua 抛出，避免 longjmp 跨过 C++ 非平凡局部对象
		lua_error(L);
		std::abort();
	}

	visualnovel::Context& GetContext(lua_State* L)
	{
		lua_getglobal(L, visualnovel::Global::Context);
		if (!lua_islightuserdata(L, -1))
		{
			lua_pop(L, 1);
			LuaError(L, "Lua script: global 'Context' is not a lightuserdata.");
		}

		auto* context = static_cast<visualnovel::Context*>(lua_touserdata(L, -1));
		lua_pop(L, 1);
		if (!context)
		{
			LuaError(L, "Lua script: 'Context' is null.");
		}
		if (!context->world)
		{
			LuaError(L, "Lua script: 'Context.world' is null.");
		}
		return *context;
	}

	ebbglow::core::entity CreateRevealTextBox(visualnovel::Context& context, lua_Integer x, lua_Integer y, lua_Integer width, lua_Number fontSize, lua_Integer priority)
	{
		auto id = context.world->getNewId();
		context.world->createUnit(id,
			ui::yui::TransformCom{ ui::yui::Transform{.position = { x, y }} },
			ui::yui::ControlCom{},
			ui::yui::ViewPortCom{},
			ui::yui::LayerCom{ .layer = context.world->getUiLayer(), .priority = static_cast<core::DrawPriorityT>(priority) },
			visualnovel::RevealTextBox{ "", context.defaultFont, static_cast<int>(width), 5, static_cast<float>(fontSize) }
		);

		ui::yui::TransformAttachTo(*context.world, id, context.virtualCanvas);
		ui::yui::ControlAttachTo(*context.world, id, context.virtualCanvas);
		ui::yui::ViewPortAttachTo(*context.world, id, context.virtualCanvas);
		return id;
	}
}

namespace ebbglow::visualnovel::script
{
	int CreateRevealTextBox(lua_State* L)
	{
		auto& context = GetContext(L);

		core::entity id;

		if (lua_gettop(L) == 1)
		{
			lua_getfield(L, 1, "x");
			lua_getfield(L, 1, "y");
			lua_getfield(L, 1, "width");
			lua_getfield(L, 1, "fontSize");
			lua_getfield(L, 1, "priority");

			lua_Integer x = lua_tointeger(L, 2);
			lua_Integer y = lua_tointeger(L, 3);
			lua_Integer width = lua_tointeger(L, 4);
			lua_Number fontSize = lua_tonumber(L, 5);
			core::DrawPriorityT priority = static_cast<core::DrawPriorityT>(lua_tointeger(L, 6));
			id = ::CreateRevealTextBox(context, x, y, width, fontSize, priority);
			
			lua_settop(L, 1);
		}
		else
		{
			lua_Integer x = lua_tointeger(L, 1);
			lua_Integer y = lua_tointeger(L, 2);
			lua_Integer width = lua_tointeger(L, 3);
			lua_Number fontSize = lua_tonumber(L, 4);
			core::DrawPriorityT priority = static_cast<core::DrawPriorityT>(lua_tointeger(L, 5));
			id = ::CreateRevealTextBox(context, x, y, width, fontSize, priority);
		}

		lua_pushinteger(L, static_cast<lua_Integer>(id.toUI64()));

		return 1;
	}

	int RevealTextBoxReset(lua_State* L)
	{
		auto& context = GetContext(L);
		if (!lua_isstring(L, 2))
		{
			LuaError(L, "RevealTextBoxReset: text must be a string.");
		}

		core::entity id{ static_cast<uint64_t>(lua_tointeger(L, 1)) };
		RevealTextBox* p = context.world->getWaitAdd<RevealTextBox>(id);
		if (!p) p = context.world->getDoubleBuffer<RevealTextBox>()->inactive()->get(id);
		if (!p)
		{
			LuaError(L, "RevealTextBoxReset: RevealTextBox entity not found.");
		}
		p->reset(lua_tostring(L, 2));
		return 0;
	}

	int RevealTextBoxAppend(lua_State* L)
	{
		auto& context = GetContext(L);
		if (!lua_isstring(L, 2))
		{
			LuaError(L, "RevealTextBoxAppend: text must be a string.");
		}

		core::entity id{ static_cast<uint64_t>(lua_tointeger(L, 1)) };
		RevealTextBox* p = context.world->getWaitAdd<RevealTextBox>(id);
		if (!p) p = context.world->getDoubleBuffer<RevealTextBox>()->inactive()->get(id);
		if (!p)
		{
			LuaError(L, "RevealTextBoxAppend: RevealTextBox entity not found.");
		}
		p->append(lua_tostring(L, 2));
		return 0;
	}
}
