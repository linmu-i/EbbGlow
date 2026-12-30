#include <EbbGlow/VisualNovel/Script/InitScript.h>
#include <EbbGlow/VisualNovel/Script/Log.h>
#include <EbbGlow/VisualNovel/Script/Resources.h>
#include <EbbGlow/VisualNovel/Script/RevealTextBox.h>
#include <EbbGlow/VisualNovel/Script/World.h>
#include <EbbGlow/VisualNovel/Script/YUI.h>

#include <EbbGlow/UI/YUI/YUI.h>
#include <EbbGlow/Utils/Log.h>

namespace
{
	using namespace ebbglow::visualnovel::script;

	const luaL_Reg WorldFunctions[] =
	{
		{"GetNewId", GetNewId},
		{nullptr, nullptr}
	};

	const luaL_Reg LogFunctions[] =
	{
		{"Debug", LogDebug},
		{"Info", LogInfo},
		{"Warning", LogWarning},
		{"Error", LogError},
		{nullptr, nullptr}
	};

	const luaL_Reg RevealTextBoxFunctions[] =
	{
		{"Create", CreateRevealTextBox},
		{"Reset", RevealTextBoxReset},
		{"Append", RevealTextBoxAppend},
		{nullptr, nullptr}
	};

	const luaL_Reg YUIFunctions[] =
	{
		{"CreateTransformCom", YUICreateTransformCom},
		{"CreateControlCom", YUICreateControlCom},
		{"CreateViewPortCom", YUICreateViewPortCom},
		{"CreateLayerCom", YUICreateLayerCom},
		{"CreateTextBoxCom", YUICreateTextBoxCom},
		{"CreateScrollContainerCom", YUICreateScrollContainerCom},

		{"TransformAttachTo", YUITransformAttachTo},
		{"ControlAttachTo", YUIControlAttachTo},
		{"ViewPortAttachTo", YUIViewPortAttachTo},

		{"CreateTextBox", YUICreateTextBox},
		{"CreateScrollContainer", YUICreateScrollContainer},

		{"SetTransform", YUISetTransform},
		{"SetControl", YUISetControl},
		{"SetViewPort", YUISetViewPort},
		{"SetLayer", YUISetLayer},
		{"SetTextBox", YUISetTextBox},
		{"SetScrollContainer", YUISetScrollContainer},

		{"SetPosition", YUISetPosition},
		{"SetVisible", YUISetVisible},
		{"SetActive", YUISetActive},
		{"SetText", YUISetText},
		{nullptr, nullptr}
	};

	void RegisterModule(lua_State* L, const char* name, const luaL_Reg* functions)
	{
		lua_newtable(L);
		luaL_setfuncs(L, functions, 0);
		lua_setfield(L, -2, name);
	}
}

namespace ebbglow::visualnovel::script
{
	void ImportVN(const LuaState& L, Context& context)
	{
		lua_pushlightuserdata(L.get(), &context);
		lua_setfield(L.get(), LUA_REGISTRYINDEX, Global::Context);

		lua_newtable(L.get());

		RegisterModule(L.get(), "world", WorldFunctions);
		RegisterModule(L.get(), "log", LogFunctions);
		RegisterModule(L.get(), "yui", YUIFunctions);
		RegisterModule(L.get(), "revealTextBox", RevealTextBoxFunctions);

		lua_setglobal(L.get(), "ebbglow");

		InitResources(L.get());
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
