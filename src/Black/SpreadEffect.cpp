#include "GameTimeConstants.h"
#include "FireEffect.h"

#include <chlasm/LHSample.h>                       /* For LH_SAMPLE_G_FIRE_01 */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

#include "Audio.h"
#include "Camera.h"               /* For class GCamera */
#include "Climate.h"              /* For GClimate::GetMaxRainingOrSnowing */
#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For CREATURE_CUT_AREA_SCALE */
#include "Creature3D.h"           /* For class LH3DCreature */
#include "EffectValues.h"         /* For class EffectValues */
#include "FireGraphic.h"          /* For class FireGraphic */
#include "GJBaseUtils.h"          /* For class GJArray */
#include "GJUtils.h"              /* For boundf */
#include "Game.h"                 /* For GGame */
#include "Game3DObject.h"         /* For class Game3DObject */
#include "Global.h"               /* For GGlobal */
#include "HalfLifeConstants.h"    /* For OneOverLogHalf */
#include "Influence.h"            /* For Influence::CalculatePlayerInfluence */
#include "MapCoords.h"            /* For MapCoords::GetLHPoint */
#include "Object.h"               /* For class Object */
#include "Rand.h"                 /* For GAME_RAND */
#include "Reaction.h"             /* For Reaction::RemoveAllReactionsOfTypeInitiatedByObject */
#include "SpellStormAndTornado.h" /* For SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary */
#include "Utils.h"                /* For GUtils::GetDistanceInMetres */
#include "GameOSFile.h"
#include "GJVnoise.h" /* For class Noise */
#include "GameInfo.h"
#include "PSysLightMaps.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#define BURN_SOUND_COUNT         2
#define FIRE_SPREAD_SPIRAL_STEPS 99999
#define SECONDS_PER_MILLISECOND  0.001f

// The temperature at or above which an object counts as burning, whatever it is made of.
#define FIRE_ALWAYS_BURNING_TEMPERATURE 100.0f

#define FIRE_SMOULDER_FRACTION        0.8f
#define FIRE_LIFE_FRACTION_MULTIPLIER 2.0f

// Offset of the translation within an LHMatrix, as a point.
#define PSYS_FIRE_MATRIX_POS_INDEX 9

// Objects smaller than this get fewer, bigger flames.
#define PSYS_FIRE_SMALL_OBJECT_SIZE 3.0f
#define PSYS_FIRE_MAX_FLAMES_SMALL  2
#define PSYS_FIRE_MAX_FLAMES_LARGE  7

// How much of the height of an object a flame covers.
#define PSYS_FIRE_FLAME_SCALE_TREE    0.2f
#define PSYS_FIRE_FLAME_SCALE_COMPLEX 0.3f
#define PSYS_FIRE_FLAME_SCALE_CITADEL 0.3f
#define PSYS_FIRE_FLAME_SCALE_SMALL   0.5f
#define PSYS_FIRE_FLAME_SCALE_LARGE   0.5f

// Trees are burnt on the inside of their surface.
#define PSYS_FIRE_TREE_SURFACE_SCALE 0.5f

const float HeatValueScale = 100.0f;
const float TemperatureScale = 1.0f;
const float TemperatureChangeRate = 0.1f;
const float FireSizeScale = 1.25f;
const float FireDamageScale = 0.1f;
const float MinCombustionTemperature = 40.0f;
const float MaxReactionTemperature = 100.0f;
const float CharingDecrease = 0.02f;
const float CharingIncrease = 0.04f;
const float CharingLifeThreshold = 0.6f;

class BurnSFX
{
public:
	FireEffect* Owner;
	float       MaxDist;

	BurnSFX() : Owner(NULL), MaxDist(0.0f) {}
};

class TBurnSounds
{
public:
	float            MaxDist;
	GJArray<BurnSFX> Sounds;

	TBurnSounds()
	{
		Sounds.SetSize(BURN_SOUND_COUNT);
		FindMaxDist();
	}

	void FindMaxDist()
	{
		MaxDist = 0.0f;
		for (int i = 0; i < Sounds.GetSize(); i++)
		{
			MaxDist = max(MaxDist, Sounds.Entry(i).MaxDist);
		}
	}
};

static TBurnSounds BurnSounds;

static float OneOverCharingLifeThreshold = 1.0f / CharingLifeThreshold;

static EffectValues BurnValues(EFFECT_TYPE_BURN, 100.0f, NULL, 1.0f, NULL);

// BW1W120 00da0960
GJBitmap      FireGraphic::Bitmap;
LH3DSprite*   FireGraphic::Sprite;
LH3DMaterial* FireGraphic::FlameMaterial;
LH3DMaterial* FireGraphic::SteamMaterial;
LH3DMaterial* FireGraphic::SmokeMaterial;

static uint8_t CurrentProcessSlot;
static uint8_t NextProcessSlot;

FireEffect::FireEffect()
{
	Init();
}

GPlayer* FireEffect::GetPlayer()
{
	return Player;
}

uint32_t FireEffect::GetSaveType()
{
	return GAME_THING_TYPE_FIRE_EFFECT;
}

char* FireEffect::GetDebugText()
{
	return "SpreadEffect:";
}

FireEffect::FireEffect(Object* object, GPlayer* player, GameThing* source)
{
	Init();
	ProcessSlot = NextProcessSlot;
	NextProcessSlot = 0;
	BurningObject = object;
	Source = source;
	Player = player;
	PreviousTemperature = Temperature = BurningObject->GetTemperature();
	BurningObject->fire_effect = this;
	GGame::g_game->GameLists.FireEffects.AddToFirst(this);
	CreateSprites();
	SetFirstCaused(this);
	SetNextCaused(NULL);
}

void FireEffect::Init()
{
	BurnSoundPlaying = false;
	Charing = 0.0f;
	FireReaction = NULL;
	BurningObject = NULL;
	Source = NULL;
	Player = NULL;
	Graphic = NULL;
	Ignited = false;
	Exploding = false;
	Steaming = false;
	Smoking = false;
	ProcessSlot = 0;
}

FireEffect::~FireEffect() {}

void FireEffect::ToBeDeleted(bool32_t delete_now)
{
	GameThing::ToBeDeleted(false);
	GGame::g_game->GameLists.FireEffects.Remove(this);
	RemoveFromFireGroup();
	Deleted = true;
	if (BurningObject != NULL)
	{
		BurningObject->EndOnFire();
		if (FireReaction != NULL)
		{
			FireReaction = NULL;
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject,
			                                                    REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
		}
		BurningObject->fire_effect = NULL;
		BurningObject = NULL;
	}
	if (Graphic != NULL)
	{
		delete Graphic;
		Graphic = NULL;
	}
	bool32_t found = false;
	for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
	{
		BurnSFX& sound = BurnSounds.Sounds[i];
		if (sound.Owner == this)
		{
			StopBurnSound();
			sound.Owner = NULL;
			sound.MaxDist = 0.0f;
			found = true;
			break;
		}
	}
	if (found)
	{
		BurnSounds.FindMaxDist();
	}
}

