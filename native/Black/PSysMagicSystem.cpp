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
#include <Black/ParticleCreator.h>
#include <Black/Object.h>
#include <Black/SpellTargets.h>
#include <Black/Game3DObject.h>
#include <Black/Player.h>
#include <Black/GJAnimVolFX.h>
#include <Black/GJBaseUtils.h>
#include <Black/GJUtils.h>
#include <Black/GJVnoise.h>
#include <Black/GLightSheet.h>
#include <Black/ParticlePlayerSymbol.h>
#include <Black/PlayerSymbolSprite.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysGlobal.h>
#include <Black/SpriteBank.h>
#include <Black/PSysInterface.h>
#include <Black/PSysManager.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysRenderParticle.h>
#include <Black/PSysRules.h>
#include <Black/PSysProcessInfo.h>
#include <Black/Town.h>
#include <Black/TownCentre.h>
#include <Black/TotemStatue.h>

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

#define TOWN_CENTRE_BELIEF_ORBIT_SPEED_SCALE     0.846f
#define TOWN_CENTRE_BELIEF_MAX_DISTANCE_SCALE    10.0f
#define TOWN_CENTRE_BELIEF_FIGHT_TIME_MIN_FRAC   0.5f
#define TOWN_CENTRE_BELIEF_FIGHT_TIME_MAX_FRAC   1.5f
#define TOWN_CENTRE_BELIEF_PHASE_SPEED_MIN       0.5f
#define TOWN_CENTRE_BELIEF_PHASE_SPEED_VARIATION 0.25f
#define TOWN_CENTRE_BELIEF_MAX_ALPHA             255.0f
#define ATOM_COLLECTION_FLAG_EMITTING            (1 << 2)

// BW1W120 0069c680 BW1M119 inlined
UR_TownCentreBelief::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Centre(NULL), WaitingForTarget(true)
{
}

// BW1W120 0069c6f0 BW1M119 inlined
UR_TownCentreBelief::CollectionData::~CollectionData() {}

// BW1W120 0069c6b0 BW1M119 inlined
UR_TownCentreBelief::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), PlayerNumber(0), OrbitTilt(0.0f), OrbitAngle(0.0f), SpeedPhase(0.0f),
	  TimeToNextFight(0.0f), FightElapsed(0.0f), FightDuration(0.0f)
{
}

// BW1W120 0069c720 BW1M119 inlined
UR_TownCentreBelief::AtomData::~AtomData() {}

static float LerpByBelief(float at_zero, float at_one, float belief)
{
	return (at_one - at_zero) * belief + at_zero;
}

static float ClampUnit(float value)
{
	if (value <= 0.0f)
	{
		return 0.0f;
	}
	if (value < 1.0f)
	{
		return value;
	}
	return 1.0f;
}

// Peaks at one half and is zero at both ends.
static float ArcFactor(float value)
{
	float centred = ClampUnit(value) * 2.0f - 1.0f;
	return 1.0f - centred * centred;
}

