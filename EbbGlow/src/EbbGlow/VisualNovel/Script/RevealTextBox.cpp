#include <EbbGlow/VisualNovel/Script/RevealTextBox.h>

#include <EbbGlow/VisualNovel/UI/RevealTextBox/RevealTextBox.h>
#include <EbbGlow/VisualNovel/Type/Context.h>
#include <EbbGlow/VisualNovel/Script/Global.h>

namespace
{
	using namespace ebbglow;
	ebbglow::core::entity CreateRevealTextBox(visualnovel::Context& context, lua_Integer x, lua_Integer y, lua_Integer width, lua_Number fontSize, lua_Integer priority)
	{
		auto id = context.world->getNewId();
		context.world->createUnit(id,
			ui::yui::TransformCom{ ui::yui::Transform{.position = { x, y }} },
			ui::yui::ControlCom{},
			ui::yui::ViewPortCom{},
			ui::yui::LayerCom{ .layer = context.world->getUiLayer(), .priority = static_cast<core::DrawPriorityT>(priority) },
			visualnovel::RevealTextBox{ "", context.defaultFont, static_cast<int>(width), 5, static_cast<float>(fontSize) }
		);

		ui::yui::TransformAttachTo(*context.world, id, context.virtualCanvas);
		ui::yui::ControlAttachTo(*context.world, id, context.virtualCanvas);
		ui::yui::ViewPortAttachTo(*context.world, id, context.virtualCanvas);
		return id;
	}
}

namespace ebbglow::visualnovel::script
{
	int CreateRevealTextBox(lua_State* L)
	{
		lua_getglobal(L, Global::Context);
		assert(lua_islightuserdata(L, -1) && "The Context is not a ptr.");
		auto& context = *static_cast<Context*>(lua_touserdata(L, -1));
		lua_pop(L, 1);

		core::entity id;

		if (lua_gettop(L) == 1)
		{
			lua_getfield(L, 1, "x");
			lua_getfield(L, 1, "y");
			lua_getfield(L, 1, "width");
			lua_getfield(L, 1, "fontSize");
			lua_getfield(L, 1, "priority");

			lua_Integer x = lua_tointeger(L, 2);
			lua_Integer y = lua_tointeger(L, 3);
			lua_Integer width = lua_tointeger(L, 4);
			lua_Number fontSize = lua_tonumber(L, 5);
			core::DrawPriorityT priority = static_cast<core::DrawPriorityT>(lua_tointeger(L, 6));
			id = ::CreateRevealTextBox(context, x, y, width, fontSize, priority);
			
			lua_settop(L, 1);
		}
		else
		{
			lua_Integer x = lua_tointeger(L, 1);
			lua_Integer y = lua_tointeger(L, 2);
			lua_Integer width = lua_tointeger(L, 3);
			lua_Number fontSize = lua_tonumber(L, 4);
			core::DrawPriorityT priority = static_cast<core::DrawPriorityT>(lua_tointeger(L, 5));
			id = ::CreateRevealTextBox(context, x, y, width, fontSize, priority);
		}

		lua_pushinteger(L, static_cast<lua_Integer>(id.toUI64()));

		return 1;
	}

	int RevealTextBoxReset(lua_State* L)
	{
		lua_getglobal(L, Global::Context);
		assert(lua_islightuserdata(L, -1) && "The Context is not a ptr.");
		auto& context = *static_cast<Context*>(lua_touserdata(L, -1));
		lua_pop(L, 1);

		core::entity id{ static_cast<uint64_t>(lua_tointeger(L, 1)) };
		RevealTextBox* p = context.world->getWaitAdd<RevealTextBox>(id);
		if (!p) p = context.world->getDoubleBuffer<RevealTextBox>()->inactive()->get(id);
		p->reset(lua_tostring(L, 2));
		return 0;
	}

	int RevealTextBoxAppend(lua_State* L)
	{
		lua_getglobal(L, Global::Context);
		assert(lua_islightuserdata(L, -1) && "The Context is not a ptr.");
		auto& context = *static_cast<Context*>(lua_touserdata(L, -1));
		lua_pop(L, 1);

		core::entity id{ static_cast<uint64_t>(lua_tointeger(L, 1)) };
		RevealTextBox* p = context.world->getWaitAdd<RevealTextBox>(id);
		if (!p) p = context.world->getDoubleBuffer<RevealTextBox>()->inactive()->get(id);
		p->append(lua_tostring(L, 2));
		return 0;
	}
}