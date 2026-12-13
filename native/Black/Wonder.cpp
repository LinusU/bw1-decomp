// Native, non-matching implementations of the Wonder functions that upstream has not decompiled yet.
#include <Black/Wonder.h>

// BW1W120 00778e40 BW1M119 01169e60
void Wonder::ToBeDeleted(int delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}
