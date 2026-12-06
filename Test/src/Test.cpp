#define _CRT_SECURE_NO_WARNINGS

#include <EbbGlow/Graphics/Graphics.h>
//#include <EbbGlow/VisualNovel/VisualNovel.h>
#include <EbbGlow/Utils/Control.h>

//const char* FONT_PATH = R"(D:\Downloads\GSdefaultfonts.ttf)";//
//const char* FONT_PATH = R"(resource/font/Noto_Sans_SC/static/NotoSansSC-SemiBold.ttf)";
//ebbglow::vn::VisualNovelConfig CFG;

/*
int main()
{
	
	ebbglow::visualnovel::ReadVisualNovelConfig(u8"config/config.ini", CFG);

	if (CFG.win.fullScreen)
	{
		ebbglow::SetConfigFlag(ebbglow::flags::WindowUndecorated);
		ebbglow::Init(0, 0, CFG.win.title);
		ebbglow::SetTargetFPS(120);
	}
	else
	{
		ebbglow::Init(CFG.win.width, CFG.win.height, CFG.win.title);
		ebbglow::SetTargetFPS(120);
	}

	ebbglow::visualnovel::CalculateVirtualScreen(CFG);


	auto& mainLibRsc = ebbglow::visualnovel::GetMainLibRsc();
	mainLibRsc.textBoxBackGround = ebbglow::rsc::SharedTexture2D("resource/img/TextBoxBackground.png");
	mainLibRsc.chrNameBackGround = ebbglow::rsc::SharedTexture2D("resource/img/ChrBoxBackground.png");
	mainLibRsc.chrNameOffsetX = 0.5f;

	ebbglow::core::World2D mainWorld(ebbglow::utils::ScreenSize().x, ebbglow::utils::ScreenSize().y);
	mainWorld.addSystem<ebbglow::vn::MusicManager>(ebbglow::vn::MusicManager(CFG));
	ebbglow::vn::ScriptLoader scLoader(mainWorld, CFG, mainWorld.getSystem<ebbglow::vn::MusicManager>());
	ebbglow::vn::ApplyVisualNovel(mainWorld, CFG, scLoader);
	ebbglow::vn::ImportMainLib(scLoader);

	std::vector<int> cdpt;
	cdpt.resize(128);
	for (int i = 0; i < 128; ++i)
	{
		cdpt[i] = i;
	}
	ebbglow::rsc::SharedFont asciiFont = ebbglow::utils::DynamicLoadFont(CFG.text.fontData, cdpt, 64);

	auto loaded = scLoader.init("Script.txt");

	loaded.get();

	scLoader.start();

	auto DrawAvrFPS = [&asciiFont]()
		{
			static float FPSArr[100] = {0};
			static int idx = 0;
			FPSArr[idx] = 1 / ebbglow::GetFrameTime();
			++idx;
			idx %= 100;
			float avrFPS = 0.0f;
			for (int i = 0; i < 100; ++i)
			{
				avrFPS += FPSArr[i];
			}
			ebbglow::gfx::DrawText(asciiFont, std::to_string(static_cast<int>(avrFPS / 100.0f)), { 5.0f, 40.0f }, 32, 3);
		};

	while (!ebbglow::WindowShouldClose())
	{
		mainWorld.update();
		ebbglow::BeginDrawing();
		ebbglow::gfx::ClearBackground(ebbglow::colors::Black);
		mainWorld.draw();
		DrawAvrFPS();
		ebbglow::EndDrawing();
	}
	
	return 0;
}
*/

#include <EbbGlow/UI/YUI/YUI.h>

const char* FONT_PATH = R"(resource/font/Noto_Sans_SC/static/NotoSansSC-SemiBold.ttf)";

int main()
{
	using namespace ebbglow;
	ebbglow::Init(1280, 720, "");
	ebbglow::SetTargetFPS(120);
	ebbglow::utils::ThreadPool threadPool{ 16 };

	ebbglow::rsc::SharedFile fontData{ FONT_PATH };
	ebbglow::rsc::SharedDynamicFont dyFont{ fontData, 80, ebbglow::rsc::FontType::SDF, &threadPool, 2048, 2048, 2, 16, 128, 128.0f / 16};

	core::World2D world{};

	ui::yui::ApplyYUI(world);

	Color btColor = 0xff9999ff;

	auto idList = ui::yui::layout::UICreator{ .world = &world } >> [&dyFont, btColor]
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

			Button
			{
				.widthMode = SizeMode::Pixels,
				.widthValue = 200.0f,
				.heightMode = SizeMode::Pixels,
				.heightValue = 100.0f,
				.color = btColor,
				.font = dyFont,
				.fontSize = 48.0f,
				.text = "测试"
			}();

			Button
			{
				.widthMode = SizeMode::Pixels,
				.widthValue = 200.0f,
				.heightMode = SizeMode::Pixels,
				.heightValue = 100.0f,
				.color = btColor,
				.font = dyFont,
				.fontSize = 48.0f,
				.text = "测试",
				.onClick = [](core::World2D& world, core::entity id)
				{
					auto& ctrl = *world.getDoubleBuffer<ui::yui::ControlCom>()->inactive()->get(id);
					ctrl.isVisible = !ctrl.isVisible;
				}
			}();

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
				.roundness = 0.1f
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
		
	ebbglow::rsc::SharedShader shader = ebbglow::gfx::GetDefaultSDFShader();
	while (!ebbglow::WindowShouldClose())
	{
		world.update();
		ebbglow::BeginDrawing();
		ebbglow::gfx::ClearBackground(ebbglow::colors::Black);
		world.draw();

		ebbglow::BeginShaderMode(shader);
		ebbglow::gfx::DrawText(dyFont, "FPS: " + std::to_string(static_cast<int>(1 / ebbglow::GetFrameTime())) + "测试文本\n然后是一大堆意义不明的测试文本组成的超级压力测试，\n让我们看看这个动态字体在一次性加载这一大堆CJK时会怎么样。\n会很耗时吗？会阻塞主线程吗？", {320.0f, 360.0f}, 80, 3);
		ebbglow::EndShaderMode();
		ebbglow::EndDrawing();
	}
}