// Native implementation of the town centre particle system that upstream has not decompiled yet.
#include <math.h>

#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/InfluenceCircle.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/Player.h>
#include <Black/GJAnimVolFX.h>
#include <Black/GJBaseUtils.h>
#include <Black/GJUtils.h>
#include <Black/GLightSheet.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysInterface.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>
#include <Black/PSysProcessInfo.h>
#include <Black/TownCentre.h>

#define TOWN_CENTRE_BEAM_SCALE 3.0f
#define TOWN_CENTRE_BEAM_ALPHA 0x14000000

// BW1W120 0069bc10 BW1M119 0142fd70
void TownCentre::CreatePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	psys = PSysInterface::Create(NULL, PARTICLE_TYPE_TOWN_BELIEF, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                             1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (psys != NULL)
	{
		psys->AddTarget(this);
	}
	ProcessPSys();
}

// BW1W120 0069bcc0 BW1M119 0102fe40
void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
}

// BW1W120 0069bd60 BW1M119 01068850
void TownCentre::DrawPSys()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && InfluenceCircle::g_b_valid[player->GetPlayerNumber()])
	{
		LHPoint  centre = Game3dObject->GetMesh()->BoundingBox.centre;
		LHPoint  pos = Game3dObject->matrix * centre;
		LHPoint  delta = LH3DTech::g_camera.pos - pos;
		float    angle = (float)atan2(delta.z, delta.x) + HALF_PI_F;
		LHMatrix matrix;
		matrix.SetRotationY(angle);
		matrix.PreScale(1.0f, TOWN_CENTRE_BEAM_SCALE, 1.0f);
		matrix.SetTranslateOnly(pos);
		GameObject->matrix = matrix;
		GameObject->scale = TOWN_CENTRE_BEAM_SCALE;
		GameObject->SetColorSpecular((player->GetPlayerColour() & 0xffffff) | TOWN_CENTRE_BEAM_ALPHA, 0);
		GameObject->SetDrawWithGlobalAlpha(true);
		GameObject->AddDrawing();
	}
	if (psys != NULL)
	{
		psys->Draw(true);
	}
}

// BW1W120 0069cda0 BW1M119 0142f170
UR_VolFXOnObject::UR_VolFXOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	UsePlayerColor = false;
	SetAlphaFromStrength = false;
	MatInd = 2;
	AnimSpeedU = 0.25f;
	AnimSpeedV = 0.16f;
	ZoomProportionMin = 0.1f;
	ZoomProportionMax = 1.0f;
	TextFracU = 0.18f;
	TextFracV = 0.16f;
	Alpha = 207;
}

// BW1W120 0069c8b0 BW1M119 0142f8a0
UR_LightSheetOnObject::UR_LightSheetOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	RadiusFP = NULL;
	DefaultRadius = 20.0f;
	NumAtoms = 1;
}

#define GJ_ANIM_VOL_FX_TIME_SCALE 0.001f
#define GJ_ANIM_VOL_FX_ALPHA      255

#define GJ_ANIM_VOL_FX_INTENSITY        0.8f
#define GJ_ANIM_VOL_FX_U_SPEED          0.3f
#define GJ_ANIM_VOL_FX_V_SPEED          0.31f
#define GJ_ANIM_VOL_FX_TEXTURE_FRAC_U   0.7f
#define GJ_ANIM_VOL_FX_TEXTURE_FRAC_V   0.2f
#define GJ_ANIM_VOL_FX_BRIGHTNESS_SCALE 255
#define GJ_ANIM_VOL_FX_BRIGHTNESS_SHIFT 8

// BW1W120 00d4ecd0
GJAnimVolFX* GJAnimVolFX::List = NULL;
// BW1W120 00d4ecd4
long GJAnimVolFX::ListCount = 0;
// BW1W120 00c0436c
long GJAnimVolFX::MaterialType = 2;
// BW1W120 00d4ed34
uint8_t GJAnimVolFX::Brightness = 0;

// BW1W120 00d4ece0
static GJDoubleLinkList<UR_VolFXOnObject::AtomData> VolFXOnObjectList;
// BW1W120 00d4ecf0
static GJDoubleLinkList<UR_LightSheetOnObject::AtomData> LightSheetOnObjectList;

// How many belief sprites can be waiting to be shown at once.
#define BELIEF_SPRITE_CAPACITY 400

// A sprite that shows the belief a town has gained, waiting for the particle system to pick it up.
struct BeliefSpriteEntry
{
	GameThingWithPos* Thing;
	LHPoint           Position;
	long              Value;
	unsigned long     Color;
};

// BW1W120 00c02a08
static bool32_t CreateBeliefSprites = true;

// BW1W120 00d4ed00
static GJVector<BeliefSpriteEntry> BeliefSprites;

