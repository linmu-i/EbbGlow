#include <EbbGlow/VisualNovel/Script/InitScript.h>
#include <EbbGlow/VisualNovel/Script/RevealTextBox.h>

#include <EbbGlow/UI/YUI/YUI.h>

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
	}

	LuaState InitScript(Context& context)
	{
		LuaState L;

		context.virtualCanvas = context.world->getNewId();
		context.world->createUnit(context.virtualCanvas, ui::yui::TransformCom{}, ui::yui::ControlCom{}, ui::yui::ViewPortCom{});
		
		ImportVN(L, context);

		luaL_requiref(L.get(), LUA_COLIBNAME, luaopen_coroutine, 1);
		lua_pop(L.get(), 1);

		return L;
	}
}