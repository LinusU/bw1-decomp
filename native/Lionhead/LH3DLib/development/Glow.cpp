// Native, non-matching implementations of the citadel glow code that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/Glow.h>

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DOrientSprite.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#define GLOW_SPRITE_FLAGS_CLEARED 0x29
#define GLOW_SPRITE_FLAGS_SET     0x16

// BW1W120 0083d750
GlowManager::GlowManager()
{
	Sprite = LH3DOrientSprite::Create(1, true);
	field_0x24 = 0;
	Sprite->specular = LH3DColor(0u);
	Sprite->material = LH3DAtmos::mat1;
	Sprite->Flags = (Sprite->Flags & ~GLOW_SPRITE_FLAGS_CLEARED) | GLOW_SPRITE_FLAGS_SET;
	Data = NULL;
	NumGlows = 0;
	Colours = LH3DAtmos::v_col;
	Points = LH3DAtmos::v_pnt;
	UVs = LH3DAtmos::v_uv;
	Indices = LH3DAtmos::v_idx;
}

// BW1W120 0083d7b0
GlowManager::~GlowManager()
{
	reinterpret_cast<LH3DSprite*>(Sprite)->Release();
	operator delete(Data);
}

// BW1W120 0083d7d0
void GlowManager::Load(char* file_name)
{
	uint32_t length;
	LHFileLength(file_name, &length);
	operator delete(Data);
	Data = static_cast<uint8_t*>(operator new(length));
	LHLoadData(file_name, Data, length, NULL);
	NumGlows = *reinterpret_cast<uint32_t*>(Data + length - sizeof(uint32_t));
}