FireEffect* FireEffect::Create(Object* object, GPlayer* player, GameThing* source)
{
	if (object->IsEffectReceiver(&BurnValues) && !(object->GameThing::Flags & GAME_THING_FLAG_FIREPROOF) &&
	    object->GetCombustionTemperature() != 0.0f)
	{
		FireEffect* fire = NULL;
		if (!(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
		{
			fire = NEW(440) FireEffect(object, player, source);
		}
		if (fire != NULL)
		{
			object->StartOnFire();
		}
		return fire;
	}
	return NULL;
}

void FireEffect::StopBurnSound()
{
	if (BurnSoundPlaying)
	{
		GGlobal::Global.audio->StopPlayingSoundEffect(this, LH_SAMPLE_G_FIRE_01, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
	BurnSoundPlaying = false;
}

void FireEffect::PlayBurnSound()
{
	LHPoint pos;
	if (Get3DSoundPos(&pos) == true)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.SampleNumber = LH_SAMPLE_G_FIRE_01;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = true;
		BurnSoundPlaying = true;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

bool32_t FireEffect::Get3DSoundPos(LHPoint* pos)
{
	if (BurningObject != NULL)
	{
		pos->Set(BurningObject->Pos.GetLHPoint());
		return true;
	}
	return false;
}

float FireEffect::GetObjectTemperature()
{
	return Temperature;
}

float FireEffect::ConvertTemperatureToDamage(Object* object, float temperature)
{
	if (object == NULL)
	{
		return 0.0f;
	}
	float combustionTemperature = object->GetCombustionTemperature();
	if (temperature < combustionTemperature)
	{
		return 0.0f;
	}
	return (temperature - combustionTemperature) / combustionTemperature *
	       object->info->DefenceMultiplier[EFFECT_TYPE_BURN] * FireDamageScale;
}

void FireEffect::SetTemperature(Object* object, float temperature, GameThing* source)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire != NULL)
	{
		fire->Temperature = temperature;
	}
	else if (temperature > object->GetTemperature())
	{
		fire = Create(object, object->GetPlayer(), source);
		if (fire != NULL)
		{
			fire->Temperature = temperature;
		}
	}
}

void FireEffect::Process()
{
	if (Temperature - GetObjectMapTemperature() < 0.1f && Charing == 0.0f)
	{
		ToBeDeleted(false);
		return;
	}
	if (Source != NULL && Source->IsAvailable() != true)
	{
		Source = NULL;
	}
	Ignited = false;
	Exploding = false;
	Steaming = false;
	Smoking = false;
	float combustionTemperature = GetObjectCombustionTemperature();
	if (GetObjectExplosiveTemperature() < Temperature)
	{
		Exploding = true;
	}
	if (PreviousTemperature < combustionTemperature && Temperature >= combustionTemperature)
	{
		Ignited = true;
		if (BurningObject != NULL && BurningObject->IsCreature())
		{
			LH3DCreature* creature3d = BurningObject->CastCreature()->GetCreature3D();
			LHPoint       anus = *creature3d->GetAnusPos();
			float         size = creature3d->Size1 * CREATURE_CUT_AREA_SCALE;
			float         halfSize = size * 0.5f;
			float         eighthSize = size * 0.125f;
			float         quarterSize = eighthSize * 2.0f;
			for (int i = 0; i < 3; i++)
			{
				LHPoint pos;
				pos.x = (GAME_FLOAT_RAND(626, quarterSize)) + anus.x - eighthSize;
				pos.y = (GAME_FLOAT_RAND(627, size)) + anus.y - halfSize;
				pos.z = (GAME_FLOAT_RAND(628, quarterSize)) + anus.z - eighthSize;
				LHPoint direction = anus - pos;
				if (direction.GetNorm() > CREATURE_CUT_MIN_DISTANCE_SQUARED)
				{
					long type = GAME_RAND(632, 3) != 0 ? 0 : 6;
					long cuts = GAME_RAND(633, 8);
					cuts = CLAMPED(cuts, 0, CREATURE_MAX_CUTS);
					creature3d->BeCut(pos, direction, type, cuts);
				}
			}
		}
	}
	float     fireDefence = GetObjectFireDefence();
	bool      cooling = Temperature < combustionTemperature || fireDefence == 0.0f;
	MapCoords pos;
	float     scale = 1.0f;
	BurningObject->GetDefaultFireCentrePos(&pos);
	if ((pos.IsCoastal() || pos.IsWater()) && pos.Altitude() < 2.0f)
	{
		scale = 50.0f;
		Steaming = true;
		cooling = true;
	}
	else
	{
		float rain = GClimate::GetMaxRainingOrSnowing(pos.GetLHPoint());
		float rainCoolingMultiplier;
		if (rain > 0.0f && (rainCoolingMultiplier = BurningObject->GetRainCoolingMultiplier()) > 0.0f)
		{
			scale = rainCoolingMultiplier * rain + 1.0f;
			Steaming = true;
			cooling = true;
			SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary(BurningObject->Pos);
		}
		else if (PreviousTemperature > Temperature)
		{
			Steaming = true;
		}
	}
	if (cooling)
	{
		Temperature = max(Temperature, GetObjectMapTemperature());
		if (Temperature <= PreviousTemperature)
		{
			Temperature -= GetTemperatureChangeRate() *
			               (GetObjectSurfaceArea() * (Temperature + 10.0f - GetObjectMapTemperature())) * scale /
			               GetObjectHeatCapacity();
			if (PreviousTemperature >= combustionTemperature && Temperature < combustionTemperature)
			{
				Smoking = true;
			}
		}
	}
	else
	{
		Temperature += GetTemperatureChangeRate() * Temperature / GetObjectCombustionCeiling();
		Temperature = min(GetObjectCombustionCeiling(), Temperature);
	}
	if (Temperature >= combustionTemperature)
	{
		float damage = (Temperature - combustionTemperature) / (GetObjectCombustionCeiling() - combustionTemperature) *
		               fireDefence;
		damage *= FireDamageScale;
		float life = BurningObject->GetLife();
		if (life < CharingLifeThreshold)
		{
			Charing += CharingIncrease;
			Charing = min(1.0f, Charing);
			float maxCharing = max(0.0f, (CharingLifeThreshold - life) * OneOverCharingLifeThreshold);
			Charing = min(maxCharing, Charing);
		}
		if (life > 0.0f)
		{
			BurningObject->ReduceLifeDueToBurning(damage, Player);
			if (BurningObject == NULL)
			{
				return;
			}
			if (!BurningObject->IsAvailable() || BurningObject->GetLife() <= 0.0f)
			{
				if (!BurningObject->IsCreature())
				{
					BurningObject->DestroyedByEffect(GetPlayer(), 0.0f);
				}
				if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
				{
					return;
				}
			}
		}
	}
	else
	{
		float life = BurningObject->GetLife();
		if (Charing != 0.0f && life != 0.0f)
		{
			Charing -= CharingDecrease;
			Charing = max(0.0f, Charing);
			float maxCharing = max(0.0f, (CharingLifeThreshold - life) * OneOverCharingLifeThreshold);
			Charing = min(Charing, maxCharing);
		}
	}
	float     radius = GetFireRadius();
	LHPoint   wind = GClimate::GetWindAtPoint(&pos.GetLHPoint(), false);
	MapCoords centre = pos;
	MapCoords cursor = centre;
	bool32_t  spread = false;
	if (cursor.InBounds())
	{
		spread = true;
		if (BurningObject->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		{
			GPlayer* player = BurningObject->GetPlayerHoldingThis();
			spread = Influence::CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, 1) > 0.0f;
		}
	}
	if (spread)
	{
		float heatRadius = radius + 10.0f;
		int   count = FIRE_SPREAD_SPIRAL_STEPS;
		long  spiralX = 1;
		long  spiralZ = 1;
		while (count != 0)
		{
			if (GUtils::GetDistanceInMetres(centre, cursor) > heatRadius)
			{
				break;
			}
			for (Object* object = cursor.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = cursor.FindType(OBJECT_TYPE_ANY, object))
			{
				if (object != BurningObject)
				{
					ApplyHeatToCloseObject(object);
				}
			}
			count--;
			cursor += *GUtils::Spiral(spiralX, spiralZ);
		}
	}
	if (IsHeadOfGroup() && IsLessThanReactionTemperature() && GetNextCaused() != NULL)
	{
		FireEffect* fire;
		for (fire = this; fire != NULL; fire = fire->GetNextCaused())
		{
			if (fire->IsAboveReactionTemperature())
			{
				break;
			}
		}
		if (fire != NULL)
		{
			ChangeHeadTo(fire);
		}
	}
	if (!(BurningObject->GameThingWithPos::Flags &
	      (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_PHYSICS)))
	{
		if (FireReaction == NULL && IsAboveReactionTemperature() && !BurningObject->IsVillager(NULL))
		{
			FireReaction = Reaction::CreateReaction(BurningObject, REACTION_REACT_TO_FIRE, Player, 1);
		}
		else if (FireReaction != NULL && IsLessThanReactionTemperature())
		{
			FireReaction = NULL;
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject,
			                                                    REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
		}
	}
	if (GetFireFraction() > 0.1f)
	{
		float distance = GUtils::GetDistanceInMetres(GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		if (distance < BurnSounds.MaxDist || BurnSounds.MaxDist == 0.0f)
		{
			for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
			{
				BurnSFX& sound = BurnSounds.Sounds[i];
				if (sound.Owner == NULL || sound.MaxDist >= BurnSounds.MaxDist)
				{
					if (sound.Owner != NULL)
					{
						sound.Owner->StopBurnSound();
					}
					sound.Owner = this;
					sound.MaxDist = distance;
					break;
				}
			}
			BurnSounds.FindMaxDist();
		}
	}
	else if (BurnSoundPlaying)
	{
		for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
		{
			BurnSFX& sound = BurnSounds.Sounds[i];
			if (sound.Owner == this)
			{
				StopBurnSound();
				sound.Owner = NULL;
				sound.MaxDist = 0.0f;
				BurnSounds.FindMaxDist();
				break;
			}
		}
	}
	PreviousTemperature = Temperature;
}

void FireEffect::RemoveAllFiremen()
{
	LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		node->payload->StopFireFighting();
		node = next;
	}
}

void FireEffect::CleanUpPointersToMe()
{
	LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		Villager*                villager = node->payload;
		if (villager->fire_effect == this)
		{
			villager->StopFireFighting();
		}
		node = next;
	}
}

float FireEffect::ConvertTempDiffToHeatValue(float difference)
{
	return difference * GetTemperatureChangeRate() * GetHeatValueScale();
}

void FireEffect::ApplyHeatToCloseObject(Object* object)
{
	if (BurningObject->IsObjectInMap() && object->IsFireMan())
	{
		return;
	}
	if (Source != NULL && Source == object)
	{
		return;
	}
	float radius = GetFireRadius();
	if (radius == 0.0f)
	{
		return;
	}
	if (!IsOnFire() && Temperature < object->GetCombustionTemperature())
	{
		return;
	}
	MapCoords objectPos;
	MapCoords firePos;
	object->GetDefaultFireCentrePos(&objectPos);
	BurningObject->GetDefaultFireCentrePos(&firePos);
	if (GUtils::GetDistanceInMetres(firePos, objectPos) >= radius + object->GetDefaultFireRadius())
	{
		return;
	}
	if (firePos.Altitude() >= 3.0f || objectPos.Altitude() >= 3.0f)
	{
		if (firePos.Altitude() - objectPos.Altitude() >= object->GetHeight() + GetFireHeight())
		{
			return;
		}
	}
	Object* target = (Object*)object->GetActualObjectToEffect(GetPlayer(), true);
	if (target == NULL)
	{
		return;
	}
	float difference = Temperature - target->GetTemperature();
	if (difference <= 0.0f)
	{
		return;
	}
	FireEffect* fire = target->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(target, GetPlayer(), NULL);
		if (fire == NULL)
		{
			return;
		}
	}
	float heat = ConvertTempDiffToHeatValue(difference);
	float maxHeat = GetObjectsTotalHeat() * 0.5f;
	heat = min(heat, maxHeat);
	fire->AddHeat(heat, difference);
	if (!IsOnFire())
	{
		AddHeat(-heat, -difference);
	}
	if (!target->IsInMagicHand() && fire->GetFirstCaused() != GetFirstCaused())
	{
		AddToMyFireGroup(fire);
	}
	if (target->IsVillager(NULL) && ((Villager*)target)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
	{
		((Villager*)target)->SetupOnFire(this);
	}
}

void FireEffect::AddToMyFireGroup(FireEffect* fire)
{
	if (IsInSameFireGroupAs(fire))
	{
		return;
	}
	FireEffect* fireFirst = fire->GetFirstCaused();
	FireEffect* myFirst = GetFirstCaused();
	if (fireFirst != NULL && (fireFirst != fire || fire->GetNextCaused() != NULL))
	{
		LHLinkedList<Villager*>& firemen = GetFirstCaused()->Firemen;
		LHLinkedNode<Villager*>* lastNode = firemen.GetLastNode();
		if (lastNode != NULL)
		{
			lastNode->next.Set(fireFirst->Firemen.GetStart());
		}
		else
		{
			firemen.head.Set(fireFirst->Firemen.GetStart());
		}
		firemen.count += fireFirst->Firemen.count;
		fireFirst->Firemen.head.Set(NULL);
		fireFirst->Firemen.count = 0;
		FireEffect* last = fireFirst;
		while (last->GetNextCaused() != NULL)
		{
			last->SetFirstCaused(myFirst);
			last = last->GetNextCaused();
		}
		last->SetFirstCaused(myFirst);
		last->SetNextCaused(GetNextCaused());
		SetNextCaused(fireFirst);
	}
	else
	{
		LHLinkedList<Villager*>& firemen = GetFirstCaused()->Firemen;
		LHLinkedNode<Villager*>* lastNode = firemen.GetLastNode();
		if (lastNode != NULL)
		{
			lastNode->next.Set(fire->Firemen.GetStart());
		}
		else
		{
			firemen.head.Set(fire->Firemen.GetStart());
		}
		firemen.count += fire->Firemen.count;
		fire->Firemen.head.Set(NULL);
		fire->Firemen.count = 0;
		fire->SetNextCaused(GetNextCaused());
		SetNextCaused(fire);
		fire->SetFirstCaused(myFirst);
	}
}

void FireEffect::ChangeHeadTo(FireEffect* head)
{
	if (GetFirstCaused() != this)
	{
		return;
	}
	LHLinkedNode<Villager*>* lastNode = head->Firemen.GetLastNode();
	if (lastNode != NULL)
	{
		lastNode->next.Set(Firemen.GetStart());
	}
	else
	{
		head->Firemen.head.Set(Firemen.GetStart());
	}
	head->Firemen.count += Firemen.count;
	Firemen.head.Set(NULL);
	Firemen.count = 0;
	FireEffect* first = GetFirstCaused();
	for (FireEffect* fire = first; fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->GetNextCaused() == head)
		{
			fire->SetNextCaused(head->GetNextCaused());
			head->SetFirstCaused(head);
			head->SetNextCaused(first);
		}
		fire->SetFirstCaused(head);
	}
}

bool32_t FireEffect::RemoveFromFireGroup()
{
	FireEffect* first = GetFirstCaused();
	if (first == this)
	{
		if (GetNextCaused() == NULL)
		{
			RemoveAllFiremen();
			return true;
		}
		CleanUpPointersToMe();
		ChangeHeadTo(GetNextCaused());
		GetFirstCaused()->SetNextCaused(GetNextCaused());
		SetFirstCaused(this);
		SetNextCaused(NULL);
		return false;
	}
	if (first == NULL)
	{
		return false;
	}
	CleanUpPointersToMe();
	for (FireEffect* fire = first; fire->GetNextCaused() != NULL; fire = fire->GetNextCaused())
	{
		if (fire->GetNextCaused() == this)
		{
			fire->SetNextCaused(GetNextCaused());
			SetFirstCaused(this);
			SetNextCaused(NULL);
			if (fire->GetNextCaused() == NULL)
			{
				return false;
			}
		}
	}
	return false;
}

bool32_t FireEffect::IsInSameFireGroupAs(FireEffect* fire)
{
	if (fire != NULL)
	{
		if (GetFirstCaused() == fire->GetFirstCaused())
		{
			return true;
		}
		for (FireEffect* member = GetFirstCaused(); member != NULL; member = member->GetNextCaused())
		{
			if (member == fire)
			{
				return true;
			}
		}
	}
	return false;
}

void FireEffect::GetFireCentre(MapCoords* centre)
{
	BurningObject->GetDefaultFireCentrePos(centre);
}

float FireEffect::GetFireRadius()
{
	float fraction = GetFireFraction();
	fraction = boundf(0.0f, fraction, 1.0f);
	return BurningObject->GetDefaultFireRadius() * FireSizeScale * fraction;
}

float FireEffect::GetFireHeight()
{
	float range = GetObjectCombustionCeiling() - GetObjectMapTemperature();
	if (range < 0.0001f)
	{
		range = 0.0001f;
	}
	float fraction = (Temperature - GetObjectMapTemperature()) / range;
	fraction = boundf(0.0f, fraction, 1.0f);
	return BurningObject->GetHeight() * FireSizeScale * fraction;
}

float FireEffect::GetMaxFireRadius()
{
	if (BurningObject != NULL)
	{
		return BurningObject->GetDefaultFireRadius() * FireSizeScale;
	}
	return 0.0f;
}

float FireEffect::GetSafeFireRadius()
{
	float radius = 0.0f;
	if (BurningObject != NULL)
	{
		radius = min(GetMaxFireRadius(), GetFireRadius()) + 1.0f;
	}
	return radius;
}

FireEffect* FireEffect::GetNearestFireTo(const MapCoords& pos)
{
	FireEffect* fire = GetFirstCaused();
	FireEffect* nearest = NULL;
	if (fire == NULL)
	{
		return NULL;
	}
	float nearestDistance = 10000000.0f;
	for (; fire != NULL; fire = fire->GetNextCaused())
	{
		Object* object = fire->GetObjectA();
		if (object == NULL)
		{
			continue;
		}
		MapCoords centre;
		object->GetDefaultFireCentrePos(&centre);
		float radius = max(object->GetDefaultFireRadius(), fire->GetSafeFireRadius());
		float distance = GUtils::GetDistanceInMetres(&pos, &centre) - radius;
		if (distance < nearestDistance && fire->IsAboveReactionTemperature())
		{
			nearestDistance = distance;
			nearest = fire;
		}
	}
	return nearest;
}

float FireEffect::ConvertToTemperature(EffectValues& values)
{
	float temperature = values.numbers.values[EFFECT_TYPE_BURN];
	return temperature * TemperatureScale;
}

float FireEffect::GetObjectExplosiveTemperature()
{
	return GetObjectCombustionTemperature() * 3.0f;
}

float FireEffect::GetObjectCombustionTemperature()
{
	if (BurningObject == NULL)
	{
		return 0.0f;
	}
	float temperature = BurningObject->GetCombustionTemperature();
	if (temperature < MinCombustionTemperature)
	{
		temperature = MinCombustionTemperature;
	}
	return temperature;
}

float FireEffect::GetObjectCombustionCeiling()
{
	return GetObjectCombustionTemperature() * 2.0f;
}

float FireEffect::GetObjectMapTemperature()
{
	return BurningObject->Pos.GetTemperature();
}

float FireEffect::GetObjectHeatCapacity()
{
	return max(1.0f, BurningObject->GetHeatCapacity());
}

float FireEffect::GetObjectSurfaceArea()
{
	return BurningObject->GetRadius() * BurningObject->GetHeight() * 4.0f;
}

float FireEffect::GetObjectFireDefence()
{
	return BurningObject->info->DefenceMultiplier[EFFECT_TYPE_BURN];
}

float FireEffect::GetTemperatureChangeRate()
{
	return TemperatureChangeRate;
}

float FireEffect::GetHeatValueScale()
{
	return HeatValueScale;
}

float FireEffect::GetObjectRadius()
{
	if (BurningObject == NULL)
	{
		return 0.0f;
	}
	return BurningObject->GetRadius();
}

float FireEffect::GetTotalGroupRadius()
{
	float total = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->IsOnFire())
		{
			total += fire->GetObjectRadius();
		}
	}
	return total;
}

