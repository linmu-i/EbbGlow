#include <EbbGlow/Resources/SharedDynamicFont.h>

#include <unordered_map>
#include <unordered_set>
#include <cassert>

#include <stb/stb_truetype.h>

#include <raylib.h>
#include <rlgl.h>

#include "ResourceCreator.h"

#include <chrono>

namespace
{
	using namespace ebbglow::resource;

	struct GlyphDataBuffer
	{
		static constexpr uint8_t Bitmap = 0;
		static constexpr uint8_t SDF = 1;
		static constexpr uint8_t NewArr = 255;

		uint8_t* buffer = nullptr;
		uint8_t type = NewArr;

		int width = 0;
		int height = 0;

		int xoff = 0;
		int yoff = 0;

		GlyphDataBuffer() = default;

		GlyphDataBuffer(GlyphDataBuffer&) = delete;
		GlyphDataBuffer(GlyphDataBuffer&& other) noexcept
		{
			buffer = other.buffer;
			type = other.type;
			width = other.width;
			height = other.height;
			xoff = other.xoff;
			yoff = other.yoff;
			other.buffer = nullptr;
		}
		GlyphDataBuffer& operator=(GlyphDataBuffer&) = delete;
		GlyphDataBuffer& operator=(GlyphDataBuffer&& other) noexcept
		{
			if (buffer)
			{
				switch (type)
				{
				case Bitmap:
					stbtt_FreeBitmap(buffer, nullptr);
					break;
				case SDF:
					stbtt_FreeSDF(buffer, nullptr);
					break;
				default:
					delete[] buffer;
				}
			}
			buffer = other.buffer;
			type = other.type;
			width = other.width;
			height = other.height;
			xoff = other.xoff;
			yoff = other.yoff;
			other.buffer = nullptr;
			return *this;
		}

		~GlyphDataBuffer()
		{
			if (buffer)
			{
				switch (type)
				{
				case Bitmap:
					stbtt_FreeBitmap(buffer, nullptr);
					break;
				case SDF:
					stbtt_FreeSDF(buffer, nullptr);
					break;
				default:
					delete[] buffer;
				}
				buffer = nullptr;
			}
		}
	};

	struct TexturePage
	{
		SharedTexture texture;
		int activeX;
		int activeY;
		int maxY;
	};

	struct DynamicFontBlock
	{
		std::atomic<size_t> refCnt;

		std::unordered_map<int32_t, std::pair<GlyphGenerateResult, std::shared_ptr<GlyphDataBuffer>>> generating;
		std::unordered_map<int32_t, Glyph> glyphs;

		std::vector<TexturePage> textures;
		int texturePageWidth = 2048;
		int texturePageHeight = 2048;

		int bufferHeight = 0;
		std::vector<uint8_t> uploadBuf;
		
		std::unordered_set<int32_t> failToLoad;

		SharedFile fontFile;

		int padding = 0;

		stbtt_fontinfo info{};

		ebbglow::utils::ThreadPool* threadPool = nullptr;

		int fontSize = 0;
		float scale = 0;
		int ascent = 0;
		int descent = 0;
		int lineGap = 0;

		ebbglow::resource::FontType fontType = ebbglow::resource::FontType::Default;
		uint8_t onedgeValue = 128;
		int sdfPadding = fontSize / 5;
		float sdfScale = static_cast<float>(onedgeValue) / sdfPadding;
	};

	enum class PlaceResult : uint8_t
	{
		InPlace,
		NewLine,
		NewPage,
		InvalidSize
	};

	PlaceResult PlaceCalculator(int texturePageWidth, int texturePageHeight, int x, int y, int maxY, int width, int height)
	{
		if (width > texturePageWidth || height > texturePageHeight)
		{
			return PlaceResult::InvalidSize;
		}
		if (y + height > texturePageHeight)
		{
			return PlaceResult::NewPage;
		}
		if (x + width > texturePageWidth && maxY + height > texturePageHeight)
		{
			return PlaceResult::NewPage;
		}
		if (x + width > texturePageWidth)
		{
			return PlaceResult::NewLine;
		}
		return PlaceResult::InPlace;
	}

	void ImgCpy(uint8_t* dst, const uint8_t* src, int64_t x, int64_t y, int64_t dstWidth, int64_t width, int64_t height) noexcept
	{
		for (uint64_t row = 0; row < height; ++row)
		{
			std::memcpy(dst + (y + row) * dstWidth + x, src + row * width, width);
		}
	}
}

