// Native implementations of the particle creators that upstream has not decompiled yet.
#include <Black/ParticleCreator.h>

#define PARTICLE_SPRITE_DEFAULT_SPRITES_PER_ROW 8
#define PARTICLE_SPRITE_OPAQUE                  0xff

// BW1W120 006a9e30 BW1M119 01445830
ParticleSpriteCreator::ParticleSpriteCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	field_0x34 = 0;
	field_0x38 = 0;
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
