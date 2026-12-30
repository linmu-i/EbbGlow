#pragma once

#include <lua.hpp>

namespace ebbglow::visualnovel::script
{
	int YUICreateTransformCom(lua_State* L);
	int YUICreateControlCom(lua_State* L);
	int YUICreateViewPortCom(lua_State* L);
	int YUICreateLayerCom(lua_State* L);
	int YUICreateTextBoxCom(lua_State* L);
	int YUICreateScrollContainerCom(lua_State* L);

	int YUITransformAttachTo(lua_State* L);
	int YUIControlAttachTo(lua_State* L);
	int YUIViewPortAttachTo(lua_State* L);

	int YUICreateTextBox(lua_State* L);
	int YUICreateScrollContainer(lua_State* L);

	int YUISetTransform(lua_State* L);
	int YUISetControl(lua_State* L);
	int YUISetViewPort(lua_State* L);
	int YUISetLayer(lua_State* L);
	int YUISetTextBox(lua_State* L);
	int YUISetScrollContainer(lua_State* L);

	int YUISetPosition(lua_State* L);
	int YUISetVisible(lua_State* L);
	int YUISetActive(lua_State* L);
	int YUISetText(lua_State* L);
}
