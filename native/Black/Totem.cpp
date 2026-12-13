// Native, non-matching implementations of the Totem functions that upstream has not decompiled yet.
#include <Black/Totem.h>

// BW1W120 00737430 BW1M119 0154c400
void Totem::ToBeDeleted(int delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}