// BW1W120 0069bf30 BW1M119 010592d0
bool UR_TownCentreBelief::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	if (data->WaitingForTarget && collection->Manager->Targets.GetNumObjects() != 0)
	{
		data->WaitingForTarget = false;
		data->Centre = dynamic_cast<TownCentre*>(collection->Manager->Targets.TakeTargetObject());

		for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
		     player = GGame::g_game->GetNextActivePlayer(player))
		{
			uint32_t  playerNumber = player->GetPlayerNumber();
			AtomCore* atom = AtomCore::Create();
			atom->BaseScale = 1.0f;
			collection->InitNewAtom(atom, NextGroups);
			AtomData* atomData;
			atom->GetModifierData(this, atomData);
			atomData->PlayerNumber = playerNumber;
			atom->Particle = NEW(430) ParticlePlayerSymbol(playerNumber);
			atomData->OrbitAngle = PSysManager::PSysFloatRand(TWO_PI);
			atomData->OrbitTilt = PSysManager::PSysFloatRand(TWO_PI);
		}
	}

	TownCentre* centre = data->Centre;
	if (centre == NULL)
	{
		return true;
	}
	TotemStatue* statue = centre->totem_statue.Get();
	Town*        town = centre->town.Get();
	if (statue == NULL || town == NULL)
	{
		return true;
	}

	LHPoint position;
	if (statue->Game3dObject != NULL)
	{
		position = statue->Game3dObject->matrix.GetPos();
	}
	else
	{
		position = statue->Pos.ConvertToLHPoint();
	}
	position.y += statue->GetHeight() + HeightAt1;

	float distanceScale = 1.0f;
	if (UseFixedScale)
	{
		LHPoint toCamera(LH3DTech::g_camera.pos.x - position.x, LH3DTech::g_camera.pos.y - position.y,
		                 LH3DTech::g_camera.pos.z - position.z);
		distanceScale = toCamera.GetNorme() * FixedScale;
		if (distanceScale <= 1.0f)
		{
			distanceScale = 1.0f;
		}
		else if (distanceScale >= TOWN_CENTRE_BELIEF_MAX_DISTANCE_SCALE)
		{
			distanceScale = TOWN_CENTRE_BELIEF_MAX_DISTANCE_SCALE;
		}
	}

	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* atomData;
		atom->GetModifierData(this, atomData);

		float belief = town->GetBeliefInPlayer(GGame::g_game->GetPlayer(atomData->PlayerNumber));
		if (belief <= 0.0f)
		{
			belief = 0.0f;
		}
		else if (belief >= 1.0f)
		{
			belief = 1.0f;
		}

		long  order = town->GetBeliefOrderForPlayer(atomData->PlayerNumber);
		float fight = 0.0f;
		float radius;
		float scale;
		float angularSpeed;
		if (order == 0)
		{
			radius = 0.0f;
			angularSpeed = 0.0f;
			scale = belief <= 0.0f ? 0.0f : LerpByBelief(ScaleAt0, ScaleAt1, belief);
		}
		else
		{
			radius = LerpByBelief(RadiusAt0, RadiusAt1, belief);
			float speed = LerpByBelief(SpeedAt0, SpeedAt1, belief);
			scale = belief <= 0.0f ? 0.0f : LerpByBelief(ScaleAt0, ScaleAt1, belief);
			angularSpeed = speed / radius;
			if (order == 1)
			{
				if (atomData->TimeToNextFight <= 0.0f)
				{
					atomData->FightElapsed += PSysManager::TimeStep;
					if (atomData->FightElapsed > atomData->FightDuration)
					{
						float betweenFights = LerpByBelief(TimeBetweenFightsAt0, TimeBetweenFightsAt1, belief);
						atomData->TimeToNextFight = PSysManager::PSysFloatRand(TOWN_CENTRE_BELIEF_FIGHT_TIME_MIN_FRAC,
						                                                       TOWN_CENTRE_BELIEF_FIGHT_TIME_MAX_FRAC) *
						                            betweenFights;
						float duration = LerpByBelief(FightDurationAt0, FightDurationAt1, belief);
						atomData->FightDuration = PSysManager::PSysFloatRand(TOWN_CENTRE_BELIEF_FIGHT_TIME_MIN_FRAC,
						                                                     TOWN_CENTRE_BELIEF_FIGHT_TIME_MAX_FRAC) *
						                          duration;
						atomData->FightElapsed = 0.0f;
					}
					fight = ArcFactor(atomData->FightElapsed / atomData->FightDuration);
				}
				else
				{
					atomData->TimeToNextFight -= PSysManager::TimeStep;
				}
				angularSpeed *= (SpeedUpDuringFight - 1.0f) * fight + 1.0f;
			}
		}

		float levelHeight = (float)order * HeightPerLevel;

		atomData->SpeedPhase = fmodf(PSysManager::TimeStep * AngleSpeedPhaseSpeed + atomData->SpeedPhase, TWO_PI);
		float phaseCos = cosf(atomData->SpeedPhase);
		atomData->OrbitAngle =
			fmodf(((phaseCos + 1.0f) * TOWN_CENTRE_BELIEF_PHASE_SPEED_VARIATION + TOWN_CENTRE_BELIEF_PHASE_SPEED_MIN) *
			              angularSpeed * PSysManager::TimeStep * TOWN_CENTRE_BELIEF_ORBIT_SPEED_SCALE +
			          atomData->OrbitAngle,
			      TWO_PI);
		atomData->OrbitTilt = fmodf(angularSpeed * PSysManager::TimeStep + atomData->OrbitTilt, TWO_PI);

		float   cosAngle = cosf(atomData->OrbitAngle);
		LHPoint offset(cosf(atomData->OrbitTilt) * cosAngle * radius, sinf(atomData->OrbitAngle) * radius,
		               sinf(atomData->OrbitTilt) * cosAngle * radius);
		offset.y += (1.0f - fight) * levelHeight;
		offset *= distanceScale;

		atom->LocalPos = position + offset;
		atom->Scale = scale;

		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->Group == GroupFightSparkle)
			{
				sub->Alpha = (uint8_t)(ArcFactor(fight) * TOWN_CENTRE_BELIEF_MAX_ALPHA);
				if (fight > FightFracWhenEmitting)
				{
					sub->Flags |= ATOM_COLLECTION_FLAG_EMITTING;
				}
				else
				{
					sub->Flags &= ~ATOM_COLLECTION_FLAG_EMITTING;
				}
			}
		}
	}
	return true;
}

