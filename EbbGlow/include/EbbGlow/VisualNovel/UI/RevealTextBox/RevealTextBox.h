#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <EbbGlow/Core/World.h>
#include <EbbGlow/UI/YUI/YUI.h>

namespace ebbglow::visualnovel
{
	/// 已排版的一行：码点序列、逐字形起始光标位置、行宽。
	/// prefixWidths[i] 表示「绘制第 i 个字形前光标所在的位置」，
	/// 显形光标越过该位置时才显示这个字形，因此不会出现半个字。
	struct RevealLine
	{
		std::vector<int32_t> codepoints;
		std::vector<float> prefixWidths;
		float width = 0.0f;			///< 行内墨迹宽度（末字形起点 + 其 advance，不含尾部 spacing）
	};

	/// 逐字显形文本框：把 UTF-8 文本按 utils::WordWrap 排成多行，
	/// 再按「像素进度」逐行、逐字形推进显形。
	///
	/// 进度模型：
	///   - activeLine 正在显形的行；activePixel 该行已显形的宽度；
	///   - 一行显形完毕后剩余预算结转到下一行，直到 targetLine；
	///   - 显形只在字形边界落点（预算跨过某字形才显示），不会出现半个字。
	struct RevealTextBox
	{
		std::string rawText;			///< 原始文本，append/reset 与重排的输入
		std::vector<RevealLine> lines;	///< 重排结果

		rsc::SharedDynamicFont font;

		int lineWidth = 1280;			///< 换行宽度（像素）
		float lineGap = 10.0f;			///< 行间距（像素）
		float textSize = 32.0f;			///< 字号（像素）
		float spacing = 1.0f;			///< 字距（像素）
		Color textColor = colors::White;

		float speed = 2000.0f;			///< 显形速度（像素/秒）

		int activeLine = 0;				///< 当前显形到的行
		int targetLine = 0;				///< 需要显形到的最后一行
		float activePixel = 0.0f;		///< 当前行已显形宽度
		float targetPixel = 0.0f;		///< 当前行的目标宽度（= lines[activeLine].width）

		RevealTextBox() = default;
		RevealTextBox(std::string_view sv, const rsc::SharedDynamicFont& font,
			int lineWidth = 1280, float lineGap = 10.0f, float textSize = 32.0f, float spacing = 1.0f, float speed = 2000.0f);

		/// 重置为一段新文本，并从头开始显形。
		void reset(std::string_view sv);
		/// 在末尾追加文本（正文/下一段台词）；已显形部分保持不变，新内容继续显形。
		void append(std::string_view sv);
		/// 立即显形全部（点击跳过时使用）。
		void finish() noexcept;
		/// 推进显形进度；deltaTime 单位为秒。
		void advance(float deltaTime) noexcept;
		/// 全部显形完毕返回 true（texts 为空时视为已完毕）。
		bool isFinished() const noexcept;

	private:
		void rebuildLines();
	};

	/// 绘制时持有组件的值拷贝：绘制发生在 update 之后，
	/// 此时组件池已经 swap，引用活动池组件会读到上一帧的状态。
	class RevealTextBoxDraw : public core::DrawBase
	{
	private:
		RevealTextBox textBox;
		ui::yui::Transform transform;
		std::optional<Rect> viewPort;

		std::vector<int32_t> visibleBuffer;	///< 复用的前缀缓冲，避免每行每帧分配

	public:
		RevealTextBoxDraw(const RevealTextBox& textBox, ui::yui::Transform transform, std::optional<Rect> viewPort) :
			textBox(textBox), transform(transform), viewPort(viewPort) {
		}

		void draw() override;
	};

	class RevealTextBoxSystem : public core::SystemBase
	{
	private:
		core::DoubleComs<RevealTextBox>* textBoxes;
		core::DoubleComs<ui::yui::TransformCom>* trans;
		core::DoubleComs<ui::yui::ControlCom>* control;
		core::DoubleComs<ui::yui::ViewPortCom>* viewPort;
		core::DoubleComs<ui::yui::LayerCom>* layer;

		/// skip() 只入队，由系统在 update 里对写池执行 finish()：
		/// 外部直接写非活动池会被本系统的 “*ina = act” 整体覆盖，写活动池则破坏读池约定。
		std::vector<core::entity> skipRequests;

	public:
		RevealTextBoxSystem(core::DoubleComs<RevealTextBox>* textBoxes,
			core::DoubleComs<ui::yui::TransformCom>* trans,
			core::DoubleComs<ui::yui::ControlCom>* control,
			core::DoubleComs<ui::yui::ViewPortCom>* viewPort,
			core::DoubleComs<ui::yui::LayerCom>* layer) :
			textBoxes(textBoxes), trans(trans), control(control), viewPort(viewPort), layer(layer) {
		}

		explicit RevealTextBoxSystem(core::World2D& world);

		void update() override;

		/// 请求立即完成某个文本框的显形（点击跳过）。
		/// 在下一帧 update 中生效；若在系统阶段、RevealTextBoxSystem 之前调用，则同帧生效。
		void skip(core::entity id);
	};

	/// 注册组件池与系统。需先调用 ui::yui::ApplyYUI()，因为依赖 Transform/Control/ViewPort/LayerCom。
	void ApplyRevealTextBox(core::World2D& world);
}
