#define _CRT_SECURE_NO_WARNINGS

#include <EbbGlow/Graphics/Graphics.h>
#include <EbbGlow/Utils/Control.h>
#include <EbbGlow/Utils/Log.h>
#include <EbbGlow/VisualNovel/UI/RevealTextBox/RevealTextBox.h>
#include <EbbGlow/UI/YUI/YUI.h>
#include <EbbGlow/VisualNovel/Script/InitScript.h>

const char* FONT_PATH = R"(resource/font/Noto_Sans_SC/static/NotoSansSC-SemiBold.ttf)";

namespace
{
	void LogLuaError(lua_State* co)
	{
		const char* message = lua_tostring(co, -1);
		ebbglow::utils::WriteLog(ebbglow::utils::LogLevel::Error, message ? message : "unknown Lua error");
	}
}

int main()
{
	using namespace ebbglow;
	
	ebbglow::Init(1280, 720, "");
	ebbglow::SetTargetFPS(120);
	ebbglow::utils::ThreadPool worldtp{ 4 };
	ebbglow::utils::ThreadPool threadPool{ 12 };

	ebbglow::rsc::SharedFile fontData{ FONT_PATH };
	ebbglow::rsc::SharedDynamicFont dyFont{ fontData, 80, ebbglow::rsc::FontType::SDF, &threadPool, 2048, 2048, 2, 16, 128, 128.0f / 16};

	core::World2D world{};
	world.setThreadPool(worldtp);

	ui::yui::ApplyYUI(world);
	visualnovel::ApplyRevealTextBox(world);

	Color btColor = 0xff9999ff;

	ebbglow::visualnovel::Context ctx{ .world = &world, .threadPool = &threadPool, .defaultFont = dyFont };
	auto L = ebbglow::visualnovel::script::InitScript(ctx);
	auto co = lua_newthread(L.get());

	if (luaL_loadfile(co, "script/main.lua") != LUA_OK)
	{
		LogLuaError(co);
		return 1;
	}

	auto btId = world.getNewId();

	world.createUnit(btId,
		ui::yui::TransformCom{},
		ui::yui::ControlCom{ .interactiveArea = Rect{0, 0, 1280, 720}, .isVisible = false },
		ui::yui::ViewPortCom{},
		ui::yui::ButtonLogic{},
		ui::yui::ButtonMessage{},
		ui::yui::ButtonCallback{ .onClick = [co](core::World2D&, core::entity)
		{
			int nres = 0;
			int st = lua_resume(co, nullptr, 0, &nres);
			if (st != LUA_OK && st != LUA_YIELD)
			{
				LogLuaError(co);
			}
		} }
		);

	int nres = 0;
	int st = lua_resume(co, nullptr, 0, &nres);
	if (st != LUA_OK && st != LUA_YIELD)
	{
		LogLuaError(co);
	}

	/*
	auto idList = ui::yui::layout::UICreator{ .world = &world, .beginDrawPriority = 100 } >> [&dyFont, btColor, co]
	{
		using namespace ebbglow::ui::yui::layout;
		Column{} >> [&]
		{
			Spacer{.heightMode = SizeMode::Weight, .heightValue = 0.50f}();

			Text
			{
				.widthMode = SizeMode::Auto,
				.heightMode = SizeMode::Auto,
				.font = dyFont,
				.textSize = 48.0f,
				.text = "测试"
			}();

			Spacer{ .heightMode = SizeMode::Weight, .heightValue = 0.50f }();

			auto basicButton = Button
			{
				.widthMode = SizeMode::Pixels,
				.widthValue = 200.0f,
				.heightMode = SizeMode::Pixels,
				.heightValue = 100.0f,
				.color = btColor,
				.font = dyFont,
				.fontSize = 48.0f,
			};

			Button bt0 = basicButton;
			bt0.text = "resume";
			bt0.onClick = [co](core::World2D&, core::entity)
				{
					int nres;
					lua_resume(co, nullptr, 0, &nres);
				};
			bt0();

			Button bt1 = basicButton;
			bt1.text = "test";
			bt1.onClick = [](core::World2D& world, core::entity id)
				{
					auto& ctrl = *world.getDoubleBuffer<ui::yui::ControlCom>()->inactive()->get(id);
					ctrl.isVisible = !ctrl.isVisible;
				};
			bt1();

			Spacer{.heightMode = SizeMode::Weight, .heightValue = 1.0f }();

			InvertButton
			{
				.widthMode = SizeMode::Pixels,
				.widthValue = 200.0f,
				.heightMode = SizeMode::Pixels,
				.heightValue = 70.0f,
				.deepColor = 0x600000FF,
				.midColor = 0xFF9999FF,
				.lightColor = 0xFFFFFFFF,
				.theme = ui::yui::InvertButtonTheme::Dark,
				.font = dyFont,
				.fontSize = 48.0f,
				.text = "测试",
				.roundness = 0.1f,
				.onClick = [](core::World2D&, core::entity)
				{
				}
			}();

			Spacer{ .heightMode = SizeMode::Weight, .heightValue = 1.0f }();

			ImageButton
			{
				.widthMode = SizeMode::Auto,
				.heightMode = SizeMode::Auto,

				.normalIcon = rsc::SharedTexture{"resource/img/Button0.png"},
				.hoverIcon = rsc::SharedTexture{"resource/img/Button1.png"},
				.pressedIcon = rsc::SharedTexture{"resource/img/Button2.png"}

			}();

			Spacer{ .heightMode = SizeMode::Weight, .heightValue = 1.0f }();
		};
	};
	*/
		
	ebbglow::rsc::SharedShader shader = ebbglow::gfx::GetDefaultSDFShader();
	while (!ebbglow::WindowShouldClose())
	{
		world.update();
		ebbglow::BeginDrawing();
		ebbglow::gfx::ClearBackground(ebbglow::colors::Black);
		world.draw();

		ebbglow::EndDrawing();
	}
}