float FireEffect::GetHighestPriorityValueOfBurningObjects()
{
	float highest = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->BurningObject != NULL)
		{
			float priority = fire->BurningObject->info->BurningPriority;
			if (priority > highest)
			{
				highest = priority;
			}
		}
	}
	return highest;
}

void FireEffect::Draw()
{
	if (Graphic != NULL)
	{
		Graphic->Update(this, LH3DTech::GetGameTimeInc() * SECONDS_PER_MILLISECOND);
		Graphic->AddDrawing();
	}
}

bool32_t FireEffect::IsOnFire()
{
	return Temperature >= GetObjectCombustionTemperature();
}

bool32_t FireEffect::IsAboveReactionTemperature()
{
	return Temperature >= MaxReactionTemperature || GetObjectCombustionTemperature() <= Temperature;
}

bool32_t FireEffect::IsLessThanReactionTemperature()
{
	return Temperature < MaxReactionTemperature && GetObjectCombustionTemperature() > Temperature;
}

float FireEffect::GetFireFraction()
{
	float smoulder = GetObjectCombustionTemperature() * FIRE_SMOULDER_FRACTION;
	float fraction = (Temperature - smoulder) / (GetObjectCombustionCeiling() - smoulder);
	float life_limit = BurningObject->GetLife() * FIRE_LIFE_FRACTION_MULTIPLIER;
	if (life_limit <= fraction)
	{
		fraction = life_limit;
	}
	if (fraction <= 0.0f)
	{
		return 0.0f;
	}
	return fraction < 1.0f ? fraction : 1.0f;
}

