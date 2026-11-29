#pragma once

#include <atomic>
#include <memory>

#include <EbbGlow/Resources/SharedRenderTexture.h>
#include <EbbGlow/Resources/SharedFont.h>
#include <EbbGlow/Utils/ThreadPool.h>

namespace ebbglow::resource
{
	struct GlyphInfo
	{
		int32_t codepoint = 0;
		int offsetX = 0;
		int offsetY = 0;
		int advanceX = 0;
	};

	struct FontTextureInfo
	{
		Rect rect;
		SharedTexture texture;
	};

	struct GlyphGenerateResult
	{
		constexpr static uint8_t Success = 0;
		constexpr static uint8_t Generating = 1;
		constexpr static uint8_t InvalidFont = 2;
		constexpr static uint8_t InvalidCodepoint = 3;
		constexpr static uint8_t Existed = 4;
		constexpr static uint8_t UnknownError = 5;
		std::shared_ptr<std::atomic<uint8_t>> status;

		uint8_t getStatus() const noexcept
		{
			return status ? status->load() : UnknownError;
		}
	};

	struct Glyph
	{
		std::optional<GlyphInfo> glyphInfoOpt;
		std::optional<FontTextureInfo> textureInfoOpt;
	};

	class SharedDynamicFont
	{
	private:
		void* data = nullptr;

		bool syncGenerateBitmapGlyph(int32_t codepoint) const noexcept;
		GlyphGenerateResult asyncGenerateBitmapGlyph(int32_t codepoint) const noexcept;

		bool syncGenerateSDFGlyph(int32_t codepoint, float onedgeValue, int sdfPadding, float sdfScale) const noexcept;
		GlyphGenerateResult asyncGenerateSDFGlyph(int32_t codepoint, float onedgeValue, int sdfPadding, float sdfScale) const noexcept;

		

	public:
		SharedDynamicFont() noexcept;
		SharedDynamicFont(const std::filesystem::path& fontPath, int fontSize, FontType fontType, utils::ThreadPool* threadPool = nullptr, int texturePageWidth = 2048, int texturePageHeight = 2048) noexcept;
		SharedDynamicFont(const SharedFile& fontData, int fontSize, FontType fontType, utils::ThreadPool* threadPool = nullptr, int texturePageWidth = 2048, int texturePageHeight = 2048, int padding = 0, int sdfPadding = 8, uint8_t onedgeValue = 128, float sdfScale = 1.0f) noexcept;

		SharedDynamicFont(const SharedDynamicFont& other) noexcept;
		SharedDynamicFont(SharedDynamicFont&& other) noexcept;

		SharedDynamicFont& operator=(const SharedDynamicFont& other) noexcept;
		SharedDynamicFont& operator=(SharedDynamicFont&& other) noexcept;

		~SharedDynamicFont() noexcept;

		void uploadGlyphTexture() const noexcept;
		Glyph getGlyphInfo(int32_t codepoint) const noexcept;

		int fontSize() const noexcept;
		FontType fontType() const noexcept;

		int ascent() const noexcept;
		int descent() const noexcept;
		int lineGap() const noexcept;

		void destroy() noexcept;
		bool valid() const noexcept { return data != nullptr; }
		
	};
}