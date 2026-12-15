#include "LocalBase.h"
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */

// BW1W120 005f8810 BW1M119 0110bb90
void LocalBase::operator delete(void* ptr, size_t size)
{
	Base::operator delete(ptr, size);
}

// BW1W120 005f8870 BW1M119 0110bac0
void SpellSeedGraphic::operator delete(void* ptr, size_t size)
{
	::operator delete(ptr);
}