void FireEffect::SetOnFire(Object* object, float temperature)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(object, object->GetPlayer(), NULL);
		if (fire == NULL)
		{
			return;
		}
	}
	fire->Temperature = fire->GetObjectCombustionTemperature() + fire->GetObjectCombustionCeiling() * temperature;
}

Object* FireEffect::GetObjectA()
{
	return BurningObject;
}

float FireEffect::GetObjectsTotalHeat()
{
	return (GetObjectTemperature() - GetObjectMapTemperature()) * GetObjectHeatCapacity();
}

void FireEffect::AddHeat(float heat, float max_change)
{
	float change = heat / GetObjectHeatCapacity();
	if (fabsf(max_change) < fabsf(change))
	{
		change = max_change;
	}
	Temperature += change;
}

void FireEffect::ApplyEffectToFireEffectIfNecessary(Object* object, EffectValues& values)
{
	Object* target = (Object*)object->GetActualObjectToEffect(values.GetCausedPlayer(), true);
	if (target == NULL)
	{
		return;
	}
	float temperature = ConvertToTemperature(values);
	if (temperature == 0.0f)
	{
		return;
	}
	FireEffect* fire = target->GetFireEffect();
	if (fire == NULL)
	{
		if (temperature <= 0.0f)
		{
			return;
		}
		fire = Create(target, values.GetPlayer(), values.AppliedBy);
		if (fire == NULL)
		{
			return;
		}
	}
	float difference = fire->GetObjectMapTemperature() + temperature - fire->GetObjectTemperature();
	fire->AddHeat(ConvertTempDiffToHeatValue(difference), difference);
	if (target->IsVillager(NULL) && ((Villager*)target)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
	{
		((Villager*)target)->SetupOnFire(NULL);
	}
}

void FireEffect::ProcessList()
{
	CurrentProcessSlot = 0;
	for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
	{
		BurnSFX& sound = BurnSounds.Sounds[i];
		if (sound.Owner != NULL)
		{
			sound.MaxDist =
				GUtils::GetDistanceInMetres(sound.Owner->GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		}
	}
	BurnSounds.FindMaxDist();
	FOREACH_LH_LIST_HEAD_SAFE(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (!(fire->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && fire->ProcessSlot == CurrentProcessSlot)
		{
			fire->Process();
		}
	}
	for (int j = 0; j < BurnSounds.Sounds.GetSize(); j++)
	{
		if (BurnSounds.Sounds[j].Owner != NULL)
		{
			BurnSounds.Sounds[j].Owner->PlayBurnSound();
		}
	}
}

void FireEffect::DebugDraw() {}

void FireEffect::CheckToSeeIfObjectIsNearOnFireObject(Object* object)
{
	if (!object->IsEffectReceiver(&BurnValues))
	{
		return;
	}
	MapCoords pos;
	object->GetDefaultFireCentrePos(&pos);
	if (!pos.InBounds())
	{
		return;
	}
	for (Object* other = pos.FindType(OBJECT_TYPE_ANY, NULL); other != NULL;
	     other = pos.FindType(OBJECT_TYPE_ANY, other))
	{
		if (other != object && other->GetFireEffect() != NULL)
		{
			other->GetFireEffect()->ApplyHeatToCloseObject(object);
		}
	}
}

void FireEffect::CopyFromObjectToObject(Object* from, Object* to)
{
	if (from == NULL || to == NULL)
	{
		return;
	}
	FireEffect* fire = from->GetFireEffect();
	if (fire == NULL)
	{
		return;
	}
	FireEffect* copy = to->GetFireEffect();
	if (copy == NULL)
	{
		copy = Create(to, fire->GetPlayer(), fire->Source);
		if (copy == NULL)
		{
			return;
		}
	}
	fire->AddToMyFireGroup(copy);
	if (copy->Temperature < fire->Temperature)
	{
		copy->Temperature = fire->Temperature;
	}
	copy->PreviousTemperature = copy->Temperature;
}

void FireEffect::MoveFromObjectToObject(Object* from, Object* to)
{
	if (from == NULL || to == NULL)
	{
		return;
	}
	FireEffect* fire = from->GetFireEffect();
	if (fire == NULL)
	{
		return;
	}
	to->fire_effect = fire;
	from->fire_effect = NULL;
	if (fire->FireReaction != NULL)
	{
		fire->FireReaction->SetInitiatingObject(to);
	}
	fire->BurningObject = to;
}

bool32_t FireEffect::IsHeadOfGroup()
{
	return GetFirstCaused() == this;
}

#define FIRE_SPECULAR_TEMPERATURE_SCALE 0.001f
#define FIRE_SPECULAR_NOISE_SPEED       0.6f
#define FIRE_SPECULAR_NOISE_AMOUNT      0.2f

uint32_t FireEffect::GetFireEffectSpecularColor()
{
	float    intensity = FIRE_SPECULAR_TEMPERATURE_SCALE * Temperature;
	float    seed = ((float)GGame::g_game->data.GameTurn + GGame::g_game->TurnFraction) * FIRE_SPECULAR_NOISE_SPEED +
	                (float)((uintptr_t)this & 0xffff);
	float    glow = boundf(0.0f, (Noise::VLNoise1To1(seed) * FIRE_SPECULAR_NOISE_AMOUNT + 1.0f) * intensity, 1.0f);
	uint32_t level = (int)((1.0f - Charing) * glow * 255.0f) & 0xff;
	return 0xff000000 | (((level * 45) >> 6) & 0xff) << 16 | (((level * 15) >> 6) & 0xff) << 8;
}

uint32_t FireEffect::GetFireEffectCharingColor()
{
	int      level = (int)(Charing * 255.0f) & 0xff;
	uint32_t grey = (((unsigned)(-175 * level) >> 8) - 1) & 0xff;
	return 0xff000000 | grey << 16 | grey << 8 | grey;
}

void FireEffect::StartedMoving(int in_hand)
{
	RemoveFromFireGroup();
	if (FireReaction != NULL)
	{
		FireReaction = NULL;
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
	}
	if (in_hand)
	{
		FireReaction = Reaction::CreateReaction(BurningObject, REACTION_REACT_TO_BURNING_OBJECT_IN_HAND, Player, 1);
	}
}

void FireEffect::SetOutMagicHand()
{
	FireReaction = NULL;
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
}

FireGraphic* FireEffect::CreateSprites()
{
	if (Graphic != NULL)
	{
		delete Graphic;
		Graphic = NULL;
	}
	Graphic = FireGraphic::Create(this);
	return Graphic;
}

bool32_t FireEffect::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Charing);
	file.WriteSafe(CurrentProcessSlot);
	file.WriteSafe(ProcessSlot);
	file.WriteSafe(NextProcessSlot);
	file.WriteIt(Temperature);
	file.WriteIt(PreviousTemperature);
	file.WritePtr(BurningObject);
	file.WritePtr(Source);
	file.WritePtr(Player);
	file.WritePtr(FireReaction);
	file.WriteSafe(Flags);
	file.WritePtr(NextCaused);
	file.WritePtr(FirstCaused);
	if (file.WriteSafe(Firemen))
	{
		file.WriteSafe(CurrentProcessSlot);
		file.WriteSafe(NextProcessSlot);
	}
	return true;
}

bool32_t FireEffect::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Charing);
	file.ReadSafe(CurrentProcessSlot);
	file.ReadSafe(ProcessSlot);
	file.ReadSafe(NextProcessSlot);
	file.ReadIt(Temperature);
	file.ReadIt(PreviousTemperature);
	file.ReadPtr((GameThing**)&BurningObject);
	file.ReadPtr((GameThing**)&Source);
	file.ReadPtr((GameThing**)&Player);
	file.ReadPtr((GameThing**)&FireReaction);
	file.ReadSafe(Flags);
	file.ReadPtr((GameThing**)&NextCaused);
	file.ReadPtr((GameThing**)&FirstCaused);
	if (file.ReadSafe(Firemen))
	{
		file.ReadSafe(CurrentProcessSlot);
		file.ReadSafe(NextProcessSlot);
	}
	return true;
}