#define VOL_FX_MAX_ALPHA             255
#define VOL_FX_COLOUR_MASK           0x00ffffff
#define VOL_FX_ALPHA_SHIFT           24
#define LIGHT_SHEET_NO_COLOUR        0xffffffff
#define LIGHT_SHEET_NO_PLAYER_COLOUR 0xff777777
#define LIGHT_SHEET_WHITE            0xffffffff
#define LIGHT_SHEET_WAVE_HEIGHT      10.0f
#define LIGHT_SHEET_SCALE_FACTOR     1.1f
#define LIGHT_SHEET_NUM_SAMPLES      32

// BW1W120 0069cc90 BW1M119 0142f340
UR_VolFXOnObject::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(VolFXOnObjectList.First), VolFX(NULL)
{
	Target.Pointer = NULL;
	if (VolFXOnObjectList.First != NULL)
	{
		VolFXOnObjectList.First->Previous = this;
	}
	VolFXOnObjectList.Count++;
	VolFXOnObjectList.First = this;
}

// BW1W120 0069ccf0 BW1M119 inlined
UR_VolFXOnObject::AtomData::~AtomData()
{
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		VolFXOnObjectList.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	VolFXOnObjectList.Count--;
	Next = NULL;
	Previous = NULL;
	if (VolFX != NULL)
	{
		VolFX->Release();
	}
}

// BW1W120 0069c7a0 BW1M119 0142fa70
UR_LightSheetOnObject::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(NULL), Sheet(NULL), Colour(LIGHT_SHEET_NO_COLOUR)
{
	Next = LightSheetOnObjectList.First;
	Previous = NULL;
	if (LightSheetOnObjectList.First != NULL)
	{
		LightSheetOnObjectList.First->Previous = this;
	}
	LightSheetOnObjectList.Count++;
	LightSheetOnObjectList.First = this;
}

// BW1W120 0069c820 BW1M119 inlined
UR_LightSheetOnObject::AtomData::~AtomData()
{
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		LightSheetOnObjectList.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	LightSheetOnObjectList.Count--;
	Next = NULL;
	Previous = NULL;
}

