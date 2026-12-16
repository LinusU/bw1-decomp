#include "LocalBase.h"
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */

#include <Lionhead/LHLib/ver5.0/LHHeap2.h> /* For class UniqueKeyHeap */

extern UniqueKeyHeap* LocalObjectHeap;

// BW1W120 005f8790 BW1M119 010a09e0
void* LocalBase::operator new(size_t size, const char* file_name, uint32_t line)
{
	return LocalBase::operator new(size);
}

// BW1W120 005f87f0 BW1M119 null
void* LocalBase::operator new(size_t size)
{
	return LocalObjectHeap->New(size);
}

// BW1W120 005f8810 BW1M119 0110bb90
void LocalBase::operator delete(void* ptr, size_t size)
{
	LocalObjectHeap->Delete(ptr, size);
}

// BW1W120 005f8870 BW1M119 0110bac0
void SpellSeedGraphic::operator delete(void* ptr, size_t size)
{
	::operator delete(ptr);
}
