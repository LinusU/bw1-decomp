#include "GameTimeConstants.h"
#include "PSysPCreator.h"

#include "ParticleCreator.h"
#include "ParticleLightMap.h"
#include "Particle3DSprite.h"
#include "Game.h"
#include "Chain.h"
#include "Particle3DAnimWithCamera.h"
#include "Particle3DObjAnimTextured.h"
#include "ParticlePlayerSymbol.h"
#include "Particle3DPnt.h"
#include "PSysLightMaps.h"
#include "ParticleChainJoint.h"
#include "Rand.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "SpriteBank.h"
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

RenderParticle* ParticleLightMapCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleLightMap(core);
}

RenderParticle* ParticleSpriteCreator::CreateParticle(AtomCore* core)
{
	return CreateParticle3DSprite(core);
}

RenderParticle* ParticleMistCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleMist(core);
}

RenderParticle* ParticleBaseChainCreator::CreateParticle(AtomCore* core)
{
	return NULL;
}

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

#define PARTICLE_LIGHT_MAP_DEFAULT_PITCH 12

#define PARTICLE_MESH_DEFAULT_TEXTURE_SIZE          64
#define PARTICLE_MESH_DEFAULT_FRAME_RATE_MAX        10.0f
#define PARTICLE_ANIM_DEFAULT_FRAME_TO_END_BLEND    1000.0f
#define PARTICLE_ANIM_CAMERA_DEFAULT_PAUSE          4.0f
#define PARTICLE_GOOD_EVIL_DEFAULT_ALIGNMENT_SWITCH -0.5f
#define PARTICLE_CHAIN_DEFAULT_FRAME_HEIGHT         64
#define PARTICLE_CHAIN_DEFAULT_FRAME_WIDTH          32
#define PARTICLE_MIST_RANDOM_RATIO_RANGE            2.5f
#define PARTICLE_MIST_RANDOM_RATIO_MIN              2.5f

#define PARTICLE_FRAME_RATE_SCALE        1000.0f
#define PARTICLE_ANIM_TEXTURED_MAX_FRAME 999.0f

#define SPRITE_BANK_MAX_POOLED 2000

static void LoadMeshes(ParticleAnimCreator* creator);
static void LoadAnim(ParticleAnimCreator* creator);
static void LoadCamera(ParticleAnimWithCameraCreator* creator);

// BW1W120 00d4ed60
static GJVector<LH3DSprite*> Pool;

// BW1W120 006a8460 BW1M119 01448e80
void SpriteBank::Reset()
{
	for (long i = 0; i < Pool.Size; i++)
	{
		if (Pool.Data[i] != NULL)
		{
			Pool.Data[i]->Release();
			Pool.Data[i] = NULL;
		}
	}
	Pool.SetSize(0);
}

// BW1W120 006a84c0 BW1M119 0101d230
LH3DSprite* SpriteBank::CreateSprite(bool32_t use_material)
{
	if (Pool.Size != 0)
	{
		LH3DSprite* sprite = Pool.Data[Pool.Size - 1];
		Pool.Size--;
		if (sprite != NULL)
		{
			sprite->SetToZero();
			if (use_material)
			{
				sprite->UseMaterial = true;
			}
		}
		return sprite;
	}
	return LH3DSprite::Create(1, use_material);
}

// BW1W120 006a8510 BW1M119 01093fc0
void SpriteBank::ReleaseSprite(LH3DSprite* sprite)
{
	if (Pool.Size >= SPRITE_BANK_MAX_POOLED)
	{
		sprite->Release();
		return;
	}
	Pool.PushBack(sprite);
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

// BW1W120 006a8770 BW1M119 0109cff0
RenderParticle* ParticlePointCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	return NEW(132) Particle3DPnt();
}

// BW1W120 006a87c0 BW1M119 inlined
ParticleBaseMeshCreator::ParticleBaseMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MeshEnum = MSH_INVALID;
	HeightStretch = 1.0f;
	FaceCameraSprite = false;
	FaceCamera = false;
	UseScriptHightlightPulse = false;
	field_0x4f = 0;
	Mesh = NULL;
}

// BW1W120 006a8900 BW1M119 014484c0
ParticleBaseMeshCreator::~ParticleBaseMeshCreator() {}

