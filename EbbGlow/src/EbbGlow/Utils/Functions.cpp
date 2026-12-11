#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <chrono>

#include <EbbGlow/Utils/Functions.h>

#include <raylib.h>
#include "../Resources/ResourceCreator.h"

namespace
{
	bool IsBreakPoint(int32_t codepoint)
	{
		// 1. ASCII 空白字符 (0-127)
		// 注意：使用 static_cast<unsigned char> 是 std::isspace 的安全最佳实践
		if (codepoint > 0 && codepoint < 128 && std::isspace(codepoint)) {
			return true;
		}

		// 2. CJK 统一表意文字：基本区 + 扩展 A 区 (最常用，放在前面提高性能)
		if ((0x3400 <= codepoint && codepoint <= 0x4DBF) ||  // CJK Extension A
			(0x4E00 <= codepoint && codepoint <= 0x9FFF)) {  // CJK Basic (基本区)
			return true;
		}

		// 3. 特殊的 CJK 字符：汉字“〇” (IDEOGRAPHIC NUMBER ZERO)
		// 它位于 CJK 符号和标点区，但语义上是汉字，通常允许断行
		if (codepoint == 0x3007) {
			return true;
		}

		// 4. CJK 统一表意文字扩展区 B ~ F, I (位于第 2 辅助平面, Supplementary Ideographic Plane)
		if ((0x20000 <= codepoint && codepoint <= 0x2A6DF) ||  // Ext B
			(0x2A700 <= codepoint && codepoint <= 0x2B73F) ||  // Ext C
			(0x2B740 <= codepoint && codepoint <= 0x2B81F) ||  // Ext D
			(0x2B820 <= codepoint && codepoint <= 0x2CEAF) ||  // Ext E
			(0x2CEB0 <= codepoint && codepoint <= 0x2EBEF) ||  // Ext F
			(0x2EBF0 <= codepoint && codepoint <= 0x2EE5F)) {  // Ext I
			return true;
		}

		// 5. CJK 统一表意文字扩展区 G, H, J (位于第 3 辅助平面, Tertiary Ideographic Plane)
		if ((0x30000 <= codepoint && codepoint <= 0x3134F) ||  // Ext G
			(0x31350 <= codepoint && codepoint <= 0x323AF) ||  // Ext H
			(0x323B0 <= codepoint && codepoint <= 0x3347F)) {  // Ext J
			return true;
		}

		// 6. CJK 兼容表意文字 (为了兼容旧编码如 Big5/GB2312 而单独收录的变体字)
		if ((0xF900 <= codepoint && codepoint <= 0xFAFF) ||    // Compatibility Ideographs
			(0x2F800 <= codepoint && codepoint <= 0x2FA1F)) {  // Compatibility Ideographs Supplement
			return true;
		}

		// 其他字符（如英文字母、标点符号、Emoji等）不作为 CJK 断点
		return false;
	}
}

namespace ebbglow::utils
{
	Vec2 MeasureTextSize(const rsc::SharedFont& font, const std::string& text, float textSize, float spacing) noexcept
	{
		Vector2 result = MeasureTextEx(*(static_cast<const Font*>(font.get())), text.c_str(), textSize, spacing);
		return { result.x, result.y };
	}

	Vec2 MeasureTextSize(const rsc::SharedDynamicFont& font, const std::string& text, float textSize, float spacing) noexcept
	{
		if (!font.valid()) return{};
		if (text.empty()) return{};

		float lineWidth = 0;

		float scale = textSize / font.fontSize();
		float lineGap = font.lineGap() * scale;

		Vec2 result{ 0, textSize + lineGap };

		for (size_t i = 0; i < text.size();)
		{
			int codepointSize = 0;
			int codepoint = GetCodepointNext(&text[i], &codepointSize);
			i += codepointSize;

			if (codepoint == '\n')
			{
				result.x = std::max(result.x, lineWidth);
				result.y += (textSize + lineGap);
				lineWidth = 0;
				continue;
			}
			
			auto glyph = font.getGlyphInfo(codepoint);
			if (glyph.glyphInfoOpt)
			{
				lineWidth += glyph.glyphInfoOpt->advanceX * scale + spacing;
			}
		}
		result.x = std::max(result.x, lineWidth);

		if (result.x > 0) result.x -= spacing;
		result.y -= lineGap;
		return { result.x, result.y };
	}

