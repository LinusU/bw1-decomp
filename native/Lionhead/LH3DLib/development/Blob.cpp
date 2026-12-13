// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <math.h>
#include <stdlib.h>

#include <Lionhead/LH3DLib/development/Blob.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoordsInline.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>

#include <Black/LiquidParticle.h>

#define LIQUID_PARTICLE_TEXTURE_PATH    "data\\blobs.raw"
#define LIQUID_PARTICLE_TEXTURE_FLAGS   0x41
#define LIQUID_PARTICLE_ALPHA_REFERENCE 0xc8
#define LIQUID_PARTICLE_VARIANT_COUNT   16
#define LIQUID_PARTICLE_GROUP_CAPACITY  0x400

// BW1W120 00ef752c BW1M119 011ff138 (LHCombined Release)
unsigned long caca_color_hair = 0xffffffff;
// BW1W120 00ef7528 BW1M119 011ff134 (LHCombined Release)
unsigned long caca_specular_hair = 0xff000000;

// BW1W120 00ef7534
LH3DSprite* LSprite;
// BW1W120 00ef7524
LH3DMaterial* AMat;
// BW1W120 00ef7520
LH3DMaterial* CMat;
// BW1W120 00ef751c
LH3DMaterial* EMat;
// BW1W120 00ef7538
LiquidParticleGroup* LiquidParticleGroup::first;
// BW1W120 00ef753c
LiquidParticleGroup* LiquidParticleGroup::system;

// BW1W120 00845c00
void InitialiseLiquidParticles()
{
	LiquidParticleGroup::InitialiseLiquidParticles();
}

// BW1W120 00845c10
void UninitialiseLiquidParticles()
{
	LiquidParticleGroup::UninitialiseLiquidParticles();
}

// BW1W120 00845c20 BW1M119 01043c90 (LHCombined Release)
void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type)
{
	LiquidParticleGroup::system->AddLiquidParticle(pos, velocity, colour, size, type);
}

// BW1W120 00845c50
void DrawLiquidParticles()
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->next)
	{
		if (LH3DRender::g_started_frame)
		{
			LH3DRender::g_zsorter->NewZObject(group, (LH3DZSorter::DrawCallback)&LiquidParticleGroup::Draw,
			                                  LH3DTech::GetValueForZSorter(group->point), 0);
		}
	}
}

// BW1W120 00845d00
void UpdateLiquidParticles(float time)
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->next)
	{
		group->UpdateLiquidParticles_(time);
	}
}

// BW1W120 00845cd0
void LiquidParticleGroup::Draw()
{
	DrawLiquidParticles_();
	if (ParticleCount != 0 && sparkle_func != NULL)
	{
		sparkle_func(this, iface);
	}
}

// BW1W120 00845d30 BW1M119 01043690 (LHCombined Release)
void LiquidParticleGroup::AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size,
                                            long type)
{
	if (LH3DLevelOfDetail::g_b_use_liquid_particle && ParticleCount < LIQUID_PARTICLE_GROUP_CAPACITY)
	{
		ParticleBuffer[ParticleCount].Initialise(pos, velocity, colour, size, type);
		ParticleCount++;
	}
}

// BW1W120 00845d80
void LiquidParticleGroup::UninitialiseLiquidParticles()
{
	if (LSprite != NULL)
	{
		LSprite->Release();
	}
	LSprite = NULL;
	while (first != NULL)
	{
		LiquidParticleGroup* group = first;
		first = group->next;
		delete group;
	}
}

// BW1W120 00845df0
void LiquidParticleGroup::InitialiseLiquidParticles()
{
	if (LSprite == NULL)
	{
		LH3DTexture* texture =
			LH3DTexture::Create((void*)LIQUID_PARTICLE_TEXTURE_PATH, LIQUID_PARTICLE_TEXTURE_FLAGS, -1, NULL);
		AMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                                  texture);
		AMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		CMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, texture);
		CMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		EMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, texture);
		EMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		LSprite = LH3DSprite::Create(1, false);
	}
	LiquidParticleGroup* group = new LiquidParticleGroup;
	if (group != NULL)
	{
		group->sparkle_func = NULL;
		group->iface = NULL;
		group->next = first;
		first = group;
		group->point = LHPoint(0.0f, 0.0f, 0.0f);
		group->ParticleCount = 0;
	}
	system = group;
}

// BW1W120 00845ee0
void LiquidParticleGroup::DrawLiquidParticles_()
{
	if (LH3DLevelOfDetail::g_b_use_liquid_particle)
	{
		for (int i = 0; i < ParticleCount; i++)
		{
			ParticleBuffer[i].Draw();
		}
	}
}

// BW1W120 00845f20
void LiquidParticleGroup::UpdateLiquidParticles_(float time)
{
	for (int i = 0; i < ParticleCount; i++)
	{
		if (ParticleBuffer[i].Update(time))
		{
			ParticleCount--;
			if (i < ParticleCount)
			{
				ParticleBuffer[i] = ParticleBuffer[ParticleCount];
				i--;
			}
		}
	}
}

