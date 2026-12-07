#pragma once

#include <concepts>
#include <type_traits>
#include <cassert>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <utility>

namespace ebbglow::utils
{
	class ArenaBlock
	{
	private:
		uint8_t* data;
		size_t sz;
		uint8_t* cursor;

	public:
		explicit ArenaBlock(size_t sz) : data(new uint8_t[sz]), sz(sz), cursor(data) {}
		ArenaBlock(const ArenaBlock&) = delete;
		ArenaBlock(ArenaBlock&& other) noexcept;
		ArenaBlock& operator=(const ArenaBlock&) = delete;
		ArenaBlock& operator=(ArenaBlock&& other) noexcept;
		~ArenaBlock();

		uint8_t* nextPosition2N(size_t size, size_t align = 0) noexcept;

		void reset() noexcept { cursor = data; }
	};

	template<typename Base, typename T>
	concept DestructibleFrom = std::derived_from<T, Base>&& std::has_virtual_destructor_v<Base>;

	template<typename Base>
	class Arena
	{
	private:
		std::vector<ArenaBlock> big;

		std::vector<ArenaBlock> blocks;
		std::vector<Base*> bases;

		size_t blockSize;

		size_t activeBlock;

		template<typename T, typename... Args>
		T* onlyCreate(Args&&... args)
		{
			if (sizeof(T) + alignof(T) - 1 > blockSize)
			{
				big.push_back(ArenaBlock{ sizeof(T) + alignof(T) - 1 });
				auto p = big.back().nextPosition2N(sizeof(T), alignof(T));
				new (p) T( std::forward<Args>(args)... );
				return reinterpret_cast<T*>(p);
			}

			if (blocks.empty())
			{
				blocks.push_back(ArenaBlock{ blockSize });
			}

			auto p = blocks[activeBlock].nextPosition2N(sizeof(T), alignof(T));
			if (!p)
			{
				++activeBlock;
				if (activeBlock >= blocks.size()) blocks.push_back(ArenaBlock{ blockSize });
				p = blocks[activeBlock].nextPosition2N(sizeof(T), alignof(T));
			}
			new (p) T( std::forward<Args>(args)... );
			return reinterpret_cast<T*>(p);
		}

		void destroyAll() noexcept
		{
			for (auto it = bases.rbegin(); it != bases.rend(); ++it)
			{
				std::destroy_at(*it);
			}
			bases.clear();
		}

	public:
		Arena(size_t blockSize = 1024 * 16) : blockSize(blockSize), activeBlock(0) {}
		Arena(const Arena&) = delete;
		Arena(Arena&& other) noexcept : big(std::move(other.big)), blocks(std::move(other.blocks)), bases(std::move(other.bases)), blockSize(other.blockSize), activeBlock(other.activeBlock)
		{
			other.bases.clear();
			other.activeBlock = 0;
		}
		Arena& operator=(const Arena&) = delete;
		Arena& operator=(Arena&& other) noexcept
		{
			if (this == &other) return *this;
			destroyAll();
			big = std::move(other.big);
			blocks = std::move(other.blocks);
			bases = std::move(other.bases);

			blockSize = other.blockSize;
			activeBlock = other.activeBlock;

			other.bases.clear();
			other.activeBlock = 0;

			return *this;
		}
		~Arena()
		{
			destroyAll();
		}

		template<typename T, typename... Args> requires DestructibleFrom<Base, T>
		T* create(Args&&... args)
		{
			T* p = onlyCreate<T>(std::forward<Args>(args)...);
			bases.push_back(static_cast<Base*>(p));
			return p;
		}

		template<typename T, typename... Args> requires std::is_trivially_destructible_v<T>
		T* create(Args&&... args)
		{
			T* p = onlyCreate<T>(std::forward<Args>(args)...);
			return p;
		}

		void reset()
		{
			destroyAll();
			big.clear();

			for (auto& block : blocks)
			{
				block.reset();
			}

			activeBlock = 0;
		}
	};
}