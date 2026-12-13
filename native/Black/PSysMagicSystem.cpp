// Native implementation of the town centre particle system that upstream has not decompiled yet.
#include <math.h>

#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/InfluenceCircle.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/Player.h>
#include <Black/GJAnimVolFX.h>
#include <Black/GJBaseUtils.h>
#include <Black/GJUtils.h>
#include <Black/GLightSheet.h>
#include <Black/PlayerSymbolSprite.h>
#include <Black/PSysGlobal.h>
#include <Black/SpriteBank.h>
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

#define PLAYER_SYMBOL_HALO_FRAME_SPEED   0.02f
#define PLAYER_SYMBOL_SYMBOL_FRAME_SPEED 0.023f
#define PLAYER_SYMBOL_HALO_TURN_SPEED    0.002f
#define PLAYER_SYMBOL_FRAME_COUNT        32.0f
#define PLAYER_SYMBOL_TWO_PI             6.2831855f
#define PLAYER_SYMBOL_HALO_SCALE         1.5f
#define PLAYER_SYMBOL_HALO_ALPHA_FACTOR  25
#define PLAYER_SYMBOL_HALO_ALPHA_SHIFT   18
#define PLAYER_SYMBOL_PLAYER_MASK        0x3f
#define PLAYER_SYMBOL_OPAQUE             0xff000000
#define PLAYER_SYMBOL_WHITE              0x00ffffff
#define PLAYER_SYMBOL_SYMBOL_FRAMES      4

// BW1W120 0069d5a0 BW1M119 inlined
PlayerSymbolSprite::PlayerSymbolSprite()
{
	HaloFrame = 0.0f;
	SymbolFrame = 0.0f;
	HaloAngle = 0.0f;
	Symbol = NULL;
	Halo = NULL;
	Colour = 0xffffffff;
	Halo = SpriteBank::CreateSprite(true);
	Halo->material = GlobalTextures::GetAdditiveSmokeMaterial();
	Symbol = SpriteBank::CreateSprite(true);
	Symbol->FramesPerRow = PLAYER_SYMBOL_SYMBOL_FRAMES;
	Symbol->material = GlobalTextures::GetAdditiveSmokeMaterial();
	SetAlphaColor(0xffffffff);
}

// BW1W120 0069d600 BW1M119 inlined
PlayerSymbolSprite::~PlayerSymbolSprite()
{
	if (Halo != NULL)
	{
		SpriteBank::ReleaseSprite(Halo);
		Halo = NULL;
	}
	if (Symbol != NULL)
	{
		SpriteBank::ReleaseSprite(Symbol);
		Symbol = NULL;
	}
}

// BW1W120 0069d630 BW1M119 inlined
void PlayerSymbolSprite::SetPlayer(uint8_t player_number)
{
	Colour = GPlayer::PlayerColours[GetRemapedPlayer(player_number)] | PLAYER_SYMBOL_OPAQUE;
	Symbol->Flags ^= (Symbol->Flags ^ player_number) & PLAYER_SYMBOL_PLAYER_MASK;
	Symbol->material = GlobalTextures2::GetPlayerSymbolMaterial();
	SetAlphaColor(0xffffffff);
}

// BW1W120 0069d540 BW1M119 0142e770
PlayerSymbolSprite* PlayerSymbolSprite::Create(uint8_t player_number)
{
	PlayerSymbolSprite* sprite = NEW(0x3ef) PlayerSymbolSprite();
	sprite->SetPlayer(player_number);
	return sprite;
}

// BW1W120 0069d580 BW1M119 0142e6c0
void PlayerSymbolSprite::Release()
{
	if (this != NULL)
	{
		this->~PlayerSymbolSprite();
		operator delete(this);
	}
}

// Each channel of the player's colour is modulated by the given one; the halo is drawn much fainter than the symbol.
// BW1W120 0069d690 BW1M119 01083370
void PlayerSymbolSprite::SetAlphaColor(uint32_t color)
{
	uint32_t modulated = 0;
	for (int shift = 0; shift < 32; shift += 8)
	{
		uint32_t channel = (((Colour >> shift) & 0xff) * ((color >> shift) & 0xff)) >> 8;
		modulated |= channel << shift;
	}
	Symbol->colour = LH3DColor((unsigned long)modulated);

	uint32_t halo_alpha = ((modulated >> 24) * PLAYER_SYMBOL_HALO_ALPHA_FACTOR) << PLAYER_SYMBOL_HALO_ALPHA_SHIFT;
	Halo->colour = LH3DColor((unsigned long)((modulated & PLAYER_SYMBOL_WHITE) | (halo_alpha & PLAYER_SYMBOL_OPAQUE)));
}

// BW1W120 0069d730 BW1M119 01083310
void PlayerSymbolSprite::SetScale(float scale)
{
	Halo->Size = scale * PLAYER_SYMBOL_HALO_SCALE;
	Symbol->Size = scale;
}

// BW1W120 0069d750 BW1M119 01083430
void PlayerSymbolSprite::SetPos(const LHPoint& pos)
{
	Symbol->pos = pos;
	Halo->pos = Symbol->pos;
}

// BW1W120 0069d790 BW1M119 01022560
void PlayerSymbolSprite::AddDrawing()
{
	float dx = Symbol->pos.x - LH3DTech::g_camera.pos.x;
	float dy = Symbol->pos.y - LH3DTech::g_camera.pos.y;
	float dz = Symbol->pos.z - LH3DTech::g_camera.pos.z;
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&PlayerSymbolSprite::Draw,
	                                  dx * dx + dy * dy + dz * dz, 0);
}

// The halo spins and cycles through its frames while the symbol cycles through its own.
// BW1W120 0069d7e0 BW1M119 0102df00
void PlayerSymbolSprite::Draw()
{
	HaloFrame -= LH3DTech::g_game_time_inc * PLAYER_SYMBOL_HALO_FRAME_SPEED;
	while (HaloFrame < 0.0f)
	{
		HaloFrame += PLAYER_SYMBOL_FRAME_COUNT;
	}
	SymbolFrame -= LH3DTech::g_game_time_inc * PLAYER_SYMBOL_SYMBOL_FRAME_SPEED;
	while (SymbolFrame < 0.0f)
	{
		SymbolFrame += PLAYER_SYMBOL_FRAME_COUNT;
	}
	HaloAngle += LH3DTech::g_game_time_inc * PLAYER_SYMBOL_HALO_TURN_SPEED;
	while (HaloAngle > PLAYER_SYMBOL_TWO_PI)
	{
		HaloAngle -= PLAYER_SYMBOL_TWO_PI;
	}

	Halo->angle = 0.0f;
	Halo->SetFrame((int)HaloFrame & PLAYER_SYMBOL_PLAYER_MASK);
	Halo->Draw();

	LH3DColor halo_colour = Halo->colour;
	Halo->colour = LH3DColor((unsigned long)(halo_colour.GetColor() | PLAYER_SYMBOL_WHITE));
	Halo->angle = HaloAngle;
	Halo->SetFrame((int)SymbolFrame & PLAYER_SYMBOL_PLAYER_MASK);
	Halo->Draw();
	Halo->colour = halo_colour;

	Symbol->Draw();
}