void FireEffect::ResolveLoad()
{
	CreateSprites();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

bool Object::GetPSysFireFlameMatrix(LHMatrix* matrix)
{
	if (!Game3dObject)
	{
		return false;
	}
	*matrix = Game3dObject->matrix;
	return true;
}

bool Object::GetPSysFireWorldFlamePos(const LHPoint& pos, int bone_index, LHPoint* world_pos)
{
	if (!Game3dObject)
	{
		*world_pos = pos;
		return false;
	}
	if (Game3dObject->IsComplex())
	{
		if (!Game3dObject->GetMesh())
		{
			return false;
		}
		LH3DComplexObject* complex = static_cast<LH3DComplexObject*>(static_cast<LH3DObject*>(Game3dObject));
		if (!complex->BoneMatrices)
		{
			return false;
		}
		const LHMatrix& bone = complex->BoneMatrices[bone_index];
		world_pos->x = bone.m[PSYS_FIRE_MATRIX_POS_INDEX];
		world_pos->y = bone.m[PSYS_FIRE_MATRIX_POS_INDEX + 1];
		world_pos->z = bone.m[PSYS_FIRE_MATRIX_POS_INDEX + 2];
		return true;
	}
	LHMATRIX_TRANSFORM_POINT(*world_pos, pos, Game3dObject->matrix);
	return true;
}

bool Object::GetPSysFireLocalRndFlamePos(LHPoint* point, int* bone_index)
{
	if (!Game3dObject)
	{
		*bone_index = 0;
		return false;
	}
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (!mesh)
	{
		return false;
	}
	const LHMatrix* bones = NULL;
	LHMatrix        animated_bones;
	if (Game3dObject->IsAnimated())
	{
		LHMatrix identity;
		identity.SetIdentity();
		LH3DAnim::SetTransform(LH3DMesh::g_current_list_matrix, mesh, identity);
		bones = LH3DMesh::g_current_list_matrix;
	}
	else if (Game3dObject->IsComplex())
	{
		bones = static_cast<LH3DComplexObject*>(static_cast<LH3DObject*>(Game3dObject))->BoneMatrices;
		if (!bones)
		{
			return false;
		}
	}
	if (bones)
	{
		*bone_index = GRand::LocalRand(mesh->flags & LH3D_MESH_FLAGS_BONE_COUNT_MASK);
		animated_bones = bones[*bone_index];
		point->x = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX];
		point->y = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX + 1];
		point->z = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX + 2];
		return true;
	}
	GJUtils::GetRandomLocalSurfacePos(mesh, point, NULL);
	if (IsAnyKindOfTree())
	{
		point->x *= PSYS_FIRE_TREE_SURFACE_SCALE;
		point->y *= PSYS_FIRE_TREE_SURFACE_SCALE;
		point->z *= PSYS_FIRE_TREE_SURFACE_SCALE;
	}
	return true;
}

float Object::GetPSysFireLocalFlameScale()
{
	if (!Game3dObject)
	{
		return 0.0f;
	}
	float size = Get2DRadius();
	float height = GetHeight();
	if (size <= height)
	{
		size = height;
	}
	float scale;
	if (IsAnyKindOfTree())
	{
		scale = PSYS_FIRE_FLAME_SCALE_TREE;
	}
	else if (Game3dObject->IsComplex())
	{
		scale = PSYS_FIRE_FLAME_SCALE_COMPLEX;
	}
	else if (IsCitadelPart())
	{
		scale = PSYS_FIRE_FLAME_SCALE_CITADEL;
	}
	else if (size < PSYS_FIRE_SMALL_OBJECT_SIZE)
	{
		scale = PSYS_FIRE_FLAME_SCALE_SMALL;
	}
	else
	{
		scale = PSYS_FIRE_FLAME_SCALE_LARGE;
	}
	return GetHeight() * scale;
}

