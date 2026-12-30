#include <EbbGlow/VisualNovel/Script/Resources.h>

#include <EbbGlow/Resources/Resources.h>
#include <EbbGlow/VisualNovel/Script/Utility.h>
#include <EbbGlow/Utils/Log.h>

#include <cstring>
#include <memory>
#include <new>

namespace ebbglow::visualnovel::script
{
	namespace
	{
		template<typename T>
		int gc_destroy(lua_State* L) {
			auto* p = static_cast<T*>(lua_touserdata(L, 1));
			if (p) std::destroy_at(p);
			return 0;
		}

		const luaL_Reg gc[] =
		{
			{"ebbglow.resources.texture", gc_destroy<rsc::SharedTexture>},
			{"ebbglow.resources.dynamicFont", gc_destroy<rsc::SharedDynamicFont>},
			{"ebbglow.resources.music", gc_destroy<rsc::SharedMusic>}
		};

		const luaL_Reg ResourceFunctions[] =
		{
			{"CreateTexture", ResourcesCreateTexture},
			{"CreateDynamicFont", ResourcesCreateDynamicFont},
			{"CreateMusic", ResourcesCreateMusic},
			{nullptr, nullptr}
		};
	}

	void InitResources(lua_State* L)
	{
		for (auto& data : gc)
		{
			luaL_newmetatable(L, data.name);
			lua_pushcfunction(L, data.func);
			lua_setfield(L, -2, "__gc");
			lua_pop(L, 1);
		}

		lua_getglobal(L, "ebbglow");
		if (!lua_istable(L, -1))
		{
			lua_pop(L, 1);
			utils::PrintLog(utils::LogLevel::Error, "InitResources: global 'ebbglow' is missing.");
			return;
		}

		lua_newtable(L);
		luaL_setfuncs(L, ResourceFunctions, 0);
		lua_setfield(L, -2, "resources");
		lua_pop(L, 1);
	}

	int ResourcesCreateTexture(lua_State* L)
	{
		if (!lua_isstring(L, 1)) LuaError(L, "The first arg must be string (path).");
		const char* path = lua_tostring(L, 1);
		void* p = lua_newuserdatauv(L, sizeof(rsc::SharedTexture), 0);
		new (p) rsc::SharedTexture(path);
		luaL_setmetatable(L, "ebbglow.resources.texture");
		if (!static_cast<rsc::SharedTexture*>(p)->valid())
		{
			utils::PrintLog(utils::LogLevel::Error, "Fail to load texture, path: {}", path);
			LuaError(L, "Fail to load texture.");
		}
		return 1;
	}

	int ResourcesCreateDynamicFont(lua_State* L)
	{
		auto& ctx = GetContext(L);

		if (!lua_isstring(L, 1)) LuaError(L, "The first arg must be string (path).");
		const char* path = lua_tostring(L, 1);

		int fontSize = 64;
		if (lua_isinteger(L, 2))
		{
			fontSize = static_cast<int>(lua_tointeger(L, 2));
		}
		else if (lua_isstring(L, 2))
		{
			const char* qstr = lua_tostring(L, 2);
			if (!std::strcmp(qstr, "low")) fontSize = 32;
			else if (!std::strcmp(qstr, "high")) fontSize = 96;
		}

		void* p = lua_newuserdatauv(L, sizeof(rsc::SharedDynamicFont), 0);
		new (p) rsc::SharedDynamicFont(path, fontSize, rsc::FontType::SDF, ctx.world->getThreadPool());
		
		luaL_setmetatable(L, "ebbglow.resources.dynamicFont");
		if (!static_cast<rsc::SharedDynamicFont*>(p)->valid())
		{
			utils::PrintLog(utils::LogLevel::Error, "Fail to load dyfont, path: {}", path);
			LuaError(L, "Fail to load dyfont.");
		}
		return 1;
	}

	int ResourcesCreateMusic(lua_State* L)
	{
		if (!lua_isstring(L, 1)) LuaError(L, "The first arg must be string (path).");
		const char* path = lua_tostring(L, 1);
		void* p = lua_newuserdatauv(L, sizeof(rsc::SharedMusic), 0);
		new (p) rsc::SharedMusic(path);
		luaL_setmetatable(L, "ebbglow.resources.music");
		if (!static_cast<rsc::SharedMusic*>(p)->valid())
		{
			utils::PrintLog(utils::LogLevel::Error, "Fail to load music, path: {}", path);
			LuaError(L, "Fail to load music.");
		}
		return 1;
	}
}