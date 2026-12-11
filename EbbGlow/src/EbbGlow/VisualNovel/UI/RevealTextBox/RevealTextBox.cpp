#include <EbbGlow/VisualNovel/UI/RevealTextBox/RevealTextBox.h>

#include <algorithm>

#include <EbbGlow/Graphics/Graphics.h>
#include <EbbGlow/Utils/Control.h>
#include <EbbGlow/Utils/Functions.h>

namespace ebbglow::visualnovel
{
	RevealTextBox::RevealTextBox(std::string_view sv, const rsc::SharedDynamicFont& font,
		int lineWidth, float lineGap, float textSize, float spacing, float speed) :
		font(font), lineWidth(lineWidth), lineGap(lineGap), textSize(textSize), spacing(spacing), speed(speed)
	{
		reset(sv);
	}

	void RevealTextBox::reset(std::string_view sv)
	{
		rawText.assign(sv);
		rebuildLines();

		activeLine = 0;
		activePixel = 0.0f;
		targetLine = lines.empty() ? 0 : static_cast<int>(lines.size()) - 1;
		targetPixel = lines.empty() ? 0.0f : lines.front().width;
	}

	void RevealTextBox::append(std::string_view sv)
	{
		// 追加可能导致最后一行重新折行，但 WordWrap 是贪心的，
		// 已完整排版好的前面的行不会变化，因此已显形进度可以直接保留。
		rawText.append(sv);
		rebuildLines();

		if (lines.empty())
		{
			activeLine = 0;
			activePixel = 0.0f;
			targetLine = 0;
			targetPixel = 0.0f;
			return;
		}

		targetLine = static_cast<int>(lines.size()) - 1;
		activeLine = std::clamp(activeLine, 0, targetLine);
		targetPixel = lines[static_cast<size_t>(activeLine)].width;
		activePixel = std::min(activePixel, targetPixel);
	}

	void RevealTextBox::finish() noexcept
	{
		if (lines.empty())
		{
			activeLine = 0;
			targetLine = 0;
			activePixel = 0.0f;
			targetPixel = 0.0f;
			return;
		}

		activeLine = static_cast<int>(lines.size()) - 1;
		targetLine = activeLine;
		activePixel = lines[static_cast<size_t>(activeLine)].width;
		targetPixel = activePixel;
	}

	void RevealTextBox::advance(float deltaTime) noexcept
	{
		if (lines.empty() || deltaTime <= 0.0f || speed <= 0.0f)
		{
			return;
		}

		float budget = deltaTime * speed;

		while (budget > 0.0f && !isFinished())
		{
			auto& line = lines[static_cast<size_t>(activeLine)];
			targetPixel = line.width;

			const float remain = line.width - activePixel;
			if (budget < remain)
			{
				activePixel += budget;
				return;
			}

			budget -= std::max(remain, 0.0f);
			activePixel = line.width;

			if (activeLine < targetLine)
			{
				++activeLine;
				activePixel = 0.0f;
				targetPixel = lines[static_cast<size_t>(activeLine)].width;
			}
		}
	}

	bool RevealTextBox::isFinished() const noexcept
	{
		if (lines.empty()) return true;
		if (activeLine > targetLine) return true;
		if (activeLine < targetLine) return false;
		return activePixel >= lines[static_cast<size_t>(activeLine)].width;
	}

	void RevealTextBox::rebuildLines()
	{
		lines.clear();
		if (rawText.empty() || !font.valid() || font.fontSize() <= 0 || lineWidth <= 0 || textSize <= 0.0f)
		{
			return;
		}

		const float scale = textSize / static_cast<float>(font.fontSize());
		auto wrapped = utils::WordWrap(rawText, font, textSize, spacing, static_cast<float>(lineWidth), false);

		lines.reserve(wrapped.size());
		for (auto& codepoints : wrapped)
		{
			RevealLine line;
			line.codepoints.reserve(codepoints.size());
			line.prefixWidths.reserve(codepoints.size());

			float cursor = 0.0f;
			float lastAdvance = 0.0f;
			for (int32_t codepoint : codepoints)
			{
				auto glyph = font.getGlyphInfo(codepoint);
				if (!glyph.glyphInfoOpt) continue;	// 无字形的码点（控制符等）不占位

				const float advance = glyph.glyphInfoOpt->advanceX * scale;

				line.codepoints.push_back(codepoint);
				line.prefixWidths.push_back(cursor);	// 该字形的起始光标位置
				lastAdvance = advance;
				cursor += advance + spacing;
			}

			if (!line.codepoints.empty())
			{
				line.width = line.prefixWidths.back() + lastAdvance;
			}
			lines.push_back(std::move(line));
		}
	}