uint32_t Object::GetPSysFireMaxFlames()
{
	if (!Game3dObject)
	{
		return 0;
	}
	float size = Get2DRadius();
	float height = GetHeight();
	if (size <= height)
	{
		size = height;
	}
	if (IsAnyKindOfTree())
	{
		return PSYS_FIRE_MAX_FLAMES_SMALL;
	}
	return size < PSYS_FIRE_SMALL_OBJECT_SIZE ? PSYS_FIRE_MAX_FLAMES_SMALL : PSYS_FIRE_MAX_FLAMES_LARGE;
}

void FireEffect::SetNextCaused(FireEffect* fire)
{
	NextCaused = fire;
}

void FireEffect::SetFirstCaused(FireEffect* fire)
{
	FirstCaused = fire;
}

FireEffect* FireEffect::GetNextCaused()
{
	return NextCaused;
}

FireEffect* FireEffect::GetFirstCaused()
{
	return FirstCaused;
}

#define FIRE_GRAPHIC_CATCH_UP_TURNS     10
#define FIRE_GRAPHIC_CATCH_UP_MAX       4.3f
#define FIRE_GRAPHIC_LIGHT_FRACTION     0.6f
#define FIRE_GRAPHIC_LIGHT_NOISE_SPEED  0.6f
#define FIRE_GRAPHIC_LIGHT_NOISE_AMOUNT 0.2f
#define FIRE_GRAPHIC_FLAME_RATE_DIVISOR 4.3f
#define FIRE_GRAPHIC_FLAME_LIFETIME     4.3f
#define FIRE_GRAPHIC_FLAME_FADE_IN      1.0f
#define FIRE_GRAPHIC_FLAME_SCALE        0.5f
#define FIRE_GRAPHIC_FLAME_ALPHA        250.0f
#define FIRE_GRAPHIC_MAX_ALPHA          255.0f
#define FIRE_GRAPHIC_STEAM_MIN_TEMP     75.0f
#define FIRE_GRAPHIC_PUFF_DURATION      30.0f
#define FIRE_GRAPHIC_PUFF_RATE          4.0f
#define FIRE_GRAPHIC_PUFF_LIFETIME      3.0f
#define FIRE_GRAPHIC_PUFF_MIN_SCALE     0.2f
#define FIRE_GRAPHIC_PUFF_MAX_SCALE     2.6f
#define FIRE_GRAPHIC_PUFF_SPREAD        1.0f
#define FIRE_GRAPHIC_PUFF_WIND_SCALE    0.5f
#define FIRE_GRAPHIC_PUFF_WIND_RESPONSE 0.1f
#define FIRE_GRAPHIC_STEAM_ALPHA        100.0f
#define FIRE_GRAPHIC_STEAM_RISE         1.0f
#define FIRE_GRAPHIC_SMOKE_ALPHA        180.0f
#define FIRE_GRAPHIC_SMOKE_RISE         2.0f
#define FIRE_GRAPHIC_ANIMATION_RATE     25.0f
#define FIRE_GRAPHIC_ANIMATION_FRAMES   32.0
#define FIRE_GRAPHIC_FLAME_COLOUR       0xff713c
#define FIRE_GRAPHIC_STEAM_COLOUR       0xffffff
#define FIRE_GRAPHIC_SMOKE_COLOUR       0x707070
#define FIRE_GRAPHIC_ROCK_FIXED_POINT   65536.0f
#define FIRE_GRAPHIC_ROCK_UNITS         0.1
#define FIRE_GRAPHIC_SPRITE_ASPECT      2.0f
#define FIRE_GRAPHIC_LIGHT_BITMAP_WIDTH 6
#define FIRE_GRAPHIC_LIGHT_MIN_RADIUS   2.0f
#define FIRE_GRAPHIC_STEAM_SAMPLE       LH_SAMPLE_G_STEAM_01

#define FIRE_GRAPHIC_LIGHT_BITMAP_PATH  ".\\data\\spells\\lightmaps\\S_LMFireBall.raw"
#define FIRE_GRAPHIC_FIRE_TEXTURE_PATH  ".\\data\\textures\\S_Fire.raw"
#define FIRE_GRAPHIC_SHEET_TEXTURE_PATH ".\\data\\textures\\S_SpriteSheet3.raw"

FireGraphic::SpritePos::~SpritePos() {}

FireGraphic* FireGraphic::Create(FireEffect* fire)
{
	if (fire != NULL && fire->BurningObject != NULL && fire->BurningObject->Game3dObject != NULL)
	{
		return NEW(1717) FireGraphic(fire);
	}
	return NULL;
}

FireGraphic::FireGraphic(FireEffect* fire)
{
	Fire = fire;
	FlameSprites.First = NULL;
	FlameSprites.Count = 0;
	SteamSprites.First = NULL;
	SteamSprites.Count = 0;
	SmokeSprites.First = NULL;
	SmokeSprites.Count = 0;
	SetToZero();
	Object* object = fire->BurningObject;
	IsRock = object->IsRock() == 1;
	bool drawFlames;
	bool drawSmoke;
	bool drawSteam;
	bool drawLight;
	object->GetFireGPHXDrawn(&drawFlames, &drawSmoke, &drawSteam, &drawLight);
	HasFlames = drawFlames;
	HasSmoke = drawSmoke;
	HasSteam = drawSteam;
	HasLight = drawLight;
	MaxFlames = object->GetPSysFireMaxFlames();
	FlameScale = object->GetPSysFireLocalFlameScale();
	if (Bitmap.Data == NULL)
	{
		Bitmap.LoadBitmapFromFile(FIRE_GRAPHIC_LIGHT_BITMAP_PATH, FIRE_GRAPHIC_LIGHT_BITMAP_WIDTH, GJ_BITMAP_RGB_DEPTH,
		                          1, 1);
	}
	if ((object->Flags & GAME_THING_WITH_POS_FLAG_FIXED) && object->Get2DRadius() > FIRE_GRAPHIC_LIGHT_MIN_RADIUS)
	{
		LightMap.Bitmap = &Bitmap;
	}
	if (Sprite == NULL)
	{
		Sprite = LH3DSprite::Create(1, false);
		Sprite->Size = 1.0f;
		Sprite->Aspect = FIRE_GRAPHIC_SPRITE_ASPECT;
	}
	if (FlameMaterial == NULL)
	{
		FlameMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                               GJUtils::CreateSharedTexture(FIRE_GRAPHIC_FIRE_TEXTURE_PATH));
	}
	if (SteamMaterial == NULL)
	{
		SteamMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                               GJUtils::CreateSharedTexture(FIRE_GRAPHIC_SHEET_TEXTURE_PATH));
	}
	if (SmokeMaterial == NULL)
	{
		SmokeMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                           GJUtils::CreateSharedTexture(FIRE_GRAPHIC_SHEET_TEXTURE_PATH));
	}
}

FireGraphic::~FireGraphic()
{
	while (FlameSprites.First != NULL)
	{
		FlameSprites.DeleteFromList(FlameSprites.First);
	}
	while (SteamSprites.First != NULL)
	{
		SteamSprites.DeleteFromList(SteamSprites.First);
	}
	while (SmokeSprites.First != NULL)
	{
		SmokeSprites.DeleteFromList(SmokeSprites.First);
	}
}

void FireGraphic::SetToZero()
{
	FlameSpawn = 0.0f;
	FlamesSpawned = 0;
	SteamSpawn = 0.0f;
	SteamSpawned = 0;
	SteamStartTurn = 0;
	SteamStartTemperature = 0.0f;
	SmokeSpawn = 0.0f;
	SmokeSpawned = 0;
	SmokeStartTurn = 0;
	SmokeLocalPos = LHPoint(0.0f, 0.0f, 0.0f);
	SmokeFlameIndex = 0;
	MaxFlames = 0;
	FlamesStarted = false;
	LastFireFraction = 0.0f;
	IsRock = false;
	HasFlames = true;
	HasSmoke = true;
	HasSteam = true;
	HasLight = true;
	FlameScale = 1.0f;
	DrawScale = 1.0f;
	LastUpdateTurn = 0xffffffff;
}

