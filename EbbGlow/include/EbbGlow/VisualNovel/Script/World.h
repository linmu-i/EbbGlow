#pragma once

#include <lua.hpp>

namespace ebbglow::visualnovel::script
{
	int GetNewId(lua_State* L);
	int DeleteUnit(lua_State* L);
}