namespace ebbglow::resource
{
	SharedDynamicFont::SharedDynamicFont() noexcept : data(nullptr) {}

	SharedDynamicFont::SharedDynamicFont(const SharedFile& fontFile, int fontSize, FontType fontType, utils::ThreadPool* threadPool, int texturePageWidth, int texturePageHeight, int padding, int sdfPadding, uint8_t onedgeValue, float sdfScale) noexcept : data(nullptr)
	{
		if (!fontFile.valid())
		{
			return;
		}
		
		stbtt_fontinfo fontInfo;
		if (!stbtt_InitFont(&fontInfo, (const unsigned char*)fontFile.get(), 0))
		{
			return;
		}
		
		data = new(std::nothrow) DynamicFontBlock();
		if (!data)
		{
			return;
		}

		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		block.fontFile = fontFile;
		block.refCnt = 1;
		block.fontType = fontType;
		block.fontSize = fontSize;
		block.threadPool = threadPool;
		block.info = fontInfo;
		block.scale = stbtt_ScaleForPixelHeight(&block.info, (float)fontSize);
		stbtt_GetFontVMetrics(&block.info, &block.ascent, &block.descent, &block.lineGap);
		block.ascent = static_cast<int>(block.ascent * block.scale);
		block.descent = static_cast<int>(block.descent * block.scale);
		block.lineGap = static_cast<int>(block.lineGap * block.scale);
		block.texturePageWidth = texturePageWidth;
		block.texturePageHeight = texturePageHeight;
		block.bufferHeight = fontType == FontType::SDF ? fontSize + 2 * sdfPadding : fontSize;
		block.uploadBuf.resize(static_cast<size_t>(texturePageWidth) * block.bufferHeight, 0);
		block.padding = padding;
		block.sdfPadding = sdfPadding;
		block.onedgeValue = static_cast<uint8_t>(onedgeValue);
		block.sdfScale = sdfScale;
	}

	SharedDynamicFont::SharedDynamicFont(const SharedDynamicFont& other) noexcept : data(other.data)
	{
		if (data)
		{
			++reinterpret_cast<DynamicFontBlock*>(data)->refCnt;
		}
	}

	SharedDynamicFont::SharedDynamicFont(SharedDynamicFont&& other) noexcept : data(other.data)
	{
		other.data = nullptr;
	}

	SharedDynamicFont& SharedDynamicFont::operator=(const SharedDynamicFont& other) noexcept
	{
		if (this->data != other.data)
		{
			destroy();
			data = other.data;
			if (data)
			{
				++reinterpret_cast<DynamicFontBlock*>(data)->refCnt;
			}
		}
		return *this;
	}

	SharedDynamicFont& SharedDynamicFont::operator=(SharedDynamicFont&& other) noexcept
	{
		if (this != &other)
		{
			destroy();
			data = other.data;
			other.data = nullptr;
		}
		return *this;
	}

	SharedDynamicFont::~SharedDynamicFont() noexcept
	{
		destroy();
	}

	void SharedDynamicFont::destroy() noexcept
	{
		if (data)
		{
			auto* block = reinterpret_cast<DynamicFontBlock*>(data);
			if (--block->refCnt == 0)
			{
				delete block;
			}
			data = nullptr;
		}
	}

	bool SharedDynamicFont::syncGenerateBitmapGlyph(int32_t codepoint) noexcept
	{
		if (!data)
		{
			return false;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
	
		if (block.generating.find(codepoint) != block.generating.end())
		{
			return false;
		}
		if (block.failToLoad.find(codepoint) != block.failToLoad.end())
		{
			return false;
		}
		if (block.glyphs.find(codepoint) != block.glyphs.end())
		{
			return true;
		}

		int xoff = 0;
		int yoff = 0;
		int width = 0;
		int height = 0;
		
		uint8_t* bitmap = stbtt_GetCodepointBitmap(&block.info, 0, block.scale, codepoint, &width, &height, &xoff, &yoff);
		if (!bitmap)
		{
			if (width > 0 && height > 0)
			{
				block.failToLoad.insert(codepoint);
				return false;
			}
		}
		GlyphDataBuffer	buffer;
		buffer.buffer = bitmap;
		buffer.width = width;
		buffer.height = height;
		buffer.type = GlyphDataBuffer::Bitmap;
		buffer.xoff = xoff;
		buffer.yoff = yoff;
		GlyphGenerateResult result{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Success) };

		block.generating.insert({ codepoint, { std::move(result), std::make_shared<GlyphDataBuffer>(std::move(buffer))}});

		int advanceX = 0;
		stbtt_GetCodepointHMetrics(&block.info, codepoint, &advanceX, nullptr);
		Glyph glyph;
		glyph.glyphInfoOpt = GlyphInfo{ .codepoint = codepoint, .advanceX = static_cast<int>(advanceX * block.scale) };
		block.glyphs.insert({ codepoint, std::move(glyph) });

		return true;
	}