// BW1W120 00845fa0
void LiquidParticle::Initialise(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type)
{
	Position = pos;
	Velocity = velocity;
	Type = type;
	if (type == 0)
	{
		Variant = 0;
	}
	else
	{
		Variant = rand() % LIQUID_PARTICLE_VARIANT_COUNT;
	}
	Colour = colour;
	Age = 0.0f;
	Size = size;
}

// The kinds of liquid particle, which decide how long one lives and how it is drawn and moved.
#define LIQUID_PARTICLE_TYPE_SPLATTER 0
#define LIQUID_PARTICLE_TYPE_SMOKE    1
#define LIQUID_PARTICLE_TYPE_PUFF     3
#define LIQUID_PARTICLE_TYPE_SPLASH   4

// A splatter that has landed spreads over the ground.
#define LIQUID_PARTICLE_VARIANT_AIRBORNE 0
#define LIQUID_PARTICLE_VARIANT_LANDED   1

// How many seconds each kind of particle lives for.
#define LIQUID_PARTICLE_SPLATTER_LIFETIME 3.0f
#define LIQUID_PARTICLE_SPLASH_LIFETIME   1.0f
#define LIQUID_PARTICLE_DEFAULT_LIFETIME  2.0f

#define LIQUID_PARTICLE_GRAVITY 9.81f
// How much of its speed a landed splatter keeps after each second.
#define LIQUID_PARTICLE_LANDED_SPEED_KEPT 0.25
// The map units in one world unit, as the fraction of a cell that the particle is across it.
#define LIQUID_PARTICLE_MAP_UNITS_PER_METRE   65536.0f
#define LIQUID_PARTICLE_METRES_PER_CELL_SCALE 0.1f
// A splatter that lands sprays out sideways, scaled by its size.
#define LIQUID_PARTICLE_LANDING_SPREAD_SCALE  0.6f
#define LIQUID_PARTICLE_LANDING_SPREAD_OFFSET 30.0f
#define LIQUID_PARTICLE_LANDING_RANDOM_RANGE  100

// Where the particle is over the map, found as the ground does.
static float LiquidParticleGroundAltitude(const LHPoint& position)
{
	LH3DMapCoords coords;
	coords.SetWholeX((long)(position.x * LIQUID_PARTICLE_MAP_UNITS_PER_METRE * LIQUID_PARTICLE_METRES_PER_CELL_SCALE));
	coords.SetWholeZ((long)(position.z * LIQUID_PARTICLE_MAP_UNITS_PER_METRE * LIQUID_PARTICLE_METRES_PER_CELL_SCALE));
	coords.SetAltitude(0.0f);
	return LH3DIsland::GetAltitude(coords);
}

// BW1W120 00846010
bool32_t LiquidParticle::Update(float time)
{
	Age += time;
	float lifetime = LIQUID_PARTICLE_DEFAULT_LIFETIME;
	if (Type == LIQUID_PARTICLE_TYPE_SPLATTER)
	{
		lifetime = LIQUID_PARTICLE_SPLATTER_LIFETIME;
	}
	else if (Type == LIQUID_PARTICLE_TYPE_SPLASH)
	{
		lifetime = LIQUID_PARTICLE_SPLASH_LIFETIME;
	}
	if (Age > lifetime)
	{
		return true;
	}
	if (Type != LIQUID_PARTICLE_TYPE_SPLATTER)
	{
		Position.x += time * Velocity.x;
		Position.y += time * Velocity.y;
		Position.z += time * Velocity.z;
		return false;
	}
	if (Variant == LIQUID_PARTICLE_VARIANT_AIRBORNE)
	{
		Velocity.y -= time * LIQUID_PARTICLE_GRAVITY;
		Position.x += time * Velocity.x;
		Position.y += time * Velocity.y;
		Position.z += time * Velocity.z;
		float ground = LiquidParticleGroundAltitude(Position);
		if (Position.y > ground)
		{
			return false;
		}
		float spread = Size * LIQUID_PARTICLE_LANDING_SPREAD_SCALE;
		float offset = Size * LIQUID_PARTICLE_LANDING_SPREAD_OFFSET;
		Velocity.x = (float)(rand() % LIQUID_PARTICLE_LANDING_RANDOM_RANGE) * spread - offset;
		Velocity.y = 0.0f;
		Age = 0.0f;
		Variant = LIQUID_PARTICLE_VARIANT_LANDED;
		Position.y = ground;
		Velocity.z = (float)(rand() % LIQUID_PARTICLE_LANDING_RANDOM_RANGE) * spread - offset;
		return false;
	}
	if (Variant == LIQUID_PARTICLE_VARIANT_LANDED)
	{
		float kept = (float)pow(LIQUID_PARTICLE_LANDED_SPEED_KEPT, time);
		Velocity.x *= kept;
		Velocity.y *= kept;
		Velocity.z *= kept;
		Position.x += time * Velocity.x;
		Position.y += time * Velocity.y;
		Position.z += time * Velocity.z;
		Position.y = LiquidParticleGroundAltitude(Position);
	}
	return false;
}