// BW1W120 006a8960 BW1M119 01448b50
ParticleMeshCreator::ParticleMeshCreator(PersistentOwner* owner) : ParticleBaseMeshCreator(owner)
{
	field_0x54 = 0;
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	MeshChangeMaterialProps = true;
	field_0x59 = 1;
	UseGlobalAlpha = false;
	NeverClip = false;
	UseDynamicLighting = false;
	CastHumanShadow = false;
	DrawWithLandscapeColor = false;
	DrawCutByPlane = false;
	field_0x60 = 0;
}

// BW1W120 006a8a40 BW1M119 014489a0
void ParticleMeshCreator::PreLoadData()
{
	if (MeshEnum != MSH_INVALID)
	{
		Mesh = LH3DMesh::GetPackedMesh(MeshEnum);
		if (MeshChangeMaterialProps)
		{
			GJUtils::SetMaterialProperties(Mesh, *(const MaterialProperties*)&UseAdditiveAlpha);
		}
	}
	else
	{
		Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), *(const MaterialProperties*)&UseAdditiveAlpha);
	}
}

// BW1W120 006a8aa0 BW1M119 01448890
LH3DObject* ParticleMeshCreator::CreateLH3DObject()
{
	LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetCastDynamicShadow(field_0x54);
	object->SetShadowOnTexture(field_0x54);
	object->SetDisappear(!NeverClip);
	return object;
}

// BW1W120 006a8b00 BW1M119 01448580
RenderParticle* ParticleMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	Particle3DObj* particle = NEW(215) Particle3DObj();
	if (Mesh == NULL)
	{
		PreLoadData();
	}
	if (Mesh != NULL)
	{
		particle->Object3D = CreateLH3DObject();
		particle->Creator = this;
		particle->Shadow = CastHumanShadow ? NEW(226) PSysShadow() : NULL;
		particle->DrawWithLandscapeColor = DrawWithLandscapeColor;
		particle->DrawCutByPlane = DrawCutByPlane;
	}
	return particle;
}

// BW1W120 006a8bb0 BW1M119 01448320
ParticleMeshCreatorAnimTextured::ParticleMeshCreatorAnimTextured(PersistentOwner* owner)
	: ParticleBaseMeshCreator(owner)
{
	field_0x54 = 0;
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	MeshChangeMaterialProps = true;
	field_0x59 = 1;
	UseGlobalAlpha = false;
	field_0x5b = 0;
	field_0x5c = 0;
	NeverClip = false;
	PlayAnim = false;
	UseDynamicLighting = false;
	FrameRate = 1.0f;
	NumFrames = 1;
	TextureHeight = PARTICLE_MESH_DEFAULT_TEXTURE_SIZE;
	TextureWidth = PARTICLE_MESH_DEFAULT_TEXTURE_SIZE;
	SlideU = false;
	SlideV = false;
	RandomiseInitFrame = false;
	RandomiseFrameRate = false;
	DrawMelted = false;
	FrameRateMax = PARTICLE_MESH_DEFAULT_FRAME_RATE_MAX;
	InitialOffsetFrac = 0.0f;
	StretchY = 1.0f;
	DrawWithLandscapeColor = false;
	field_0x85 = 0;
	field_0x86 = 0;
	field_0x87 = 0;
}

// BW1W120 006a8cb0 BW1M119 01448160
void ParticleMeshCreatorAnimTextured::PreLoadData()
{
	if (MeshEnum != MSH_INVALID)
	{
		Mesh = LH3DMesh::GetPackedMesh(MeshEnum);
		if (MeshChangeMaterialProps)
		{
			GJUtils::SetMaterialProperties(Mesh, *(const MaterialProperties*)&UseAdditiveAlpha);
		}
	}
	else
	{
		Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), *(const MaterialProperties*)&UseAdditiveAlpha);
	}
}

// BW1W120 006a8cc0 BW1M119 inlined
static void LoadMeshes(ParticleAnimCreator* creator)
{
	if (creator->MeshEnum != MSH_INVALID)
	{
		creator->Mesh = LH3DMesh::GetPackedMesh(creator->MeshEnum);
		if (creator->MeshChangeMaterialProps)
		{
			GJUtils::SetMaterialProperties(creator->Mesh, *(const MaterialProperties*)&creator->UseAdditiveAlpha);
		}
	}
	else if (!creator->MeshFileName.empty())
	{
		creator->Mesh = GJUtils::LoadMeshFile(creator->MeshFileName.c_str(),
		                                      *(const MaterialProperties*)&creator->UseAdditiveAlpha);
	}
	if (!creator->MeshFileName1.empty())
	{
		creator->Mesh1 = GJUtils::GetSharedMesh(creator->MeshFileName1.c_str(),
		                                        *(const MaterialProperties*)&creator->UseAdditiveAlpha);
	}
	if (!creator->MeshFileName2.empty())
	{
		creator->Mesh2 = GJUtils::GetSharedMesh(creator->MeshFileName2.c_str(),
		                                        *(const MaterialProperties*)&creator->UseAdditiveAlpha);
	}
}

