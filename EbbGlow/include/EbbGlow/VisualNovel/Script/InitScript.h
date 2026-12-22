#pragma once

#include <lua.hpp>
#include <EbbGlow/Core/World.h>

#include <EbbGlow/VisualNovel/Type/Context.h>
#include <EbbGlow/VisualNovel/Script/Global.h>

namespace ebbglow::visualnovel::script
{
	class LuaState
	{
	private:
		lua_State* L;

	public:
		LuaState() noexcept : L(luaL_newstate()) {}
		LuaState(const LuaState&) = delete;
		LuaState(LuaState&& other) noexcept : L(other.L) { other.L = nullptr; }

		LuaState& operator=(const LuaState&) = delete;
		LuaState& operator=(LuaState&& other) noexcept
		{
			if (&other != this)
			{
				if (L) lua_close(L);
				L = other.L;
				other.L = nullptr;
			}
			return *this;
		}
		void reset() noexcept { if (L) lua_close(L); L = nullptr; }
		~LuaState() { reset(); }
		
		bool valid() const noexcept { return L; }
		explicit operator bool() const noexcept { return valid(); }
		lua_State* get() const noexcept { return L; }
	};

	// 考虑到Lua托管的不便利性，Context 需要为长生命周期，毕竟这东西不是Lua用
	// 做全局变量/main的局部变量用起来会比托管方便得多
	void ImportVN(const LuaState& L, Context& context);

	LuaState InitScript(Context& context);
}