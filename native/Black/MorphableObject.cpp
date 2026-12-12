// Native, non-matching implementations of Morphable functions that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For struct LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>    /* For struct LH3DObjectHair */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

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

// BW1W120 00617310 BW1M119 01112440
void Morphable::MorphInit(LHPoint& point, long param_3, void* param_4)
{
	DynamicShadow = (LH3DComplexObject*)LH3DObject::Create(LH3DObject::COMPLEX);
	DynamicShadow->SetDynamicLighting(true);
	field_0x4 = (uintptr_t)param_4;
	L3dHairGroup = NEW(110) LH3DObjectHair();
	L3dHairGroup->Init(0, NULL);
	DynamicShadow->hair = L3dHairGroup;
	NumBoneMatrices = 0;
	position = point;
	field_0x88 = param_3;
	Inactive = true;
	Heading = 0;
	field_0xa0 = 0;
	EvilGood = 0;
	field_0xa8 = 0;
	ThinFat = 0;
	field_0xb0 = 0;
	field_0xb1 = 0;
	field_0xb2 = 0;
	field_0xb3 = 0;
	WeakStrong = 0;
	MeshSize = 0;
	field_0x4824 = 1;
	HairGroupCount = 0;
	Size1 = 1.0f;
	CurrentMesh = -1;
	frame = NULL;
	InverseBaseMatrices = NULL;
	BaseMatrices = NULL;
	TransformedMatrices = NULL;
	for (int i = 0; i < 8; i++)
	{
		meshes[i] = NULL;
	}
	for (int i = 0; i < 4; i++)
	{
		CycleAnim[i] = NULL;
		CycleTime[i] = 0;
		CycleWeight[i] = 0;
	}
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		field_0x4314[i] = NULL;
	}
	NumSoundEffects = 0;
	field_0x4830 = 0;
	CycleWeight[0] = 1.0f;
}
