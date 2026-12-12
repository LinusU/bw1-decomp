// Native, non-matching implementations of the hand effects that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LHLib/ver5.0/LHWin.h>               /* For NEW */

#include <Black/GJUtils.h>
#include <Black/PSysHandFX.h>

// BW1W120 0068cb10 BW1M119 01417680
PHandFX::PHandFX()
{
	BandMesh = NULL;
	field_0x8 = 0;
	field_0xc = 10.0f;
	field_0x10 = 100.0f;
	field_0x14 = 12.0f;
	field_0x18 = 10.0f;
	field_0x1c = 40.0f;
	field_0x20 = 15;
	field_0x21 = 3;
	field_0x22 = 50;
	field_0x23 = 5;
	field_0x24 = 3.5f;
	field_0x28 = 1.0f;
	field_0x2c = 6.0f;
	field_0x30 = 0.3f;
	field_0x34 = 120;
	field_0x35 = 20;
	field_0x36 = 130;
	field_0x37 = 20;
	field_0x38 = 0.85f;
	field_0x3c = 4.0f;
	field_0x40 = 0.5f;
	field_0x44 = 0;
	PowerUpLevel = 0;
	field_0x4c = 0;
	field_0x50 = 0;
	field_0x54 = 0;
	field_0x58 = 0;
	field_0x5c = -20.0f;
	field_0x60 = 0x20;
	field_0x64 = 0;
	field_0x68 = 0;
	field_0x6c = 0;
	field_0x70 = 0;
	field_0x71 = 0;
}

// BW1W120 0068c9d0 BW1M119 01417a90
HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* fx = NEW(147) PHandFX();
	if (fx->BandMesh == NULL)
	{
		MaterialProperties props = {true, false, true, true, true};
		fx->BandMesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
	}
	return (HandFX*)fx;
}