// BW1W120 0069ce90 BW1M119 inlined
LH3DGJAnimVolFX* UR_VolFXOnObject::CreateVolFX(Game3DObject* object) const
{
	if (object == NULL)
	{
		return NULL;
	}
	LH3DGJAnimVolFX* vol_fx =
		LH3DGJAnimVolFX::Create(object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)MatInd));
	if (vol_fx != NULL)
	{
		vol_fx->USpeed = AnimSpeedU;
		vol_fx->VSpeed = AnimSpeedV;
		vol_fx->Intensity = ZoomProportionMin;
		vol_fx->TextureFracU = TextFracU;
		vol_fx->TextureFracV = TextFracV;
	}
	return vol_fx;
}

// BW1W120 0069cee0 BW1M119 0142ebb0
bool UR_VolFXOnObject::ModifyAtomCollection(AtomCollection* collection) const
{
	SpellTargets& targets = collection->Manager->Targets;
	while (targets.GetNumObjects() > 0)
	{
		Object* object = dynamic_cast<Object*>(targets.TakeTargetObject());
		if (object == NULL || PCreator == NULL)
		{
			return false;
		}
		Game3DObject* model = object->Game3dObject;
		if (model != NULL)
		{
			AtomCore* atom = AtomCore::Create();
			atom->Particle = PCreator->CreateParticle(atom);
			collection->InitNewAtom(atom, NextGroups);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->Target.Pointer = object;
			data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
			data->VolFX = CreateVolFX(model);
		}
	}

	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);

		if (data->Target.Pointer != NULL)
		{
			if (data->Target.Pointer->IsAvailable() != 1)
			{
				data->Target.Pointer = NULL;
			}
			else
			{
				data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
				if (data->VolFX == NULL)
				{
					data->VolFX = CreateVolFX(data->Target.Pointer->Game3dObject);
				}
				LH3DGJAnimVolFX* vol_fx = data->VolFX;
				if (vol_fx != NULL)
				{
					float strength = collection->Manager->Magnitude;
					if (strength <= 0.0f)
					{
						strength = 0.0f;
					}
					else if (strength >= 1.0f)
					{
						strength = 1.0f;
					}
					long alpha = Alpha;
					if (SetAlphaFromStrength)
					{
						alpha = (long)((double)(uint32_t)Alpha * strength);
					}
					else
					{
						vol_fx->Intensity =
							((ZoomProportionMax - ZoomProportionMin) * strength + ZoomProportionMin) * atom->Scale;
					}
					GPlayer* player = UsePlayerColor ? collection->Manager->GetPlayer() : NULL;
					uint32_t scaled_alpha = (collection->Alpha * (uint32_t)alpha) / VOL_FX_MAX_ALPHA;
					uint32_t colour;
					if (player != NULL)
					{
						colour =
							(player->GetPlayerColour() & VOL_FX_COLOUR_MASK) | (scaled_alpha << VOL_FX_ALPHA_SHIFT);
					}
					else
					{
						colour = (scaled_alpha << VOL_FX_ALPHA_SHIFT) | VOL_FX_COLOUR_MASK;
					}
					vol_fx->SetColorSpecular(colour, atom->Specular);
				}
				continue;
			}
		}
		collection->DeleteFromAtomList(atom);
	}
	return true;
}

