#pragma once

#include <lua.hpp>

namespace ebbglow::visualnovel::script
{
	void InitResources(lua_State* L);

	int ResourcesCreateTexture(lua_State* L);
	int ResourcesCreateDynamicFont(lua_State* L);
	int ResourcesCreateMusic(lua_State* L);
}