// BW1W120 006a8d20 BW1M119 01448020
LH3DObject* ParticleMeshCreatorAnimTextured::CreateLH3DObject()
{
	LH3DObject* object = LH3DObject::Create(DrawMelted ? LH3DObject::MORPHABLE : LH3DObject::STATIC);
	object->SetNeedTilling(true);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetCastDynamicShadow(field_0x54);
	object->SetShadowOnTexture(field_0x54);
	object->SetDisappear(!NeverClip);
	return object;
}

// BW1W120 006a8da0 BW1M119 01447bd0
RenderParticle* ParticleMeshCreatorAnimTextured::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	if (core == NULL)
	{
		return NULL;
	}

	Particle3DObjAnimTextured* particle = NEW(316) Particle3DObjAnimTextured();
	PreLoadData();
	if (Mesh == NULL)
	{
		return particle;
	}

	particle->Object3D = CreateLH3DObject();
	particle->Creator = this;
	if (UseGlobalAlpha)
	{
		particle->UseGlobalAlpha = 1;
	}

	float frame_rate = FrameRate;
	if (RandomiseFrameRate && FrameRateMax != FrameRate)
	{
		frame_rate += PSysManager::PSysFloatRand(FrameRateMax - FrameRate);
	}

	long frame_count = NumFrames;
	if (SlideU || SlideV)
	{
		frame_rate *= PARTICLE_FRAME_RATE_SCALE;
		frame_count = PARTICLE_3D_ANIM_FRAMES_PER_CYCLE;
		if (InitialOffsetFrac > 0.0f)
		{
			float frame = boundf(0.0f, InitialOffsetFrac * PARTICLE_FRAME_RATE_SCALE, PARTICLE_ANIM_TEXTURED_MAX_FRAME);
			core->SetFrame((long)frame);
		}
	}
	particle->NumFrames = frame_count;

	if (RandomiseInitFrame)
	{
		core->SetFrame(PSysManager::PSysRand(frame_count));
	}
	particle->TextureHeight = TextureHeight;
	particle->TextureWidth = TextureWidth;
	particle->SlideU = SlideU;
	particle->SlideV = SlideV;
	particle->DrawWithLandscapeColor = DrawWithLandscapeColor;
	core->AnimInfo.FrameRate = frame_rate;
	core->AnimInfo.FrameCount = frame_count;
	core->AnimInfo.Loop = PlayAnim;
	core->AnimInfo.LoopAnim = LoopAnim;
	core->StretchHeight = StretchY;
	return particle;
}

// BW1W120 006a8f50 BW1M119 01447aa0
ParticleGJMeshCreator::ParticleGJMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Mesh = NULL;
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x4b = 1;
	field_0x4c = 1;
}

// BW1W120 006a9120 BW1M119 01447750
RenderParticle* ParticleGJMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	RenderParticleGJMesh* particle = NEW(410) RenderParticleGJMesh();
	if (Mesh == NULL)
	{
		Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), *(const MaterialProperties*)&UseAdditiveAlpha);
	}
	if (Mesh != NULL)
	{
		particle->Mesh.CopyFromLH3DMesh(Mesh, false, true);
	}
	return particle;
}

// BW1W120 006a9180 BW1M119 01447580
ParticleAnimCreator::ParticleAnimCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Mesh = NULL;
	Mesh1 = NULL;
	Mesh2 = NULL;
	Anim = NULL;
	SpeedUpFactor = 1.0f;
	MeshEnum = MSH_INVALID;
	AnimEnum = ANM_INVALID;
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	MeshChangeMaterialProps = true;
	field_0x94 = 1;
	FrameToStartBlend = 0.0f;
	FrameToEndBlend = PARTICLE_ANIM_DEFAULT_FRAME_TO_END_BLEND;
	UseSuperSortedPolys = false;
	PlayAnim = false;
	RandomiseInitFrame = false;
	NeverClip = false;
	UseDynamicLighting = true;
	UseGlobalAlpha = true;
	field_0xa6 = 0;
	field_0xa7 = 0;
}

// BW1W120 006a9550 BW1M119 01447240
void ParticleAnimCreator::PreLoadData()
{
	LoadAnim(this);
	LoadMeshes(this);
}

