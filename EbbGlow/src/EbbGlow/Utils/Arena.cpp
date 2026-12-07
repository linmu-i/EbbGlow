#include <EbbGlow/Utils/Arena.h>

namespace ebbglow::utils
{
	ArenaBlock::ArenaBlock(ArenaBlock&& other) noexcept : data(other.data), sz(other.sz), cursor(other.cursor)
	{
		other.data = nullptr;
		other.sz = 0;
		other.cursor = nullptr;
	}

	ArenaBlock& ArenaBlock::operator=(ArenaBlock&& other) noexcept
	{
		if (this == &other) return *this;
		delete[] data;
		data = other.data;
		sz = other.sz;
		cursor = other.cursor;
		other.data = nullptr;
		other.sz = 0;
		other.cursor = nullptr;
		return *this;
	}

	ArenaBlock::~ArenaBlock()
	{
		delete[] data;
		data = nullptr;
		sz = 0;
		cursor = nullptr;
	}

	uint8_t* ArenaBlock::nextPosition2N(size_t size, size_t align) noexcept
	{
		assert(!(align & align - 1) && "align必须为0或2的n次幂");

		size_t pos = static_cast<size_t>(cursor - data);
		if (pos > sz) return nullptr;

		size_t remaining = sz - pos;
		if (remaining < size) return nullptr;

		if (align < 2)
		{
			uint8_t* tmp = cursor;
			cursor += size;
			return tmp;
		}
		auto mask = static_cast<uintptr_t>(align) - 1;
		auto p = reinterpret_cast<uint8_t*>((reinterpret_cast<uintptr_t>(cursor) + mask) & (~mask));
		if (sz - size < static_cast<size_t>(p - data)) return nullptr;
		cursor = p + size;
		return p;
	}
}