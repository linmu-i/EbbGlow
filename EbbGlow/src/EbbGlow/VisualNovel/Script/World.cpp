#include <EbbGlow/VisualNovel/Script/World.h>

#include <EbbGlow/VisualNovel/Script/Utility.h>

namespace ebbglow::visualnovel::script
{
	int GetNewId(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = context.world->getNewId();
		lua_pushinteger(L, static_cast<lua_Integer>(id.toUI64()));
		return 1;
	}
}