// BW1W120 0069c940 BW1M119 0142f430
bool UR_LightSheetOnObject::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}

	CollectionData* collectionData;
	collection->GetModifierData(this, collectionData);
	if (collectionData->FirstUpdate)
	{
		collectionData->FirstUpdate = false;
		for (long i = 0; i < NumAtoms; i++)
		{
			AtomCore* atom = AtomCore::Create();
			atom->Particle = PCreator->CreateParticle(atom);
			collection->InitNewAtom(atom, NextGroups);
			AtomData* data;
			atom->GetModifierData(this, data);
			GPlayer* player = collection->Manager->GetPlayer();
			if (player != NULL)
			{
				data->Colour = player->GetPlayer3DColor().GetColor();
			}
			else
			{
				data->Colour = LIGHT_SHEET_NO_PLAYER_COLOUR;
			}
		}
	}

	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->Sheet == NULL)
		{
			float radius = RadiusFP != NULL ? RadiusFP->GetValue() : DefaultRadius;
			data->Sheet =
				NEW(654) GLightSheet(atom->LocalPos, radius, LH3DColor(LIGHT_SHEET_WHITE), LIGHT_SHEET_WAVE_HEIGHT,
				                     LIGHT_SHEET_SCALE_FACTOR, LIGHT_SHEET_NUM_SAMPLES);
		}
		if (data->Sheet != NULL)
		{
			LH3DColor base(data->Colour);
			uint32_t  alpha = atom->Colour.a;
			data->Sheet->Colour = LH3DColor((uint8_t)((base.r * alpha) >> 8), (uint8_t)((base.g * alpha) >> 8),
			                                (uint8_t)((base.b * alpha) >> 8), (uint8_t)((base.a * alpha) >> 8))
			                          .GetColor();
		}
	}
	return true;
}

#define ATOMS_AT_EP_TARGET_DEFAULT_ATOMS 5

// BW1W120 0069a960 BW1M119 0142d920
bool UR_AtomsAtEPTarget::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	if (data->Target.Pointer == NULL)
	{
		SpellTargets& targets = collection->Manager->Targets;
		if (targets.GetNumObjects() != 0)
		{
			Object* object = dynamic_cast<Object*>(targets.TakeTargetObject());
			if (object != NULL)
			{
				data->Target.Pointer = object;
				data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
				Game3DObject* model = object->Get3DObjectForPSys();
				if (model == NULL)
				{
					return false;
				}
				long numAtoms = model->GetMesh()->ExtraDataCount;
				if (numAtoms == 0)
				{
					numAtoms = ATOMS_AT_EP_TARGET_DEFAULT_ATOMS;
				}
				for (long i = 0; i < numAtoms; i++)
				{
					AtomCore* atom = AtomCore::Create();
					collection->InitNewAtom(atom, NextGroups);
					atom->Particle = PCreator->CreateParticle(atom);
				}
			}
		}
		if (data->Target.Pointer == NULL)
		{
			return true;
		}
	}

	if (data->Target.Pointer != NULL)
	{
		if (data->Target.Pointer->IsAvailable() == 1)
		{
			data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
			Game3DObject* model = data->Target.Pointer->Get3DObjectForPSys();
			if (model == NULL)
			{
				return false;
			}
			long index = 0;
			for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
			{
				LHPoint point;
				if (!model->GetExtraPos(index, &point))
				{
					point = model->matrix.GetPos();
				}
				collection->GlobalToLocal(&point);
				atom->LocalPos = point;
				index++;
			}
			return true;
		}
		data->Target.Pointer = NULL;
	}
	while (collection->Atoms.First != NULL)
	{
		collection->DeleteFromAtomList(collection->Atoms.First);
	}
	return true;
}

#define BELIEF_SPRITE_NOISE_SEED_STEP       0.3f
#define BELIEF_SPRITE_NOISE_OCTAVE_WEIGHT   0.5f
#define BELIEF_SPRITE_RISE_SPEED_SEED_MOD   13
#define BELIEF_SPRITE_RISE_SPEED_SEED_SCALE 0.0249f
#define BELIEF_SPRITE_SEED_FRACTION         (1.0f / 256.0f)
#define BELIEF_SPRITE_SCALE_SEED_PHASE      0.23f
#define BELIEF_SPRITE_DEATH_DELAY           0.3f
#define BELIEF_SPRITE_COLOUR_MASK           0x00ffffff
#define BELIEF_SPRITE_ALPHA_SHIFT           24

static float BeliefSpriteClampUnit(float value)
{
	if (value <= 0.0f)
	{
		return 0.0f;
	}
	if (value < 1.0f)
	{
		return value;
	}
	return 1.0f;
}

