// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <stdlib.h>

#include <Lionhead/LH3DLib/development/Blob.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>

#include <Black/LiquidParticle.h>

#define LIQUID_PARTICLE_TEXTURE_PATH     "data\\blobs.raw"
#define LIQUID_PARTICLE_TEXTURE_FLAGS    0x41
#define LIQUID_PARTICLE_ALPHA_REFERENCE  0xc8
#define LIQUID_PARTICLE_VARIANT_COUNT    16
#define LIQUID_PARTICLE_GROUP_CAPACITY   0x400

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
		LH3DTexture* texture = LH3DTexture::Create((void*)LIQUID_PARTICLE_TEXTURE_PATH, LIQUID_PARTICLE_TEXTURE_FLAGS, -1, NULL);
		AMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, texture);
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

// BW1W120 00846010
bool32_t LiquidParticle::Update(float time)
{
	BW1_UNIMPLEMENTED("LiquidParticle::Update");
	return true;
}

// BW1W120 00846280
void LiquidParticle::Draw()
{
	BW1_UNIMPLEMENTED("LiquidParticle::Draw");
}