	rsc::SharedFont DynamicLoadFont(const rsc::SharedFile& fontData, const std::vector<int>& codepoints, int fontSize, rsc::FontType type) noexcept
	{
		if (!fontData.valid()) return rsc::SharedFont();
		std::string fileNameTmp = fontData.fileName().string();
		const char* p = fileNameTmp.c_str();
		while (*p != '\0') ++p;
		while (*p != '.' && p != fileNameTmp.c_str()) --p;
		if (*p != '.') return rsc::SharedFont();

		std::vector<int> uniqueCodePoints;
		{
			std::unordered_set<int> seen;
			for (int i = 0; i < codepoints.size(); ++i) {
				if (seen.insert(codepoints[i]).second) {
					uniqueCodePoints.push_back(codepoints[i]);
				}
			}
		}

		uniqueCodePoints.push_back(0x4E00);
		uniqueCodePoints.push_back(0x4E00);
		uniqueCodePoints.push_back(0x4E00);
		//raylib神秘bug，据issue反馈，可能因为字体大小预测不准确导致末尾字符丢失
		//且此问题一直未修复，因此采取临时方案，在末尾添加几个字符，确保正确加载

		rsc::ResourceCreator creator;
		if (type == rsc::FontType::Default)
		{
			Font font = LoadFontFromMemory(p, fontData.get(), static_cast<int>(fontData.size()), static_cast<int>(fontSize), uniqueCodePoints.data(), static_cast<int>(uniqueCodePoints.size()));
			SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
			rsc::SharedFont result = creator.CreateFont(font);
			return result;
		}
		else if (type == rsc::FontType::SDF)
		{
			if (strcmp(p, ".ttf"))
			{
				return rsc::SharedFont();
			}
			Font sdfFont = {};
			sdfFont.baseSize = fontSize;
			sdfFont.glyphs = LoadFontData(fontData.get(), static_cast<int>(fontData.size()), fontSize, uniqueCodePoints.data(), static_cast<int>(uniqueCodePoints.size()), FONT_SDF, &sdfFont.glyphCount);
			//sdfFont.glyphCount = uniqueCodePoints.size();
			Image atlas = GenImageFontAtlas(sdfFont.glyphs, &sdfFont.recs, static_cast<int>(uniqueCodePoints.size()), fontSize, 2, 1);
			sdfFont.texture = LoadTextureFromImage(atlas);
			sdfFont.glyphPadding = 2;
			UnloadImage(atlas);
			SetTextureFilter(sdfFont.texture, TEXTURE_FILTER_BILINEAR);
			return creator.CreateFont(sdfFont);
		}
		return rsc::SharedFont();
	}
	rsc::SharedFont DynamicLoadFont(const rsc::SharedFile& fontData, const std::string& text, int fontSize, rsc::FontType type) noexcept
	{
		std::vector<int> codepoints = ToCodepoints(text);
		return DynamicLoadFont(fontData, codepoints, fontSize, type);
	}

struct CodepointsOwner {
	int* data;
	int count;
	CodepointsOwner(const char* text) {
		data = ::LoadCodepoints(text, &count);
	}
	~CodepointsOwner() {
		if (data) ::UnloadCodepoints(data);
	}
};

struct WidthCache {
	const Font& font;
	float fontSize;
	float spacing;
	mutable std::unordered_map<int, float> cache;

	WidthCache(const Font& f, float fs, float sp) : font(f), fontSize(fs), spacing(sp) {}

	float getWidth(int codepoint) const {
		if (codepoint == '\n' || codepoint == '\r') return 0.0f;
		auto it = cache.find(codepoint);
		if (it != cache.end()) return it->second;

		// 获取字符宽度 (Raylib 逻辑)
		GlyphInfo gi = GetGlyphInfo(font, codepoint);
		float width = 0.0f;
		if (gi.advanceX > 0) {
			width = gi.advanceX * fontSize / static_cast<float>(font.baseSize);
		}
		else {
			// Fallback 测量
			int cp = codepoint;
			char* u8 = LoadUTF8(&cp, 1);
			if (u8) {
				width = MeasureTextEx(font, u8, fontSize, 0.0f).x;
				UnloadUTF8(u8);
			}
		}
		cache[codepoint] = width;
		return width;
	}