	GlyphGenerateResult SharedDynamicFont::asyncGenerateBitmapGlyph(int32_t codepoint) noexcept
	{
		if (!data)
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);

		if (block.generating.find(codepoint) != block.generating.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Generating) };
		}
		if (block.failToLoad.find(codepoint) != block.failToLoad.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}
		if (block.glyphs.find(codepoint) != block.glyphs.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Existed) };
		}

		if (!block.threadPool)
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}

		int advanceX = 0;
		stbtt_GetCodepointHMetrics(&block.info, codepoint, &advanceX, nullptr);
		Glyph glyph;
		glyph.glyphInfoOpt = GlyphInfo{ .codepoint = codepoint, .advanceX = static_cast<int>(advanceX * block.scale) };
		block.glyphs.insert({ codepoint, std::move(glyph) });

		GlyphGenerateResult result{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Generating) };
		auto bufferPtr = std::make_shared<GlyphDataBuffer>();
		block.generating.insert({ codepoint, { result, bufferPtr } });

		auto task = [*this, codepoint, result, bufferPtr]()
		{
			auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
			int xoff = 0;
			int yoff = 0;
			int width = 0;
			int height = 0;
			uint8_t* bitmap = stbtt_GetCodepointBitmap(&block.info, 0, block.scale, codepoint, &width, &height, &xoff, &yoff);
			if (!bitmap)
			{
				if (width > 0 && height > 0)
				{
					result.status->store(GlyphGenerateResult::UnknownError);
					return;
				}
			}
			auto& buffer = *bufferPtr;
			buffer.buffer = bitmap;
			buffer.width = width;
			buffer.height = height;
			buffer.type = GlyphDataBuffer::Bitmap;
			buffer.xoff = xoff;
			buffer.yoff = yoff;
			result.status->store(GlyphGenerateResult::Success);
		};

		block.threadPool->enqueue(task);

		return result;
	}

	bool SharedDynamicFont::syncGenerateSDFGlyph(int32_t codepoint, float onedgeValue, int sdfPadding, float sdfScale) noexcept
	{
		if (!data)
		{
			return false;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		if (block.generating.find(codepoint) != block.generating.end())
		{
			return false;
		}
		if (block.failToLoad.find(codepoint) != block.failToLoad.end())
		{
			return false;
		}
		if (block.glyphs.find(codepoint) != block.glyphs.end())
		{
			return true;
		}
		int advanceX = 0;
		stbtt_GetCodepointHMetrics(&block.info, codepoint, &advanceX, nullptr);
		Glyph glyph;
		glyph.glyphInfoOpt = GlyphInfo{ .codepoint = codepoint, .advanceX = static_cast<int>(advanceX * block.scale) };
		block.glyphs.insert({ codepoint, std::move(glyph) });
		GlyphGenerateResult result{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Generating) };
		auto bufferPtr = std::make_shared<GlyphDataBuffer>();
		block.generating.insert({ codepoint, { result, bufferPtr } });
		uint8_t* sdfBuffer = stbtt_GetCodepointSDF(&block.info, block.scale, codepoint, sdfPadding, onedgeValue, sdfScale, &bufferPtr->width, &bufferPtr->height, &bufferPtr->xoff, &bufferPtr->yoff);
		
		if (!sdfBuffer)
		{
			if (bufferPtr->width > 0 && bufferPtr->height > 0)
			{
				result.status->store(GlyphGenerateResult::UnknownError);
				return false;
			}
			else
			{
				result.status->store(GlyphGenerateResult::UnknownError);
				return false;
			}
		}
		bufferPtr->buffer = sdfBuffer;
		bufferPtr->type = GlyphDataBuffer::SDF;
		result.status->store(GlyphGenerateResult::Success);
		return true;
	}

	GlyphGenerateResult SharedDynamicFont::asyncGenerateSDFGlyph(int32_t codepoint, float onedgeValue, int sdfPadding, float sdfScale) noexcept
	{
		if (!data)
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		if (block.generating.find(codepoint) != block.generating.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Generating) };
		}
		if (block.failToLoad.find(codepoint) != block.failToLoad.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}
		if (block.glyphs.find(codepoint) != block.glyphs.end())
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Existed) };
		}
		
		int advanceX = 0;
		stbtt_GetCodepointHMetrics(&block.info, codepoint, &advanceX, nullptr);
		Glyph glyph;
		glyph.glyphInfoOpt = GlyphInfo{ .codepoint = codepoint, .advanceX = static_cast<int>(advanceX * block.scale) };
		block.glyphs.insert({ codepoint, std::move(glyph) });
		
		GlyphGenerateResult result{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::Generating) };
		auto bufferPtr = std::make_shared<GlyphDataBuffer>();
		block.generating.insert({ codepoint, { result, bufferPtr } });
		if (!block.threadPool)
		{
			return GlyphGenerateResult{ std::make_shared<std::atomic<uint8_t>>(GlyphGenerateResult::UnknownError) };
		}
		auto task = [*this, codepoint, onedgeValue, sdfPadding, sdfScale, result, bufferPtr]()
		{
			 auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
			 uint8_t* sdfBuffer = stbtt_GetCodepointSDF(&block.info, block.scale, codepoint, sdfPadding, onedgeValue, sdfScale, &bufferPtr->width, &bufferPtr->height, &bufferPtr->xoff, &bufferPtr->yoff);
			 if (!sdfBuffer)
			 {
				 if (bufferPtr->width > 0 && bufferPtr->height > 0)
				 {
					 result.status->store(GlyphGenerateResult::UnknownError);
					 return;
				 }
				 else
				 {
					 result.status->store(GlyphGenerateResult::UnknownError);
					 return;
				 }
			 }
			 bufferPtr->buffer = sdfBuffer;
			 bufferPtr->type = GlyphDataBuffer::SDF;
			 result.status->store(GlyphGenerateResult::Success);
		};

		block.threadPool->enqueue(task);

		return result;
	}

	void SharedDynamicFont::uploadGlyphTexture() noexcept
	{
		if (!data) return;
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		auto newPage = [&block]()
			{
				TexturePage page = {};
				auto texId = rlLoadTexture(nullptr, block.texturePageWidth, block.texturePageHeight, RL_PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, 1);
				Texture newTexture = {};
				newTexture.id = texId;
				newTexture.width = block.texturePageWidth;
				newTexture.height = block.texturePageHeight;
				newTexture.mipmaps = 1;
				newTexture.format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
				SetTextureFilter(newTexture, TEXTURE_FILTER_BILINEAR);

				page.texture = ResourceCreator::CreateTexture(newTexture);

				block.textures.push_back(std::move(page));
			};
		if (block.textures.empty()) newPage();

		std::vector<std::pair<int32_t, std::shared_ptr<GlyphDataBuffer>>> succeeds;

		{
			std::vector<int32_t> fail;
			std::vector<int32_t> toErase;
			for (auto& generating : block.generating)
			{
				auto& [codepoint, pair] = generating;
				auto& [result, bufferPtr] = pair;
				auto status = result.getStatus();
				switch (status)
				{
				case GlyphGenerateResult::Generating:
					break;

				case GlyphGenerateResult::Success:
					assert(bufferPtr && "Glyph data was found without the generate function called.");
					succeeds.emplace_back(codepoint, bufferPtr);
					break;

				case GlyphGenerateResult::Existed:
					toErase.push_back(codepoint);
					break;

				case GlyphGenerateResult::InvalidCodepoint:
				case GlyphGenerateResult::InvalidFont:
				case GlyphGenerateResult::UnknownError:
				default:
					fail.push_back(codepoint);
					toErase.push_back(codepoint);
					break;
				}
			}

			for (auto codepoint : fail)
			{
				block.failToLoad.insert(codepoint);
			}
			for (auto codepoint : toErase)
			{
				block.generating.erase(codepoint);
			}
		}

		std::sort(succeeds.begin(), succeeds.end(), [](const auto& a, const auto& b) { return a.second->height < b.second->height; });

		auto it = succeeds.begin();

		{
			int lineWidth = std::clamp(block.texturePageWidth - block.textures.back().activeX, 0, block.texturePageWidth);
			int lineHeight = std::clamp(block.texturePageHeight - block.textures.back().activeY - block.padding, 0, block.bufferHeight);
			std::memset(block.uploadBuf.data(), 0, static_cast<size_t>(lineWidth) * lineHeight);

			int activeBufX = 0;
			int maxActBufY = 0;

			auto uploadBuf = [&block, &lineWidth, &maxActBufY, &activeBufX]
				{
					if (activeBufX == 0) return;
					auto& page = block.textures.back();
					auto id = page.texture.id();

					rlUpdateTexture(id, page.activeX, page.activeY, lineWidth, maxActBufY, RL_PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, block.uploadBuf.data());
					page.activeX += (lineWidth + block.padding);
					page.maxY = std::max(page.maxY, page.activeY + maxActBufY);
					if (page.activeX >= block.texturePageWidth)
					{
						page.activeX = 0;
						page.activeY = page.maxY + block.padding;
					}
				};

			for (; it != succeeds.end(); ++it)
			{
				auto& [codepoint, ptr] = *it;
				auto& buf = *ptr;

				if (buf.height > block.bufferHeight) break; // 所有过大字形不进入本打包上传阶段，交由后续逐个上传

				if (buf.width == 0 || buf.height == 0)
				{
					block.generating.erase(codepoint);
					continue; // 空白字形
				}
				if (!buf.buffer)
				{
					block.generating.erase(codepoint);
					block.failToLoad.insert(codepoint);
					continue;
				}

				if (buf.height > lineHeight || activeBufX + buf.width > lineWidth)// 放不下
				{
					if (activeBufX > 0)
					{
						uploadBuf();
					}

					auto place = PlaceCalculator(block.texturePageWidth, block.texturePageHeight, block.textures.back().activeX, block.textures.back().activeY, block.textures.back().maxY, buf.width, buf.height);
					switch (place)
					{
					case PlaceResult::InPlace:
						break;
					case PlaceResult::NewLine:
					{
						auto& page = block.textures.back();
						page.activeX = 0;
						page.activeY = page.maxY + block.padding;
						break;
					}
					case PlaceResult::NewPage:
						newPage();
						break;
					case PlaceResult::InvalidSize:
					default:
						block.failToLoad.insert(codepoint);
						block.generating.erase(codepoint);
						continue;
					}
					lineWidth = std::clamp(block.texturePageWidth - block.textures.back().activeX, 0, block.texturePageWidth);
					lineHeight = std::clamp(block.texturePageHeight - block.textures.back().activeY, 0, block.bufferHeight);
					activeBufX = 0;
					maxActBufY = 0;
					std::memset(block.uploadBuf.data(), 0, static_cast<size_t>(lineWidth) * lineHeight);
				}


				auto& actPage = block.textures.back();
				auto glyphIt = block.glyphs.find(codepoint);
				assert(glyphIt != block.glyphs.end() && "Glyph data was found without the generate function called.");
				assert(glyphIt->second.glyphInfoOpt && "Glyph data was found without the generate function called.");
				glyphIt->second.glyphInfoOpt->offsetX = buf.xoff;
				glyphIt->second.glyphInfoOpt->offsetY = buf.yoff;
				glyphIt->second.textureInfoOpt = FontTextureInfo{ .rect = Rect{ actPage.activeX + activeBufX, actPage.activeY, buf.width, buf.height }, .texture = actPage.texture };

				ImgCpy(block.uploadBuf.data(), buf.buffer, activeBufX, 0, lineWidth, buf.width, buf.height);
				maxActBufY = std::max(buf.height, maxActBufY);
				activeBufX += buf.width + block.padding;

				block.generating.erase(codepoint);
			}
			uploadBuf();
		}

		for (; it != succeeds.end(); ++it)
		{
			auto& [codepoint, ptr] = *it;
			auto& buf = *ptr;
			auto place = PlaceCalculator(block.texturePageWidth, block.texturePageHeight, block.textures.back().activeX, block.textures.back().activeY, block.textures.back().maxY, buf.width, buf.height);

			if (!buf.buffer)
			{
				block.failToLoad.insert(codepoint);
				block.generating.erase(codepoint);
				continue;
			}

			switch (place)
			{
			case PlaceResult::InPlace:
				break;
			case PlaceResult::NewLine:
			{
				auto& page = block.textures.back();
				page.activeX = 0;
				page.activeY = page.maxY + block.padding;
				break;
			}
			case PlaceResult::NewPage:
				newPage();
				break;
			case PlaceResult::InvalidSize:
			default:
				block.failToLoad.insert(codepoint);
				block.generating.erase(codepoint);
				continue;
			}

			auto& page = block.textures.back();

			auto glyphIt = block.glyphs.find(codepoint);
			assert(glyphIt != block.glyphs.end() && "Glyph data was found without the generate function called.");
			assert(glyphIt->second.glyphInfoOpt && "Glyph data was found without the generate function called.");
			glyphIt->second.glyphInfoOpt->offsetX = buf.xoff;
			glyphIt->second.glyphInfoOpt->offsetY = buf.yoff;
			glyphIt->second.textureInfoOpt = FontTextureInfo{ .rect = Rect{page.activeX, page.activeY, buf.width, buf.height}, .texture = page.texture };

			rlUpdateTexture(page.texture.id(), page.activeX, page.activeY, buf.width, buf.height, RL_PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, buf.buffer);
			page.activeX += (buf.width + block.padding);
			page.maxY = std::max(page.maxY, page.activeY + buf.height);

			block.generating.erase(codepoint);
		}
	}

	Glyph& SharedDynamicFont::getGlyphInfo(int32_t codepoint) noexcept
	{
		static Glyph emptyGlyph;
		if (!data)
		{
			return emptyGlyph;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		auto it = block.glyphs.find(codepoint);
		if (it != block.glyphs.end())
		{
			return it->second;
		}

		if (block.failToLoad.find(codepoint) != block.failToLoad.end())
		{
			return emptyGlyph;
		}

		if (block.fontType == FontType::SDF)
		{
			if (block.threadPool)
			{
				auto result = asyncGenerateSDFGlyph(codepoint, block.onedgeValue, block.sdfPadding, block.sdfScale);
				switch (result.getStatus())
				{
				case GlyphGenerateResult::Success:	
				case GlyphGenerateResult::Generating:
				case GlyphGenerateResult::Existed:
					return block.glyphs[codepoint];
				case GlyphGenerateResult::InvalidCodepoint:
				case GlyphGenerateResult::InvalidFont:
				case GlyphGenerateResult::UnknownError:
					block.failToLoad.insert(codepoint);
					return emptyGlyph;
				}
			}
			else
			{
				if (!syncGenerateSDFGlyph(codepoint, block.onedgeValue, block.sdfPadding, block.sdfScale))
				{
					return emptyGlyph;
				}
				return block.glyphs[codepoint];
			}
		}
		else
		{
			if (block.threadPool)
			{
				auto result = asyncGenerateBitmapGlyph(codepoint);
				switch (result.getStatus())
				{
				case GlyphGenerateResult::Success:
				case GlyphGenerateResult::Generating:
				case GlyphGenerateResult::Existed:
					return block.glyphs[codepoint];
				case GlyphGenerateResult::InvalidCodepoint:
				case GlyphGenerateResult::InvalidFont:
				case GlyphGenerateResult::UnknownError:
					block.failToLoad.insert(codepoint);
					return emptyGlyph;
				}
			}
			else
			{
				if (!syncGenerateBitmapGlyph(codepoint))
				{
					return emptyGlyph;
				}
				return block.glyphs[codepoint];
			}
		}
		
	}

	int SharedDynamicFont::fontSize() const noexcept
	{
		if (!data)
		{
			return 0;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		return block.fontSize;
	}

	FontType SharedDynamicFont::fontType() const noexcept
	{
		if (!data)
		{
			return FontType::Default;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		return block.fontType;
	}

	int SharedDynamicFont::ascent() const noexcept
	{
		if (!data)
		{
			return 0;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		return block.ascent;
	}

	int SharedDynamicFont::descent() const noexcept
	{
		if (!data)
		{
			return 0;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		return block.descent;
	}

	int SharedDynamicFont::lineGap() const noexcept
	{
		if (!data)
		{
			return 0;
		}
		auto& block = *reinterpret_cast<DynamicFontBlock*>(data);
		return block.lineGap;
	}
}