// BW1W120 0069b750 BW1M119 01082650
bool UR_BeliefSprite::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}

	while (BeliefSprites.Size != 0)
	{
		BeliefSpriteEntry entry = BeliefSprites[BeliefSprites.Size - 1];
		BeliefSprites.SetSize(BeliefSprites.Size - 1);

		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* data;
		atom->GetModifierData(this, data);
		data->Position = entry.Position;

		float valueFraction =
			BeliefSpriteClampUnit((float)(entry.Value - ValueAlphaMin) / (ValueAlphaMax - ValueAlphaMin));
		data->Alpha = (uint8_t)(long)nearbyintf((float)AlphaMin + ((float)AlphaMax - (float)AlphaMin) * valueFraction);

		atom->Colour = LH3DColor((atom->Colour.GetColor() & ~BELIEF_SPRITE_COLOUR_MASK) |
		                         (entry.Color & BELIEF_SPRITE_COLOUR_MASK));
		atom->LocalPos = entry.Position;
		atom->Scale = 1.0f;
		if (entry.Value > ValueAlphaMin)
		{
			atom->StartSound(SoundOfBelief);
		}
	}

	float     wiggleRampRate = 1.0f / AgeAtMaxOffset;
	float     fadeRate = 1.0f / (FadeTimeEnd - FadeTimeStart);
	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);

		float age = atom->GetAtomAge();
		float noiseTime = age * NoiseFreq;
		float seed = (float)atom->RandomSeed;
		float noiseX = Noise::VSNoise1To1(seed + noiseTime) +
		               Noise::VSNoise1To1(seed + noiseTime * 2.0f) * BELIEF_SPRITE_NOISE_OCTAVE_WEIGHT;
		float seedZ = seed * BELIEF_SPRITE_NOISE_SEED_STEP;
		float noiseZ = Noise::VSNoise1To1(seedZ + noiseTime) +
		               Noise::VSNoise1To1(seedZ + noiseTime * 2.0f) * BELIEF_SPRITE_NOISE_OCTAVE_WEIGHT;
		float wiggle = BeliefSpriteClampUnit(age * wiggleRampRate) * MaxWiggleOffset;
		float riseSpeed =
			(float)(atom->RandomSeed % BELIEF_SPRITE_RISE_SPEED_SEED_MOD) * BELIEF_SPRITE_RISE_SPEED_SEED_SCALE + 1.0f;
		riseSpeed *= RiseSpeed;
		atom->LocalPos = LHPoint(data->Position.x + wiggle * noiseX, data->Position.y + riseSpeed * age,
		                         data->Position.z + wiggle * noiseZ);

		float fade = 0.0f;
		if (age > FadeTimeStart)
		{
			fade = BeliefSpriteClampUnit((age - FadeTimeStart) * fadeRate);
		}
		float alpha = (float)data->Alpha;
		long  faded = (long)nearbyintf(alpha + (-alpha) * fade);
		atom->Colour = LH3DColor((atom->Colour.GetColor() & BELIEF_SPRITE_COLOUR_MASK) |
		                         ((faded & 0xff) << BELIEF_SPRITE_ALPHA_SHIFT));

		if (atom->Particle->IsParticle3DSprite() != NULL)
		{
			float phase = atom->GetAtomAge() *
			                  (seed * BELIEF_SPRITE_SEED_FRACTION * BELIEF_SPRITE_NOISE_SEED_STEP + 1.0f) * ScaleFreq +
			              seed * BELIEF_SPRITE_SCALE_SEED_PHASE;
			atom->StretchHeight =
				(ScaleMax - ScaleMin) * (sinf(phase) * BELIEF_SPRITE_NOISE_OCTAVE_WEIGHT + 1.0f) + ScaleMin;
		}

		if (atom->GetAtomAge() > FadeTimeEnd + BELIEF_SPRITE_DEATH_DELAY)
		{
			collection->DeleteFromAtomList(atom);
		}
	}
	return true;
}
