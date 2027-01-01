#pragma once

#include <EbbGlow/Core/World.h>

namespace ebbglow::visualnovel
{
	struct Context
	{
		core::World2D* world = nullptr;
		core::entity virtualCanvas = core::InvalidEntity;
		utils::ThreadPool* threadPool = nullptr;

		rsc::SharedDynamicFont defaultFont;
	};
}