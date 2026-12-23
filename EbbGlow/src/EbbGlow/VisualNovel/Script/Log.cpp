#include <EbbGlow/VisualNovel/Script/Log.h>

#include <EbbGlow/Utils/Log.h>

namespace ebbglow::visualnovel::script
{
	namespace
	{
		template<utils::LogLevel Level>
		int Log(lua_State* L)
		{
			utils::WriteLog(Level, luaL_checkstring(L, 1));
			return 0;
		}
	}

	int LogDebug(lua_State* L)
	{
		return Log<utils::LogLevel::Debug>(L);
	}

	int LogInfo(lua_State* L)
	{
		return Log<utils::LogLevel::Info>(L);
	}

	int LogWarning(lua_State* L)
	{
		return Log<utils::LogLevel::Warning>(L);
	}

	int LogError(lua_State* L)
	{
		return Log<utils::LogLevel::Error>(L);
	}
}