	void RevealTextBoxDraw::draw()
	{
		if (!textBox.font.valid())
		{
			return;
		}

		if (viewPort.has_value())
		{
			BeginScissorMode(*viewPort);
		}

		const bool isSDF = textBox.font.fontType() == rsc::FontType::SDF;

		auto renderLines = [this]()
			{
				const float scale = transform.scale;
				const float lineHeight = (textBox.textSize + textBox.lineGap) * scale;
				Vec2 cursor = transform.position + transform.pivot * (1.0f - scale);

				const int lastLine = std::min(textBox.activeLine, static_cast<int>(textBox.lines.size()) - 1);
				for (int i = 0; i <= lastLine; ++i)
				{
					const auto& line = textBox.lines[static_cast<size_t>(i)];
					// 已显形完毕的行整行绘制；当前行按 activePixel 截断到字形边界
					const float limit = (i < textBox.activeLine) ? line.width : textBox.activePixel;

					size_t count = 0;
					while (count < line.prefixWidths.size() && line.prefixWidths[count] <= limit)
					{
						++count;
					}

					if (count > 0)
					{
						visibleBuffer.assign(line.codepoints.begin(), line.codepoints.begin() + static_cast<ptrdiff_t>(count));
						gfx::DrawTextCodepoints(textBox.font, visibleBuffer, cursor,
							textBox.textSize * scale, textBox.spacing * scale, textBox.textColor);
					}

					cursor.y += lineHeight;
				}
			};

		if (isSDF)
		{
			ShaderModeGuard guard{ gfx::GetDefaultSDFShader() };
			renderLines();
		}
		else
		{
			renderLines();
		}

		if (viewPort.has_value())
		{
			EndScissorMode();
		}
	}

	RevealTextBoxSystem::RevealTextBoxSystem(core::World2D& world) :
		textBoxes(world.getDoubleBuffer<RevealTextBox>()),
		trans(world.getDoubleBuffer<ui::yui::TransformCom>()),
		control(world.getDoubleBuffer<ui::yui::ControlCom>()),
		viewPort(world.getDoubleBuffer<ui::yui::ViewPortCom>()),
		layer(world.getDoubleBuffer<ui::yui::LayerCom>())
	{
	}

	void RevealTextBoxSystem::update()
	{
		// 取出本帧的跳过请求；系统是写池的唯一写入者，外部只入队
		std::vector<core::entity> skips;
		skips.swap(skipRequests);

		textBoxes->active()->forEach([this, &skips](core::entity id, RevealTextBox&)
			{
				auto* ina = textBoxes->inactive()->get(id);
				if (!ina) return;

				// 活动池 -> 写池的整体同步由 World2D::update() 开头的 sync() 完成，
				// 这里不能再整块覆盖，否则会抹掉同帧更早的系统对写池的修改。
				if (!ui::yui::IsVisible(control->active(), id)) return;

				if (std::find(skips.begin(), skips.end(), id) != skips.end())
				{
					ina->finish();
				}
				else if (!ina->isFinished())
				{
					ina->advance(utils::GetFrameTime());
				}

				ui::yui::Transform finalTrans = ui::yui::GetFinalTransform(ui::yui::GetTransforms(trans->active(), id));
				auto viewPortOpt = ui::yui::GetFinalViewPort(viewPort->active(), trans->active(), id);

				auto* layerCom = layer->active()->get(id);
				if (!layerCom) return;

				layerCom->layer->create<RevealTextBoxDraw>(layerCom->priority, *ina, finalTrans, viewPortOpt);
			});
	}

	void RevealTextBoxSystem::skip(core::entity id)
	{
		skipRequests.push_back(id);
	}

	void ApplyRevealTextBox(core::World2D& world)
	{
		world.addPool<RevealTextBox>();
		world.addSystem(RevealTextBoxSystem(world));
	}
}