void FireGraphic::PlaySteamSound()
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.AttachedObject = this;
	options.SampleNumber = FIRE_GRAPHIC_STEAM_SAMPLE;
	options.Positional = true;
	options.Follow = false;
	options.XPos = FlameMatrix._41;
	options.YPos = FlameMatrix._42;
	options.ZPos = FlameMatrix._43;
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

void FireGraphic::Update(FireEffect* fire, float dt)
{
	float   fraction = fire->GetFireFraction();
	Object* object = fire->BurningObject;
	if (object != NULL)
	{
		object->GetPSysFireFlameMatrix(&FlameMatrix);
		DrawScale = 1.0f;
	}
	uint32_t turn = GGame::g_game->data.GameTurn;
	if (LastUpdateTurn != 0xffffffff && turn - LastUpdateTurn > FIRE_GRAPHIC_CATCH_UP_TURNS &&
	    !(fraction == LastFireFraction))
	{
		float catchUp = (float)(uint32_t)((LastUpdateTurn - turn) * GGameInfo::Info.MillisecondsPerGameTurn);
		if (!(catchUp < FIRE_GRAPHIC_CATCH_UP_MAX))
		{
			catchUp = FIRE_GRAPHIC_CATCH_UP_MAX;
		}
		dt += catchUp;
	}
	if (HasFlames)
	{
		UpdateFlames(fire, dt);
	}
	if (HasSteam)
	{
		UpdateSteam(fire, dt);
	}
	if (HasSmoke)
	{
		UpdateSmoke(fire, dt);
	}
	if (HasLight && LightMap.Bitmap != NULL && LightMap.Bitmap->Data != NULL)
	{
		uint8_t depth = LightMap.Bitmap->Depth;
		if (depth != GJ_BITMAP_RGB_DEPTH && depth != GJ_BITMAP_GREY_DEPTH)
		{
			return;
		}
		float brightness = fire->GetFireFraction() * FIRE_GRAPHIC_LIGHT_FRACTION;
		float seed = ((float)turn + GGame::g_game->TurnFraction) * FIRE_GRAPHIC_LIGHT_NOISE_SPEED +
		             (float)((uintptr_t)this & 0xffff);
		float intensity =
			(Noise::VLNoise1To1(seed) * FIRE_GRAPHIC_LIGHT_NOISE_AMOUNT + 1.0f) * (1.0f - fire->Charing) * brightness;
		if (intensity > 0.0f)
		{
			if (!(intensity < 1.0f))
			{
				intensity = 1.0f;
			}
			LightMap.Intensity = intensity;
			LightMap.Position = FlameMatrix.GetPos();
			PSysLightMaps::List.Maps.PushBack(&LightMap);
		}
	}
	LastUpdateTurn = turn;
	LastFireFraction = fraction;
}

void FireGraphic::UpdateFlames(FireEffect* fire, float dt)
{
	Object* object = fire->BurningObject;
	float   fraction = fire->GetFireFraction();
	if (!(fraction == 0.0f))
	{
		float maxFlames = (float)MaxFlames;
		FlameSpawn += maxFlames / FIRE_GRAPHIC_FLAME_RATE_DIVISOR * fraction * dt;
		if (fire->Exploding && !FlamesStarted)
		{
			FlamesStarted = true;
			FlameSpawn += maxFlames;
		}
		if (fire->Ignited)
		{
			FlameSpawn += (float)((MaxFlames + 1) / 2);
		}
	}
	while ((float)FlamesSpawned < FlameSpawn)
	{
		FlamesSpawned++;
		LHPoint local;
		int     seed;
		if (object->GetPSysFireLocalRndFlamePos(&local, &seed))
		{
			FlameSprites.InsertIntoList(NEW(1949) SpritePos(local, seed));
		}
	}
	float      fadeIn = 1.0f / FIRE_GRAPHIC_FLAME_FADE_IN;
	float      fadeOut = 1.0f / (FIRE_GRAPHIC_FLAME_LIFETIME - FIRE_GRAPHIC_FLAME_FADE_IN);
	SpritePos* next;
	for (SpritePos* sprite = FlameSprites.First; sprite != NULL; sprite = next)
	{
		next = sprite->Next;
		sprite->Age += dt;
		if (sprite->Age > FIRE_GRAPHIC_FLAME_LIFETIME)
		{
			FlameSprites.DeleteFromList(sprite);
			continue;
		}
		sprite->Scale = (fraction + 1.0f) * FIRE_GRAPHIC_FLAME_SCALE * FlameScale;
		float alpha;
		if (sprite->Age < FIRE_GRAPHIC_FLAME_FADE_IN)
		{
			alpha = fadeIn * sprite->Age;
		}
		else
		{
			alpha = 1.0f - (sprite->Age - FIRE_GRAPHIC_FLAME_FADE_IN) * fadeOut;
		}
		if (alpha <= 0.0f)
		{
			alpha = 0.0f;
		}
		else if (!(alpha < 1.0f))
		{
			alpha = 1.0f;
		}
		alpha *= FIRE_GRAPHIC_FLAME_ALPHA;
		if (alpha <= 0.0f)
		{
			alpha = 0.0f;
		}
		else if (!(alpha < FIRE_GRAPHIC_MAX_ALPHA))
		{
			alpha = FIRE_GRAPHIC_MAX_ALPHA;
		}
		sprite->Alpha = (uint8_t)(int)alpha;
	}
}

void FireGraphic::UpdateSteam(FireEffect* fire, float dt)
{
	Object*  object = fire->BurningObject;
	uint32_t turn = GGame::g_game->data.GameTurn;
	if (SteamStartTurn == 0)
	{
		if (fire->Steaming && fire->Temperature > FIRE_GRAPHIC_STEAM_MIN_TEMP &&
		    fire->Temperature > SteamStartTemperature)
		{
			SteamStartTurn = turn;
			SteamSpawned = 0;
			SteamSpawn = 0.0f;
			SteamStartTemperature = fire->Temperature;
			PlaySteamSound();
		}
	}
	else
	{
		if ((double)turn > (double)SteamStartTurn + FIRE_GRAPHIC_PUFF_DURATION)
		{
			SteamStartTurn = 0;
		}
		else
		{
			SteamSpawn += FIRE_GRAPHIC_PUFF_RATE * dt;
			while ((float)SteamSpawned < SteamSpawn)
			{
				SteamSpawned++;
				LHPoint local;
				int     seed;
				if (object->GetPSysFireLocalRndFlamePos(&local, &seed))
				{
					object->GetPSysFireWorldFlamePos(local, seed, &local);
					SpritePos* sprite = NEW(2018) SpritePos(local, seed);
					SteamSprites.InsertIntoList(sprite);
					sprite->BaseScale = DrawScale * FlameScale;
					float x = GRand::LocalFloatRand(2.0f) - 1.0f;
					float z = GRand::LocalFloatRand(2.0f) - 1.0f;
					sprite->Velocity = LHPoint(x * FIRE_GRAPHIC_PUFF_SPREAD, 0.0f, z * FIRE_GRAPHIC_PUFF_SPREAD);
				}
			}
		}
	}
	float      invLifetime = 1.0f / FIRE_GRAPHIC_PUFF_LIFETIME;
	LHPoint    wind = GClimate::GetWindAtPoint(&FlameMatrix.GetPos(), true);
	SpritePos* next;
	for (SpritePos* sprite = SteamSprites.First; sprite != NULL; sprite = next)
	{
		next = sprite->Next;
		sprite->Age += dt;
		if (!(sprite->Age > FIRE_GRAPHIC_PUFF_LIFETIME))
		{
			float t = invLifetime * sprite->Age;
			sprite->Scale =
				((FIRE_GRAPHIC_PUFF_MAX_SCALE - FIRE_GRAPHIC_PUFF_MIN_SCALE) * t + FIRE_GRAPHIC_PUFF_MIN_SCALE) *
				sprite->BaseScale;
			sprite->Alpha = (uint8_t)FloatToInt((0.0f - FIRE_GRAPHIC_STEAM_ALPHA) * t + FIRE_GRAPHIC_STEAM_ALPHA);
			float windX = wind.x * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float windY = wind.y * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float windZ = wind.z * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float accelX = (windX - sprite->Velocity.x) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			float accelY = (windY - sprite->Velocity.y) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			float accelZ = (windZ - sprite->Velocity.z) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			sprite->Velocity.x += accelX;
			sprite->Velocity.y += accelY;
			sprite->Velocity.z += accelZ;
			sprite->Velocity.y += FIRE_GRAPHIC_STEAM_RISE * dt;
			float move = dt * sprite->BaseScale;
			sprite->Position.x += move * sprite->Velocity.x;
			sprite->Position.y += move * sprite->Velocity.y;
			sprite->Position.z += move * sprite->Velocity.z;
		}
		else
		{
			SteamSprites.DeleteFromList(sprite);
		}
	}
}

