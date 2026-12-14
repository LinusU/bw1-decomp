// Native, non-matching implementations of the SpellWithObjects functions that upstream has not decompiled yet.
#include <Black/SpellWithObjects.h>

// The spell lets go of its objects, which are not deleted along with it.
// BW1W120 00720fd0 BW1M119 0151f520
void SpellWithObjects::ToBeDeleted(int delete_now)
{
	CloseDown();
	Objects.RemoveAll();
	Spell::ToBeDeleted(delete_now);
}