// BW1W120 006a9570 BW1M119 inlined
static void LoadAnim(ParticleAnimCreator* creator)
{
	if (creator->AnimEnum != ANM_INVALID)
	{
		creator->Anim = LH3DAnim::GetPackedAnim(creator->AnimEnum);
	}
	else
	{
		uint32_t length;
		if (LHFileLength(creator->AnimFileName.c_str(), &length) == LH_FILE_RESULT_OK)
		{
			creator->Anim = LH3DAnim::Load((char*)creator->AnimFileName.c_str());
		}
	}
}

// BW1W120 006a9760 BW1M119 01446f80
LH3DObject* ParticleAnimCreator::CreateLH3DObject()
{
	if (Mesh == NULL)
	{
		LoadMeshes(this);
	}
	if (Anim == NULL)
	{
		LoadAnim(this);
	}
	LH3DObject* object = LH3DObject::Create(LH3DObject::ANIMATED);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetCurrentAnim(Anim);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetDisappear(!NeverClip);
	object->SetSuperSortedPolys(UseSuperSortedPolys);
	return object;
}

// BW1W120 006a97f0 BW1M119 01446c70
void ParticleAnimCreator::InitAnimParticle(Particle3DAnim* particle, AtomCore* core)
{
	if (Mesh == NULL)
	{
		LoadMeshes(this);
	}
	if (Anim == NULL)
	{
		LoadAnim(this);
	}
	LH3DObject* object = CreateLH3DObject();
	particle->Object3D = object;
	particle->Creator = this;
	particle->FrameToStartBlend = FrameToStartBlend;
	particle->FrameToEndBlend = FrameToEndBlend;
	particle->UseGlobalAlpha = UseGlobalAlpha;
	if (core != NULL)
	{
		float frame_rate = PARTICLE_FRAME_RATE_SCALE / (float)object->GetCurrentAnim()->Duration * SpeedUpFactor *
		                   PARTICLE_FRAME_RATE_SCALE;
		core->AnimInfo.FrameRate = frame_rate;
		core->AnimInfo.FrameCount = PARTICLE_3D_ANIM_FRAMES_PER_CYCLE;
		core->AnimInfo.Loop = PlayAnim;
		core->AnimInfo.LoopAnim = LoopAnim;
		if (RandomiseInitFrame)
		{
			core->SetFrame(PSysManager::PSysRand(PARTICLE_3D_ANIM_FRAMES_PER_CYCLE));
		}
	}
}

// BW1W120 006a98c0 BW1M119 01446a20
RenderParticle* ParticleAnimCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	Particle3DAnim* particle = NEW(589) Particle3DAnim();
	InitAnimParticle(particle, core);
	return particle;
}

// BW1W120 006a9920 BW1M119 01446970
ParticleAnimWithCameraCreator::ParticleAnimWithCameraCreator(PersistentOwner* owner) : ParticleAnimCreator(owner)
{
	Camera = NULL;
	PauseBeforePlay = PARTICLE_ANIM_CAMERA_DEFAULT_PAUSE;
}

// BW1W120 006a9a00 BW1M119 014465f0
void ParticleAnimWithCameraCreator::PreLoadData()
{
	ParticleAnimCreator::PreLoadData();
	LoadCamera(this);
}

// BW1W120 006a9a20 BW1M119 inlined
static void LoadCamera(ParticleAnimWithCameraCreator* creator)
{
	if (creator->CameraFileName.empty())
	{
		return;
	}
	uint32_t length;
	LHFileLength(creator->CameraFileName.c_str(), &length);
	if (length != 0)
	{
		void* data = LH3DMem::Alloc(length);
		LHLoadData((char*)creator->CameraFileName.c_str(), data, length, NULL);
		creator->Camera = LH3DCamera::Create(data, false);
		LH3DMem::Free(data);
	}
}

// BW1W120 006a9ae0 BW1M119 01446270
LH3DObject* ParticleAnimWithCameraCreator::CreateLH3DObject()
{
	if (Camera == NULL)
	{
		LoadCamera(this);
	}
	return ParticleAnimCreator::CreateLH3DObject();
}

// BW1W120 006a9b00 BW1M119 01445ff0
RenderParticle* ParticleAnimWithCameraCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	Particle3DAnimWithCamera* particle = NEW(644) Particle3DAnimWithCamera();
	InitAnimParticle(particle, core);
	particle->CameraCreator = this;
	particle->PauseBeforePlay = PauseBeforePlay;
	return particle;
}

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
	RandomiseAngleY = false;
	IgnoreRotation = false;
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

		if (RandomiseAngleY)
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