	float measureRange(const int* cp, int begin, int end) const {
		if (begin >= end) return 0.0f;
		float sum = 0.0f;
		for (int i = begin; i < end; ++i) {
			sum += getWidth(cp[i]);
			if (i > begin) sum += spacing;
		}
		return sum;
	}
};

std::vector<std::vector<int>> TextLineCalculateWithWordWrap(
	const std::string& text,
	float fontSize,
	float spacing,
	const rsc::SharedFont& font,
	float maxLength) noexcept
{
	if (text.empty() || maxLength <= 0.0f) return {};

	CodepointsOwner cpOwner(text.c_str());
	if (cpOwner.count <= 0 || !cpOwner.data) return {};

	WidthCache wcache(*static_cast<const Font*>(font.get()), fontSize, spacing);
	std::vector<std::vector<int>> result;

	int* codepoints = cpOwner.data;
	int totalCount = cpOwner.count;
	int cursor = 0;

	while (cursor < totalCount) {
		// 1. 处理显式换行符 (Hard Break)
		if (codepoints[cursor] == '\n') {
			result.emplace_back(); // 压入一个空行
			cursor++;
			continue;
		}

		// 2. 找到当前段落的终点（直到下一个 \n 或文本末尾）
		int paragraphEnd = cursor;
		while (paragraphEnd < totalCount && codepoints[paragraphEnd] != '\n') {
			paragraphEnd++;
		}

		// 3. 对该段落进行软换行计算 (Soft Wrap)
		int lineStart = cursor;
		while (lineStart < paragraphEnd) {
			int lineEnd = lineStart;
			float currentWidth = 0.0f;
			int lastSpaceIdx = -1;

			// 尝试向当前行添加字符
			while (lineEnd < paragraphEnd) {
				float charW = wcache.getWidth(codepoints[lineEnd]);
				float addW = (lineEnd > lineStart ? spacing : 0.0f) + charW;

				if (currentWidth + addW > maxLength) {
					// 超长了！
					if (lastSpaceIdx != -1) {
						// 如果这一行有空格，断在最后一个空格处
						lineEnd = lastSpaceIdx + 1;
					}
					// 如果没空格或者是单词太长，就强制在此处断开
					// 如果 lineEnd == lineStart，说明第一个字符就超长了，强制保留一个
					if (lineEnd == lineStart) lineEnd++;
					break;
				}

				if (codepoints[lineEnd] == ' ') {
					lastSpaceIdx = lineEnd;
				}

				currentWidth += addW;
				lineEnd++;
			}

			// 4. 提取当前行内容并进行 Trim
			int trimEnd = lineEnd;
			// 去掉行末空格（不影响下一行读取）
			while (trimEnd > lineStart && codepoints[trimEnd - 1] == ' ') {
				trimEnd--;
			}

			// 即使是空行（如果原文本此处有字符但被trim了），我们也压入，除非真的没内容
			// 但在段落内部循环，通常能保证有内容
			result.emplace_back(codepoints + lineStart, codepoints + trimEnd);

			// 5. 更新 lineStart
			lineStart = lineEnd;

			// 自动换行优化：如果下一行开头是空格，跳过它（避免文字靠左不对齐）
			// 注意：这只针对“自动换行”产生的行首空格，手动换行 \n 后的空格在下一步处理
			while (lineStart < paragraphEnd && codepoints[lineStart] == ' ') {
				lineStart++;
			}
		}

		// 6. 移动游标到段落末尾（跳过已经处理完毕的段落内容）
		cursor = paragraphEnd;
		if (cursor < totalCount && codepoints[cursor] == '\n') {
			cursor++; // 跳过该段落结尾的换行符，进入下一轮处理
		}
	}

	return result;
}
	
	
	
