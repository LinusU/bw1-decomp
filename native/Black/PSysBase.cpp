// Native implementations of the particle engine's base class. The original allocated its objects from
// pools of fixed-size blocks; here they come from the heap.
#include <Black/PSysBase.h>

// BW1W120 006755b0 BW1M119 null
void* PSysBase::operator new(size_t size, const char* file_name, uint32_t line)
{
	return ::operator new(size);
}

// BW1W120 00675940 BW1M119 01094370
void PSysBase::operator delete(void* ptr, size_t size)
{
	::operator delete(ptr);
}

// BW1W120 006759c0 BW1M119 010892a0
PSysBase::~PSysBase()
{
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}
