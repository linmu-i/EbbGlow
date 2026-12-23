#include <EbbGlow/VisualNovel/Script/InitScript.h>
#include <EbbGlow/VisualNovel/Script/Log.h>
#include <EbbGlow/VisualNovel/Script/RevealTextBox.h>

#include <EbbGlow/UI/YUI/YUI.h>
#include <EbbGlow/Utils/Log.h>

namespace ebbglow::visualnovel::script
{
	void ImportVN(const LuaState& L, Context& context)
	{
		lua_pushlightuserdata(L.get(), &context);
		lua_setglobal(L.get(), Global::Context);

		lua_pushcfunction(L.get(), CreateRevealTextBox);
		lua_setglobal(L.get(), "CreateRevealTextBox");

		lua_pushcfunction(L.get(), RevealTextBoxReset);
		lua_setglobal(L.get(), "RevealTextBoxReset");

		lua_pushcfunction(L.get(), RevealTextBoxAppend);
		lua_setglobal(L.get(), "RevealTextBoxAppend");

		lua_pushcfunction(L.get(), LogDebug);
		lua_setglobal(L.get(), "LogDebug");

		lua_pushcfunction(L.get(), LogInfo);
		lua_setglobal(L.get(), "LogInfo");

		lua_pushcfunction(L.get(), LogWarning);
		lua_setglobal(L.get(), "LogWarning");

		lua_pushcfunction(L.get(), LogError);
		lua_setglobal(L.get(), "LogError");
	}

	LuaState InitScript(Context& context)
	{
		LuaState L;
		if (!L.valid())
		{
			utils::PrintLog(utils::LogLevel::Error, "InitScript: failed to create Lua state.");
			return L;
		}

		context.virtualCanvas = context.world->getNewId();
		context.world->createUnit(context.virtualCanvas, ui::yui::TransformCom{}, ui::yui::ControlCom{}, ui::yui::ViewPortCom{});
		
		ImportVN(L, context);

		luaL_requiref(L.get(), LUA_COLIBNAME, luaopen_coroutine, 1);
		lua_pop(L.get(), 1);

		utils::PrintLog(utils::LogLevel::Info, "InitScript: Lua state initialized.");

		return L;
	}
}