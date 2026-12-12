// Native, non-matching implementations of Morphable functions that upstream has not decompiled yet.
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys */

#include <Black/Morphable.h>

// BW1W120 006177e0 BW1M119 01112010
void Morphable::SetActive()
{
	Inactive = false;
	if (field_0x88 == 1)
	{
		LHSys::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, false);
	}
}

// BW1W120 006170e0 BW1M119 01112980
LH3DAnimSet::LH3DAnimSet()
{
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		anims[i] = NULL;
		loaded[i] = LH3D_ANIM_LOAD_STATE_NONE;
		offset[i] = 0;
	}
}
