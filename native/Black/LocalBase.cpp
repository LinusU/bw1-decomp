// Native implementation of the base of the objects that the original kept in a heap of their own.
#include <Black/LocalBase.h>

// BW1W120 005f8810 BW1M119 0110bb90
void LocalBase::operator delete(void* ptr, size_t size)
{
	Base::operator delete(ptr, size);
}