	std::vector<std::vector<int>> WordWrap(const std::string_view sv, const rsc::SharedDynamicFont& font, float fontSize, float spacing, float maxWidth, bool hardBreak)
	{
		if (sv.empty()) return {};
		if (!font.valid()) return {};

		std::vector<std::vector<int>> result;
		result.push_back({});

		float activeWidth = 0;
		int64_t lastBreakPoint = -1;
		float breakPointWidth = 0;
		float scale = static_cast<float>(fontSize) / font.fontSize();

		for (size_t i = 0; i < sv.size();)
		{
			int codepointSize = 0;
			int codepoint = ::GetCodepointNext(&sv[i], &codepointSize);
			i += codepointSize;

			if (codepoint == '\r') continue;
			if (codepoint == '\n')
			{
				while (!hardBreak && !result.back().empty())
				{
					if (0 < result.back().back() && result.back().back() < 128 && isspace(result.back().back())) result.back().pop_back();
					else break;
				}
				result.push_back({});
				lastBreakPoint = -1;
				activeWidth = 0;
				continue;
			}

			auto glyph = font.getGlyphInfo(codepoint);
			if (!glyph.glyphInfoOpt) continue;
			activeWidth += glyph.glyphInfoOpt->advanceX * scale;

			if (!hardBreak && IsBreakPoint(codepoint) && activeWidth <= maxWidth)
			{
				lastBreakPoint = static_cast<int64_t>(result.back().size()) + 1;
				breakPointWidth = activeWidth;
			}

			if (activeWidth > maxWidth)
			{
				if (hardBreak || lastBreakPoint < 0 || activeWidth - breakPointWidth > maxWidth)
				{
					result.push_back({});
					result.back().push_back(codepoint);
					activeWidth = glyph.glyphInfoOpt->advanceX * scale + spacing;
					lastBreakPoint = -1;
					breakPointWidth = 0;
					continue;
				}
				else
				{
					if (!hardBreak && codepoint > 0 && codepoint < 128 && std::isspace(codepoint))
					{
						activeWidth -= glyph.glyphInfoOpt->advanceX * scale;
						
						continue;
					}
					result.push_back({});
					auto& prev = result[result.size() - 2];
					auto& next = result.back();
					next.insert(next.end(), prev.begin() + lastBreakPoint, prev.end());
					prev.erase(prev.begin() + lastBreakPoint, prev.end());
					while (!prev.empty())
					{
						if (0 < prev.back() && prev.back() < 128 && isspace(prev.back())) prev.pop_back();
						else break;
					}
					next.push_back(codepoint);
					activeWidth = activeWidth - breakPointWidth;
					lastBreakPoint = -1;
					breakPointWidth = 0;
					continue;
				}
			}
			else
			{
				result.back().push_back(codepoint);
				activeWidth += spacing;
			}
		}

		return result;
	}

	float GetFrameTime() noexcept
	{
		return ::GetFrameTime();
	}

	std::string ToUTF8Text(const std::vector<int32_t>& codepoints) noexcept
	{
		char* u8 = LoadUTF8(codepoints.data(), static_cast<int>(codepoints.size()));
		std::string result(u8);
		UnloadUTF8(u8);
		return result;
	}
	std::vector<int32_t> ToCodepoints(const std::string& text) noexcept
	{
		int size;
		int32_t* cp = ::LoadCodepoints(text.c_str(), &size);
		std::vector<int32_t> result(cp, cp + size);
		UnloadCodepoints(cp);
		return result;
	}

	Vec2 ScreenSize() noexcept
	{
		return { static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()) };
	}

	rsc::SharedImage LoadImageFromTexture(const rsc::SharedTexture& texture)
	{
		if (!texture.valid()) return {};
		const ::Texture* tex = static_cast<const ::Texture*>(texture.get());
		::Image img = LoadImageFromTexture(*tex);
		rsc::ResourceCreator creator;
		return creator.CreateImage(img);
	}
	rsc::SharedImage LoadImageFromTexture(const rsc::SharedRenderTexture& texture)
	{
		if (!texture.valid()) return {};
		const ::RenderTexture* rndtex = static_cast<const ::RenderTexture*>(texture.get());
		const ::Texture* tex = static_cast<const ::Texture*>(&rndtex->texture);
		::Image img = LoadImageFromTexture(*tex);
		rsc::ResourceCreator creator;
		return creator.CreateImage(img);
	}
}