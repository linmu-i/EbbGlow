#pragma once

#include <lua.hpp>

namespace ebbglow::visualnovel::script
{
	int LogDebug(lua_State* L);
	int LogInfo(lua_State* L);
	int LogWarning(lua_State* L);
	int LogError(lua_State* L);
}