// The first frame of the sprite sheet that the splash and puff particles animate through, and how many follow.
#define LIQUID_PARTICLE_FRAME_COUNT          16
#define LIQUID_PARTICLE_PUFF_FIRST_FRAME     16
#define LIQUID_PARTICLE_SPLATTER_FRAMES      8
#define LIQUID_PARTICLE_SPLATTER_FIRST_FRAME 32
// How fast the frames of each kind of particle play, in frames a second.
#define LIQUID_PARTICLE_SMOKE_FRAME_RATE  8.0f
#define LIQUID_PARTICLE_PUFF_FRAME_RATE   2.0f
#define LIQUID_PARTICLE_SPLASH_FRAME_RATE 2.0f
// The fraction of the lifetime that a puff or splash takes to fade in.
#define LIQUID_PARTICLE_FADE_IN_FRACTION 0.125f
// The seconds that smoke takes to fade in, how quickly it does so, and how much it swells and wobbles.
#define LIQUID_PARTICLE_SMOKE_FADE_IN_TIME    0.25f
#define LIQUID_PARTICLE_SMOKE_FADE_IN_RATE    6.0f
#define LIQUID_PARTICLE_SMOKE_WOBBLE_RATE     6.2831855f
#define LIQUID_PARTICLE_SMOKE_WOBBLE_BASE     2.0f
#define LIQUID_PARTICLE_SMOKE_WOBBLE_SCALE    0.33f
#define LIQUID_PARTICLE_SMOKE_HALF            0.5f
#define LIQUID_PARTICLE_SPRITE_FRAME_MASK     0x3f
#define LIQUID_PARTICLE_SPLATTER_FRAME_RANDOM 8

// Makes the material the one that the next sprites are drawn with.
static void LiquidParticleUseMaterial(LH3DMaterial* material)
{
	LH3DRender::SetMaterial(material, 0);
}

// BW1W120 00846280
void LiquidParticle::Draw()
{
	LSprite->colour = LH3DColor(Colour);
	LSprite->pos = Position;
	if (Type == LIQUID_PARTICLE_TYPE_SPLATTER)
	{
		LSprite->Frame = (rand() % LIQUID_PARTICLE_SPLATTER_FRAME_RANDOM + LIQUID_PARTICLE_SPLATTER_FIRST_FRAME) &
		                 LIQUID_PARTICLE_SPRITE_FRAME_MASK;
		LiquidParticleUseMaterial(CMat);
		LSprite->Size = Size;
	}
	else if (Type == LIQUID_PARTICLE_TYPE_PUFF || Type == LIQUID_PARTICLE_TYPE_SPLASH)
	{
		int frame = (Variant - (int)(Age * -LIQUID_PARTICLE_SPLASH_FRAME_RATE)) % LIQUID_PARTICLE_FRAME_COUNT;
		LSprite->Frame = (frame + LIQUID_PARTICLE_PUFF_FIRST_FRAME) & LIQUID_PARTICLE_SPRITE_FRAME_MASK;
		LiquidParticleUseMaterial(EMat);
		float lifetime =
			Type == LIQUID_PARTICLE_TYPE_SPLASH ? LIQUID_PARTICLE_SPLASH_LIFETIME : LIQUID_PARTICLE_DEFAULT_LIFETIME;
		float visible = (lifetime - Age) / lifetime;
		float fadeInTime = lifetime * LIQUID_PARTICLE_FADE_IN_FRACTION;
		if (fadeInTime > Age)
		{
			visible *= Age / fadeInTime;
		}
		LSprite->Size = visible * Size;
	}
	else
	{
		int frame = (Variant - (int)(Age * -LIQUID_PARTICLE_SMOKE_FRAME_RATE)) % LIQUID_PARTICLE_FRAME_COUNT;
		if (Type != LIQUID_PARTICLE_TYPE_SMOKE)
		{
			frame = LIQUID_PARTICLE_FRAME_COUNT - 1 - frame;
		}
		LSprite->Frame = frame & LIQUID_PARTICLE_SPRITE_FRAME_MASK;
		LiquidParticleUseMaterial(AMat);
		float visible = (LIQUID_PARTICLE_DEFAULT_LIFETIME - Age) * LIQUID_PARTICLE_SMOKE_HALF;
		if (Age < LIQUID_PARTICLE_SMOKE_FADE_IN_TIME)
		{
			visible *= Age * LIQUID_PARTICLE_SMOKE_FADE_IN_RATE;
		}
		float wobble = (float)sin(Age * LIQUID_PARTICLE_SMOKE_WOBBLE_RATE) + LIQUID_PARTICLE_SMOKE_WOBBLE_BASE;
		LSprite->Size = wobble * LIQUID_PARTICLE_SMOKE_WOBBLE_SCALE * Size * visible;
	}
	LSprite->Draw();
}
