#include <EbbGlow/VisualNovel/Script/Utility.h>

#include <EbbGlow/VisualNovel/Script/Global.h>
#include <EbbGlow/Utils/Log.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>

namespace ebbglow::visualnovel::script
{
	[[noreturn]] void LuaError(lua_State* L, std::string_view message)
	{
		// luaL_where 得到调用方在脚本中的位置，例如 "script.lua:12: "
		luaL_where(L, 1);
		lua_pushlstring(L, message.data(), message.size());
		lua_concat(L, 2);

		if (const char* fullMessage = lua_tostring(L, -1))
		{
			utils::WriteLog(utils::LogLevel::Error, fullMessage);
		}

		// 栈顶就是完整的错误串，直接交给 Lua 抛出，避免 longjmp 跨过 C++ 非平凡局部对象
		lua_error(L);
		std::abort();
	}

	Context& GetContext(lua_State* L)
	{
		lua_getfield(L, LUA_REGISTRYINDEX, Global::Context);

		if (!lua_islightuserdata(L, -1))
		{
			lua_pop(L, 1);
			LuaError(L, "Lua script: global 'Context' is not a lightuserdata.");
		}

		auto* context = static_cast<Context*>(lua_touserdata(L, -1));
		lua_pop(L, 1);
		if (!context)
		{
			LuaError(L, "Lua script: 'Context' is null.");
		}
		if (!context->world)
		{
			LuaError(L, "Lua script: 'Context.world' is null.");
		}
		return *context;
	}

	core::entity GetEntityArg(lua_State* L, int index)
	{
		if (!lua_isinteger(L, index))
		{
			LuaError(L, "Lua script: entity id must be an integer.");
		}
		return core::entity{ static_cast<uint64_t>(lua_tointeger(L, index)) };
	}

	int PushEmptyOptionsTable(lua_State* L)
	{
		lua_newtable(L);
		return lua_gettop(L);
	}

	std::optional<float> ReadNumberField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<float> value;
		if (lua_isnumber(L, -1))
		{
			value = static_cast<float>(lua_tonumber(L, -1));
		}
		else if (!lua_isnil(L, -1))
		{
			utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a number, ignored.", key);
		}
		lua_pop(L, 1);
		return value;
	}

	std::optional<bool> ReadBoolField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<bool> value;
		if (!lua_isnil(L, -1))
		{
			value = (lua_toboolean(L, -1) != 0);
		}
		lua_pop(L, 1);
		return value;
	}

	std::optional<std::string> ReadStringField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<std::string> value;
		if (lua_isstring(L, -1))
		{
			value = lua_tostring(L, -1);
		}
		else if (!lua_isnil(L, -1))
		{
			utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a string, ignored.", key);
		}
		lua_pop(L, 1);
		return value;
	}

	std::optional<Color> ReadColorField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<Color> value;
		if (lua_isnumber(L, -1))
		{
			value = Color{ static_cast<uint32_t>(lua_tointeger(L, -1)) };
		}
		else if (lua_istable(L, -1))
		{
			const int colorIndex = lua_gettop(L);
			const float r = ReadNumberField(L, colorIndex, "r").value_or(0.0f);
			const float g = ReadNumberField(L, colorIndex, "g").value_or(0.0f);
			const float b = ReadNumberField(L, colorIndex, "b").value_or(0.0f);
			const float a = ReadNumberField(L, colorIndex, "a").value_or(255.0f);
			value = Color{
				static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f)),
				static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f)),
				static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f)),
				static_cast<uint8_t>(std::clamp(a, 0.0f, 255.0f))
			};
		}
		else if (!lua_isnil(L, -1))
		{
			utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a color, ignored.", key);
		}
		lua_pop(L, 1);
		return value;
	}

	Rect ReadRectField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		Rect result;
		if (lua_istable(L, -1))
		{
			const int rectIndex = lua_gettop(L);
			const float x = ReadNumberField(L, rectIndex, "x").value_or(0.0f);
			const float y = ReadNumberField(L, rectIndex, "y").value_or(0.0f);
			const float width = ReadNumberField(L, rectIndex, "width").value_or(0.0f);
			const float height = ReadNumberField(L, rectIndex, "height").value_or(0.0f);
			result = Rect{ x, y, width, height };
		}
		else if (!lua_isnil(L, -1))
		{
			utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a table, using default rect.", key);
		}
		lua_pop(L, 1);
		return result;
	}

	std::optional<std::optional<Rect>> ReadRectOptField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<std::optional<Rect>> result;
		if (!lua_isnil(L, -1))
		{
			if (lua_isboolean(L, -1))
			{
				result.emplace(); // 外层有值、内层为空：显式清空
			}
			else if (lua_istable(L, -1))
			{
				result = std::optional<Rect>{ ReadRectField(L, tableIndex, key) };
			}
			else
			{
				utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a table, bool or nil, ignored.", key);
			}
		}
		lua_pop(L, 1);
		return result;
	}

	std::optional<core::entity> ReadEntityField(lua_State* L, int tableIndex, const char* key)
	{
		lua_getfield(L, tableIndex, key);
		std::optional<core::entity> value;
		if (lua_isinteger(L, -1))
		{
			value = core::entity{ static_cast<uint64_t>(lua_tointeger(L, -1)) };
		}
		else if (!lua_isnil(L, -1))
		{
			utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not an entity id, ignored.", key);
		}
		lua_pop(L, 1);
		return value;
	}
}
