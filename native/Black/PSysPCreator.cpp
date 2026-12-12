// Native implementations of the particle creators that upstream has not decompiled yet.
#include <Black/ParticleCreator.h>

#include <Black/GJUtils.h>
#include <Black/Particle3DSprite.h>
#include <Black/ParticleLightMap.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysManager.h>
#include <Black/Player.h>
#include <Black/SpriteBank.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>

#define PARTICLE_SPRITE_DEFAULT_SPRITES_PER_ROW 8
#define PARTICLE_SPRITE_OPAQUE                  0xff
#define PARTICLE_COLOUR_MASK                    0xff
#define PARTICLE_COLOUR_SHIFT                   8
#define PARTICLE_COLOUR_ALPHA_MASK              0xff000000
#define PARTICLE_COLOUR_RED_MASK                0x00ff0000
#define PARTICLE_COLOUR_GREEN_MASK              0x0000ff00
#define PARTICLE_COLOUR_BLEND_UNIT              255.0f
#define PARTICLE_SPRITE_RANDOM_SCALE_RANGE      0.7f
#define PARTICLE_SPRITE_RANDOM_SCALE_MIN        0.3f
#define PARTICLE_SPRITE_RANDOM_DIRECTION_RANGE  0x100
#define PARTICLE_SPRITE_RANDOM_DIRECTION_SPLIT  0x80

// BW1W120 006a9e30 BW1M119 01445830
ParticleSpriteCreator::ParticleSpriteCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Texture = NULL;
	Material = NULL;
	NumFrames = 1;
	UseAdditiveAlpha = true;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x53 = 1;
	field_0x54 = 1;
	FrameRate = 1.0f;
	StretchVertically = 1.0f;
	SpriteOriginX = 0.0f;
	SpriteOriginY = 0.0f;
	NumSpritesPerRow = PARTICLE_SPRITE_DEFAULT_SPRITES_PER_ROW;
	ScaleAlpha = PARTICLE_SPRITE_OPAQUE;
	InitFrame = 0;
	FileOffset = 0;
	PlayAnim = false;
	UseLandscapeColor = false;
	RandomiseScale = false;
	RandomiseInitFrame = false;
	SetHorozontal = false;
	SetVertical = false;
	CentreAtBase = false;
	RandomiseFrameDirection = false;
	field_0x80 = 0;
	IgnoreRotation = false;
}

// BW1W120 006a85e0 BW1M119 inlined
void ParticleCreator::InitAtomColour(AtomCore* core)
{
	if (core == NULL)
	{
		return;
	}

	uint32_t colour = ((uint32_t)ColorA << 24) | ((uint32_t)ColorR << 16) | ((uint32_t)ColorG << 8) | (uint32_t)ColorB;
	*(uint32_t*)&core->Colour = colour;

	if (UsePlayerColor)
	{
		GPlayer* player = core->Collection->Manager->GetPlayer();
		if (player != NULL)
		{
			uint32_t player_colour = player->GetPlayerColour() | PARTICLE_COLOUR_ALPHA_MASK;
			if (player_colour == PARTICLE_COLOUR_ALPHA_MASK)
			{
				player_colour = 0xffffffff;
			}
			if (UsePlayerColorBlend != 1.0f)
			{
				uint32_t amount =
					(uint32_t)(long)(UsePlayerColorBlend * PARTICLE_COLOUR_BLEND_UNIT) & PARTICLE_COLOUR_MASK;
				uint32_t blue = ((((player_colour & PARTICLE_COLOUR_MASK) - PARTICLE_COLOUR_MASK) * amount) >>
				                 PARTICLE_COLOUR_SHIFT) -
				                1;
				uint32_t red = ((((player_colour & PARTICLE_COLOUR_RED_MASK) - PARTICLE_COLOUR_RED_MASK) * amount) >>
				                PARTICLE_COLOUR_SHIFT) -
				               0x10000;
				uint32_t green =
					((((player_colour & PARTICLE_COLOUR_GREEN_MASK) - PARTICLE_COLOUR_GREEN_MASK) * amount) >>
					 PARTICLE_COLOUR_SHIFT) -
					0x100;
				player_colour = (player_colour & PARTICLE_COLOUR_ALPHA_MASK) | (blue & PARTICLE_COLOUR_MASK) |
				                (red & PARTICLE_COLOUR_RED_MASK) | (green & PARTICLE_COLOUR_GREEN_MASK);
			}

			uint32_t alpha = ((colour >> 24) * (player_colour >> 24)) >> PARTICLE_COLOUR_SHIFT;
			uint32_t red = (((colour >> 16) & PARTICLE_COLOUR_MASK) * ((player_colour >> 16) & PARTICLE_COLOUR_MASK)) >>
			               PARTICLE_COLOUR_SHIFT;
			uint32_t green = (((colour >> 8) & PARTICLE_COLOUR_MASK) * ((player_colour >> 8) & PARTICLE_COLOUR_MASK)) >>
			                 PARTICLE_COLOUR_SHIFT;
			uint32_t blue =
				((colour & PARTICLE_COLOUR_MASK) * (player_colour & PARTICLE_COLOUR_MASK)) >> PARTICLE_COLOUR_SHIFT;
			*(uint32_t*)&core->Colour = (alpha << 24) | (red << 16) | (green << 8) | blue;
		}
	}

	core->Specular = ((uint32_t)SpecColorR << 16) | ((uint32_t)SpecColorG << 8) | (uint32_t)SpecColorB;
	core->BaseScale = InitialScale;
}