static void SetupVolFX(LH3DGJAnimVolFX* vol_fx)
{
	vol_fx->USpeed = GJ_ANIM_VOL_FX_U_SPEED;
	vol_fx->VSpeed = GJ_ANIM_VOL_FX_V_SPEED;
	vol_fx->Intensity = GJ_ANIM_VOL_FX_INTENSITY;
	vol_fx->TextureFracU = GJ_ANIM_VOL_FX_TEXTURE_FRAC_U;
	vol_fx->TextureFracV = GJ_ANIM_VOL_FX_TEXTURE_FRAC_V;
}

// BW1W120 0069d220 BW1M119 inlined
GJAnimVolFX::GJAnimVolFX(GameThing* owner, LH3DObject* object)
{
	Next = NULL;
	Owner = owner;
	field_0x20 = 0;
	VolFX = NULL;
	if (object != NULL)
	{
		MaterialType = MaterialType % GlobalTextures::VOL_FX_MAT_TYPE_COUNT;
		VolFX = LH3DGJAnimVolFX::Create(
			object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)MaterialType));
		if (VolFX != NULL)
			SetupVolFX(VolFX);
	}
	Next = List;
	List = this;
	ListCount++;
}

// BW1W120 0069d2d0 BW1M119 inlined
GJAnimVolFX::~GJAnimVolFX()
{
	if (List == this)
	{
		List = Next;
		ListCount--;
		Next = NULL;
	}
	else
	{
		for (GJAnimVolFX* previous = List; previous != NULL; previous = previous->Next)
		{
			if (previous->Next == this)
			{
				previous->Next = Next;
				ListCount--;
				Next = NULL;
				break;
			}
		}
	}
}

// BW1W120 0069d3b0 BW1M119 inlined
void GJAnimVolFX::Process()
{
	if (Owner->IsAvailable() != 1)
		delete this;
}

// BW1W120 0069d3d0 BW1M119 inlined
void GJAnimVolFX::Draw()
{
	if (VolFX == NULL)
		return;
	VolFX->Material = GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)MaterialType);
	SetupVolFX(VolFX);
	uint32_t grey = ((Brightness * GJ_ANIM_VOL_FX_BRIGHTNESS_SCALE) >> GJ_ANIM_VOL_FX_BRIGHTNESS_SHIFT) & 0xff;
	VolFX->SetColorSpecular((GJ_ANIM_VOL_FX_ALPHA << 24) | 0xffffff, grey | (grey << 8) | (grey << 16));
	VolFX->Update(LH3DTech::g_game_time_inc * GJ_ANIM_VOL_FX_TIME_SCALE);
	VolFX->AddDrawing();
}

// BW1W120 0069d340 BW1M119 0108f050
void GJAnimVolFX::ProcessAll()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List; node != NULL; node = next)
	{
		next = node->Next;
		node->Process();
	}
}

// BW1W120 0069d360 BW1M119 01017cf0
void GJAnimVolFX::DrawAll()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List; node != NULL; node = next)
	{
		next = node->Next;
		node->Draw();
	}
}

// BW1W120 0069d380 BW1M119 0142e990
void GJAnimVolFX::Reset()
{
	GJAnimVolFX* next;
	for (GJAnimVolFX* node = List; node != NULL; node = next)
	{
		next = node->Next;
		delete node;
	}
}

// BW1W120 0069ce50 BW1M119 inlined
void UR_VolFXOnObject::AtomData::DrawAll()
{
	for (AtomData* data = VolFXOnObjectList.First; data != NULL; data = data->Next)
	{
		if (data->VolFX != NULL)
		{
			data->VolFX->Update(LH3DTech::g_game_time_inc * GJ_ANIM_VOL_FX_TIME_SCALE);
			data->VolFX->AddDrawing();
		}
	}
}

// BW1W120 0069c890 BW1M119 inlined
void UR_LightSheetOnObject::AtomData::DrawAll()
{
	for (AtomData* data = LightSheetOnObjectList.First; data != NULL; data = data->Next)
	{
		if (data->Sheet != NULL)
			data->Sheet->Draw();
	}
}

// BW1W120 0069b720 BW1M119 inlined
void PSysGlobal::ClearBeliefSprites()
{
	BeliefSprites.SetSize(0);
}

// BW1W120 0069b550 BW1M119 0142ff90
void PSysGlobal::CreateBeliefSprite(GameThingWithPos* thing, const LHPoint& point, long value, unsigned long color)
{
	if (CreateBeliefSprites == 1 && BeliefSprites.GetSize() < BELIEF_SPRITE_CAPACITY)
	{
		BeliefSpriteEntry entry;
		entry.Thing = thing;
		entry.Position = point;
		entry.Value = value;
		entry.Color = color;
		BeliefSprites.PushBack(entry);
	}
}