void FireGraphic::UpdateSmoke(FireEffect* fire, float dt)
{
	Object*  object = fire->BurningObject;
	uint32_t turn = GGame::g_game->data.GameTurn;
	if (SmokeStartTurn == 0)
	{
		if (fire->Smoking)
		{
			SmokeStartTurn = turn;
			SmokeSpawned = 0;
			SmokeSpawn = 0.0f;
			object->GetPSysFireLocalRndFlamePos(&SmokeLocalPos, &SmokeFlameIndex);
		}
	}
	else if ((double)turn > (double)SmokeStartTurn + FIRE_GRAPHIC_PUFF_DURATION)
	{
		SmokeStartTurn = 0;
	}
	else
	{
		SmokeSpawn += FIRE_GRAPHIC_PUFF_RATE * dt;
		while ((float)SmokeSpawned < SmokeSpawn)
		{
			SmokeSpawned++;
			LHPoint world;
			object->GetPSysFireWorldFlamePos(SmokeLocalPos, SmokeFlameIndex, &world);
			SpritePos* sprite = NEW(2094) SpritePos(world, SmokeFlameIndex);
			SmokeSprites.InsertIntoList(sprite);
			sprite->BaseScale = FlameScale * DrawScale;
			float x = GRand::LocalFloatRand(2.0f) - 1.0f;
			float z = GRand::LocalFloatRand(2.0f) - 1.0f;
			sprite->Velocity = LHPoint(x * FIRE_GRAPHIC_PUFF_SPREAD, 0.0f, z * FIRE_GRAPHIC_PUFF_SPREAD);
		}
	}
	float      invLifetime = 1.0f / FIRE_GRAPHIC_PUFF_LIFETIME;
	LHPoint    wind = GClimate::GetWindAtPoint(&FlameMatrix.GetPos(), true);
	SpritePos* next;
	for (SpritePos* sprite = SmokeSprites.First; sprite != NULL; sprite = next)
	{
		next = sprite->Next;
		sprite->Age += dt;
		if (!(sprite->Age > FIRE_GRAPHIC_PUFF_LIFETIME))
		{
			float t = invLifetime * sprite->Age;
			sprite->Scale =
				((FIRE_GRAPHIC_PUFF_MAX_SCALE - FIRE_GRAPHIC_PUFF_MIN_SCALE) * t + FIRE_GRAPHIC_PUFF_MIN_SCALE) *
				sprite->BaseScale;
			sprite->Alpha = (uint8_t)FloatToInt((0.0f - FIRE_GRAPHIC_SMOKE_ALPHA) * t + FIRE_GRAPHIC_SMOKE_ALPHA);
			float windX = wind.x * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float windY = wind.y * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float windZ = wind.z * FIRE_GRAPHIC_PUFF_WIND_SCALE;
			float accelX = (windX - sprite->Velocity.x) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			float accelY = (windY - sprite->Velocity.y) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			float accelZ = (windZ - sprite->Velocity.z) * FIRE_GRAPHIC_PUFF_WIND_RESPONSE * dt;
			sprite->Velocity.x += accelX;
			sprite->Velocity.y += accelY;
			sprite->Velocity.z += accelZ;
			sprite->Velocity.y += FIRE_GRAPHIC_SMOKE_RISE * dt;
			float move = dt * sprite->BaseScale;
			sprite->Position.x += move * sprite->Velocity.x;
			sprite->Position.y += move * sprite->Velocity.y;
			sprite->Position.z += move * sprite->Velocity.z;
		}
		else
		{
			SmokeSprites.DeleteFromList(sprite);
		}
	}
}

int FireGraphic::FireGetOffsetFromAge(float age)
{
	return (int)(fmod(-FIRE_GRAPHIC_ANIMATION_RATE * age, FIRE_GRAPHIC_ANIMATION_FRAMES) +
	             FIRE_GRAPHIC_ANIMATION_FRAMES);
}

int FireGraphic::SteamGetOffsetFromAge(float age)
{
	return (int)fmod(FIRE_GRAPHIC_ANIMATION_RATE * age, FIRE_GRAPHIC_ANIMATION_FRAMES);
}

void FireGraphic::Draw()
{
	DrawFlames();
	DrawSteam();
	DrawSmoke();
}

void FireGraphic::DrawFlames()
{
	if (FlameSprites.Count == 0 || Fire->BurningObject == NULL)
	{
		return;
	}
	LH3DRender::SetMaterial(FlameMaterial, 0);
	float baseAltitude;
	if (IsRock)
	{
		baseAltitude = LH3DIsland::GetAltitude(LH3DMapCoords(FlameMatrix._41, FlameMatrix._43));
	}
	else
	{
		baseAltitude = 0.0f;
	}
	for (SpritePos* sprite = FlameSprites.First; sprite != NULL; sprite = sprite->Next)
	{
		Fire->BurningObject->GetPSysFireWorldFlamePos(sprite->Position, sprite->Seed, &Sprite->pos);
		if (IsRock)
		{
			LH3DMapCoords coords;
			coords.x = (long)(Sprite->pos.x * FIRE_GRAPHIC_ROCK_FIXED_POINT * FIRE_GRAPHIC_ROCK_UNITS);
			coords.z = (long)(Sprite->pos.z * FIRE_GRAPHIC_ROCK_FIXED_POINT * FIRE_GRAPHIC_ROCK_UNITS);
			coords.altitude = 0.0f;
			Sprite->pos.y += LH3DIsland::GetAltitude(coords) - baseAltitude;
		}
		Sprite->Size = sprite->Scale * DrawScale;
		Sprite->OffsetX = 0.0f;
		Sprite->OffsetY = Sprite->Aspect * Sprite->Size * -1.0f;
		Sprite->colour = LH3DColor((sprite->Alpha << 24) | FIRE_GRAPHIC_FLAME_COLOUR);
		Sprite->SetOffset(FireGetOffsetFromAge(sprite->Age));
		Sprite->Draw();
	}
}

void FireGraphic::DrawSteam()
{
	if (SteamSprites.Count == 0)
	{
		return;
	}
	LH3DRender::SetMaterial(SteamMaterial, 0);
	for (SpritePos* sprite = SteamSprites.First; sprite != NULL; sprite = sprite->Next)
	{
		Sprite->pos = sprite->Position;
		Sprite->Size = sprite->Scale;
		Sprite->colour = LH3DColor((sprite->Alpha << 24) | FIRE_GRAPHIC_STEAM_COLOUR);
		Sprite->SetOffset(SteamGetOffsetFromAge(sprite->Age));
		Sprite->Draw();
	}
}

void FireGraphic::DrawSmoke()
{
	if (SmokeSprites.Count == 0)
	{
		return;
	}
	LH3DRender::SetMaterial(SmokeMaterial, 0);
	for (SpritePos* sprite = SmokeSprites.First; sprite != NULL; sprite = sprite->Next)
	{
		Sprite->pos = sprite->Position;
		Sprite->Size = sprite->Scale;
		Sprite->colour = LH3DColor((sprite->Alpha << 24) | FIRE_GRAPHIC_SMOKE_COLOUR);
		Sprite->SetOffset(SteamGetOffsetFromAge(sprite->Age));
		Sprite->Draw();
	}
}

void FireGraphic::AddDrawing()
{
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&FireGraphic::Draw,
	                                  LH3DTech::GetValueForZSorter(FlameMatrix.GetPos()), 0);
}
