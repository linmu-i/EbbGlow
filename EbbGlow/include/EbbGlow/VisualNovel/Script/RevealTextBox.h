#pragma once

#include <lua.hpp>

namespace ebbglow::visualnovel::script
{
	int CreateRevealTextBox(lua_State* L);
	int RevealTextBoxReset(lua_State* L);
	int RevealTextBoxAppend(lua_State* L);
}