// BW1W120 006aa280 BW1M119 01444e60
ParticleSymbolSpriteCreator::ParticleSymbolSpriteCreator(PersistentOwner* owner) : ParticleCreator(owner) {}

// BW1W120 006aa300 BW1M119 01444b00
RenderParticle* ParticleSymbolSpriteCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	GPlayer* player = NULL;
	if (core != NULL)
	{
		player = core->Collection->Manager->GetPlayer();
	}
	if (player == NULL)
	{
		player = GGame::g_game->MyPlayer();
	}
	return NEW(898) ParticlePlayerSymbol((uint8_t)player->GetPlayerNumber());
}

// BW1W120 006aa380 BW1M119 01444980
ParticleMistCreator::ParticleMistCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Pitch = PARTICLE_LIGHT_MAP_DEFAULT_PITCH;
	NumFramesInFile = 1;
	NumFramesInUse = 1;
	InitialScaleMin = 1.0f;
	Ratio = 0.0f;
	RandomiseScale = false;
	IsShadowMap = true;
	LoadLightMap = true;
	TakeRatioFromMatrix = false;
}

// BW1W120 006aa540 BW1M119 01444860
GJBitmap* ParticleMistCreator::GetBitmap()
{
	if (Bitmap.Data == NULL && LoadLightMap)
	{
		uint8_t depth = IsShadowMap ? GJ_BITMAP_GREY_DEPTH : GJ_BITMAP_RGB_DEPTH;
		Bitmap.LoadBitmapFromFile((char*)TextureFileName.c_str(), Pitch, depth, NumFramesInFile, NumFramesInUse);
	}
	return &Bitmap;
}

// BW1W120 006aa5a0 BW1M119 01444760
LH3DMist* ParticleMistCreator::CreateLH3DMist()
{
	LH3DMist* mist = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
	if (mist != NULL)
	{
		mist->SetColorSpecular(0xffffffff, 0);
		if (Ratio == 0.0f)
		{
			mist->Ratio = GRand::LocalFloatRand(PARTICLE_MIST_RANDOM_RATIO_RANGE) + PARTICLE_MIST_RANDOM_RATIO_MIN;
		}
		else
		{
			mist->Ratio = Ratio;
		}
		mist->Flags |= LH3D_MIST_FLAG_ANIMATED;
		mist->SetDynamicLighting(true);
	}
	return mist;
}

// BW1W120 006aa610 BW1M119 01444450
RenderParticleMist* ParticleMistCreator::CreateParticleMist(AtomCore* core)
{
	InitAtomColour(core);

	RenderParticleMist* particle = NEW(961) RenderParticleMist();
	particle->Mist = CreateLH3DMist();
	particle->Creator = this;
	particle->TakeRatioFromMatrix = TakeRatioFromMatrix;
	if (core != NULL)
	{
		float scale = InitialScale;
		if (RandomiseScale)
		{
			scale = PSysManager::PSysFloatRand(InitialScaleMin, InitialScale);
		}
		particle->Ratio = InitialScale;
		core->BaseScale = scale;
		core->AnimInfo.FrameRate = 1.0f;
		core->AnimInfo.FrameCount = 1;
		core->AnimInfo.Loop = false;
		core->AnimInfo.LoopAnim = LoopAnim;
	}
	return particle;
}

// BW1W120 006aa6c0 BW1M119 01444260
ParticleChainCreator::ParticleChainCreator(PersistentOwner* owner) : ParticleBaseChainCreator(owner)
{
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x4f = 1;
	field_0x50 = 1;
	UseDynamicLighting = false;
	field_0x52 = 0;
	field_0x53 = 0;
	FileOffset = 0;
	FrameOfHead = 0;
	FrameOfTail = 0;
	FrameHeight = PARTICLE_CHAIN_DEFAULT_FRAME_HEIGHT;
	FrameWidth = PARTICLE_CHAIN_DEFAULT_FRAME_WIDTH;
	NumTexturesForWholeChain = -1;
}

// BW1W120 006aa770 BW1M119 01448fa0
bool32_t ParticleBaseChainCreator::IsParticleBaseChainCreator()
{
	return true;
}