// BW1W120 006aa020 BW1M119 01445690
void ParticleSpriteCreator::PreLoadData()
{
	if (Texture == NULL)
	{
		Texture = GJUtils::CreateSharedTexture(TextureFileName.c_str());
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, Texture);
		GJUtils::SetMaterialProperties(Material, *(const MaterialProperties*)&UseAdditiveAlpha);
	}
}

// BW1W120 006aa070 BW1M119 0101d0b0
LH3DSprite* ParticleSpriteCreator::CreateSprite()
{
	LH3DSprite* sprite = SpriteBank::CreateSprite(true);
	sprite->material = Material;
	sprite->FramesPerRow = (uint8_t)NumSpritesPerRow;
	if (SetHorozontal)
	{
		sprite->Horizontal = true;
	}
	else if (SetVertical)
	{
		sprite->Horizontal = false;
	}
	sprite->OffsetX = SpriteOriginX * sprite->Size;
	sprite->OffsetY = sprite->Aspect * sprite->Size * SpriteOriginY;
	return sprite;
}

// BW1W120 006aa0d0 BW1M119 0101e9f0
Particle3DSprite* ParticleSpriteCreator::CreateParticle3DSprite(AtomCore* core)
{
	InitAtomColour(core);

	Particle3DSprite* particle = NEW(816) Particle3DSprite();

	PreLoadData();
	core->Specular = ((uint32_t)SpecColorR << 16) | ((uint32_t)SpecColorG << 8) | (uint32_t)SpecColorB;
	particle->Sprite = CreateSprite();
	particle->Creator = this;
	if (StretchVertically != 1.0f)
	{
		core->StretchHeight = StretchVertically;
		particle->StretchVertically = 1;
	}
	particle->Alpha = (uint8_t)ScaleAlpha;
	particle->FrameOffset = (uint8_t)FileOffset;
	particle->CentreAtBase = CentreAtBase ? 1 : 0;
	particle->IgnoreRotation = IgnoreRotation ? 1 : 0;
	particle->UseLandscapeColor = UseLandscapeColor ? 1 : 0;

	if (core != NULL)
	{
		if (RandomiseScale)
		{
			core->BaseScale =
				(PSysManager::PSysFloatRand(PARTICLE_SPRITE_RANDOM_SCALE_RANGE) + PARTICLE_SPRITE_RANDOM_SCALE_MIN) *
				InitialScale;
		}
		else
		{
			core->BaseScale = InitialScale;
		}

		if (RandomiseInitFrame)
		{
			core->SetFrame(PSysManager::PSysRand(NumFrames));
		}
		else
		{
			core->SetFrame(InitFrame);
		}

		if (field_0x80)
		{
			core->SetAngleY(PSysManager::PSysFloatRand(TWO_PI));
		}

		float frame_rate = FrameRate;
		if (RandomiseFrameDirection &&
		    PSysManager::PSysRand(PARTICLE_SPRITE_RANDOM_DIRECTION_RANGE) > PARTICLE_SPRITE_RANDOM_DIRECTION_SPLIT)
		{
			frame_rate = -frame_rate;
		}
		core->AnimInfo.FrameRate = frame_rate;
		core->AnimInfo.FrameCount = (uint16_t)NumFrames;
		core->AnimInfo.Loop = PlayAnim;
		core->AnimInfo.LoopAnim = LoopAnim;
	}
	return particle;
}

#define PARTICLE_LIGHT_MAP_DEFAULT_PITCH 12

// BW1W120 006a9b60 BW1M119 01445e70
ParticleLightMapCreator::ParticleLightMapCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Pitch = PARTICLE_LIGHT_MAP_DEFAULT_PITCH;
	NumFramesInFile = 1;
	NumFramesInUse = 1;
	RandJitter = 0.0f;
	UseRandJitter = true;
	FrameRate = 1.0f;
	PlayAnim = false;
	ShiftX = 0.0f;
	ShiftZ = 0.0f;
}

// BW1W120 006a9d40 BW1M119 01445c90
GJBitmap* ParticleLightMapCreator::GetBitmap()
{
	if (Bitmap.Data == NULL)
	{
		Bitmap.LoadBitmapFromFile((char*)TextureFileName.c_str(), Pitch, GJ_BITMAP_RGB_DEPTH, NumFramesInFile,
		                          NumFramesInUse);
		if (Bitmap.Data == NULL)
		{
			return NULL;
		}
	}
	return &Bitmap;
}

// BW1W120 006a9d80 BW1M119 014459d0
ParticleLightMap* ParticleLightMapCreator::CreateParticleLightMap(AtomCore* core)
{
	InitAtomColour(core);

	ParticleLightMap* particle = NEW(698) ParticleLightMap();
	particle->Creator = this;
	if (particle->LightMap.Bitmap == NULL)
	{
		particle->LightMap.Bitmap = GetBitmap();
	}
	particle->RandJitter = RandJitter;
	particle->UseRandJitter = UseRandJitter;
	particle->ShiftX = ShiftX;
	particle->ShiftZ = ShiftZ;

	if (core != NULL)
	{
		core->AnimInfo.FrameRate = FrameRate;
		core->AnimInfo.FrameCount = NumFramesInUse;
		core->AnimInfo.Loop = PlayAnim;
		core->AnimInfo.LoopAnim = LoopAnim;
	}
	return particle;
}