// BW1W120 006aa800 BW1M119 014440e0
void ParticleChainCreator::PreLoadData()
{
	if (Texture == NULL)
	{
		Texture = GJUtils::CreateSharedTexture(TextureFileName.c_str());
	}
	if (Material == NULL)
	{
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, Texture);
		GJUtils::SetMaterialProperties(Material, *(const MaterialProperties*)&UseAdditiveAlpha);
		Material->Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	}
}

// BW1W120 006aa860 BW1M119 01444010
LH3DMaterial* ParticleChainCreator::GetMaterial()
{
	if (Material == NULL)
	{
		PreLoadData();
	}
	return Material;
}

// BW1W120 006aa880 BW1M119 01443e90
Chain* ParticleChainCreator::CreateChain(long index)
{
	if (Material == NULL)
	{
		PreLoadData();
	}
	Chain* chain = NEW(1059) Chain(index);
	chain->UseDynamicLighting = UseDynamicLighting;
	chain->FrameOfHead = FrameOfHead;
	chain->FrameOfTail = FrameOfTail;
	chain->FileOffset = FileOffset;
	chain->FrameHeight = FrameHeight;
	chain->FrameWidth = FrameWidth;
	chain->NumTexturesForWholeChain = NumTexturesForWholeChain == -1 ? index - 1 : NumTexturesForWholeChain;
	chain->Creator = this;
	return chain;
}

// BW1W120 006aa900 BW1M119 01443c00
RenderParticle* ParticleChainCreator::CreateChainParticle(AtomCore* core, Chain* chain, long index)
{
	if (chain == NULL)
	{
		return NULL;
	}
	InitAtomColour(core);

	ParticleChainJoint* joint = NEW(1076) ParticleChainJoint();
	joint->ParentChain = chain;
	joint->JointIndex = index;
	return joint;
}

// BW1W120 006aa970 BW1M119 01443b20
ParticleGoodEvilCreator::ParticleGoodEvilCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	PCreatorEvil = NULL;
	PCreatorGood = NULL;
	AlignmentSwitch = PARTICLE_GOOD_EVIL_DEFAULT_ALIGNMENT_SWITCH;
}

// BW1W120 006aaa00 BW1M119 01443990
RenderParticle* ParticleGoodEvilCreator::CreateParticle(AtomCore* core)
{
	GPlayer* player = core->Collection->Manager->GetPlayer();
	if (player != NULL && player->GetAlignmentValue() < AlignmentSwitch && PCreatorEvil != NULL)
	{
		return PCreatorEvil->CreateParticle(core);
	}
	return PCreatorGood->CreateParticle(core);
}

// BW1W120 006aaa50 BW1M119 01443810
ParticleVolBlendMeshCreator::ParticleVolBlendMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	Mesh1 = NULL;
	Mesh2 = NULL;
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	MeshChangeMaterialProps = true;
	field_0x60 = 1;
	PlayAnim = false;
	FrameRate = 1.0f;
	NumFrames = 1;
}

// BW1W120 006aacb0 BW1M119 01443650
void ParticleVolBlendMeshCreator::ForceMeshLoad(std::string file_name, LH3DMesh** mesh)
{
	*mesh = GJUtils::GetSharedMesh(file_name.c_str(), *(const MaterialProperties*)&UseAdditiveAlpha);
}

// BW1W120 006aad00 BW1M119 014432c0
RenderParticle* ParticleVolBlendMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);

	RenderParticleVolBlendMesh* particle = NEW(1142) RenderParticleVolBlendMesh();
	if (Mesh1 == NULL)
	{
		ForceMeshLoad(MeshFileName1, &Mesh1);
	}
	if (Mesh2 == NULL)
	{
		ForceMeshLoad(MeshFileName2, &Mesh2);
	}
	if (Mesh1 != NULL && Mesh2 != NULL)
	{
		particle->Mesh1 = Mesh1;
		particle->Mesh2 = Mesh2;
		particle->BlendMesh = GJUtils::LoadMeshFile(MeshFileName1.c_str());
		GJUtils::SetMaterialProperties(particle->BlendMesh, *(const MaterialProperties*)&UseAdditiveAlpha);

		LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
		particle->Object3D = object;
		object->SetNeedTilling(true);
		object->SetAnimatedUV(0.0f, 0.0f);
		object->SetMesh(particle->BlendMesh, NULL, NULL);
		object->SetDynamicLighting(false);

		particle->NumFrames = NumFrames;
		core->AnimInfo.FrameRate = FrameRate;
		core->AnimInfo.FrameCount = NumFrames;
		core->AnimInfo.Loop = PlayAnim;
		core->AnimInfo.LoopAnim = LoopAnim;
	}
	return particle;
}
