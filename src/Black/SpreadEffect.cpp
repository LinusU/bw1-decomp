#include "GameTimeConstants.h"
#include "FireEffect.h"

#include <chlasm/LHSample.h> /* For LH_SAMPLE_G_FIRE_01 */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>   /* For LH3DSprite::Create */
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>  /* For LH3DZSorter::NewZObject */
#include <Lionhead/LHLib/ver5.0/LHWin.h>               /* For NEW */

#include "Audio.h"
#include "Camera.h"          /* For class GCamera */
#include "Climate.h"         /* For GClimate::GetMaxRainingOrSnowing */
#include "ColourConstants.h" /* For White */
#include "Creature.h"        /* For CREATURE_CUT_AREA_SCALE */
#include "Creature3D.h"      /* For class LH3DCreature */
#include "EffectValues.h"    /* For class EffectValues */
#include "FireGraphic.h"     /* For class FireGraphic */
#include "GJBaseUtils.h"     /* For class GJArray */
#include "GJUtils.h"         /* For boundf */
#include "GJVnoise.h"        /* For Noise::VLNoise1To1 */
#include "GJBitmap.h"        /* For class GJBitmap */
#include "GameInfo.h"        /* For GGameInfo::Info */
#include "PSysLightMaps.h"   /* For PSysLightMaps::List */
#include "Game.h"            /* For GGame */
#include "GameOSFile.h"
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
#include "Villager.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) >= 1717 ? (line) + 13 : (line))
#endif

#define BURN_SOUND_COUNT         2
#define FIRE_SPREAD_SPIRAL_STEPS 99999
#define SECONDS_PER_MILLISECOND  0.001f

#define FIRE_ANIMATION_FRAMES        32
#define FIRE_CATCH_UP_TURNS          10
#define FIRE_LIGHT_MAP_WIDTH         6
#define FIRE_MIN_LIGHT_MAP_RADIUS    2.0f
#define FIRE_GLOW_START_FRACTION     0.8f
#define FIRE_LIGHT_INTENSITY         0.6f
#define FIRE_LARGE_OBJECT_SIZE       3.0f
#define FIRE_LARGE_OBJECT_MAX_FLAMES 7
#define FIRE_SMALL_OBJECT_MAX_FLAMES 2
#define FIRE_FLICKER_PHASE_MASK      0xffff

// BW1W120 0099961c BW1M119 01612ed4
const float HeatValueScale = 100.0f;
// BW1W120 00999620 BW1M119 01612e6c
const float TemperatureScale = 1.0f;
// BW1W120 00999624 BW1M119 01612eac
const float TemperatureChangeRate = 0.1f;
// BW1W120 00999628 BW1M119 01612ee0
const float FireSizeScale = 1.25f;
// BW1W120 00999630 BW1M119 01612eac
const float FireDamageScale = 0.1f;
// BW1W120 00999634 BW1M119 01612ecc
const float MinCombustionTemperature = 40.0f;
// BW1W120 00999638 BW1M119 01612eb0
const float MinSteamTemperature = 75.0f;
// BW1W120 0099963c BW1M119 01612ed4
const float MaxReactionTemperature = 100.0f;
// BW1W120 00999640 BW1M119 01612ec8
const float SpecularTemperatureScale = 0.001f;
// BW1W120 00999644 BW1M119 01612ec4
const float FireFlickerRate = 0.6f;
// BW1W120 00999648 BW1M119 01612e7c
const float SpecularFlickerAmount = 0.2f;
// BW1W120 0099964c BW1M119 01612e7c
const float LightFlickerAmount = 0.2f;
// BW1W120 00999650 BW1M119 01612f04
const float CharingDecrease = 0.02f;
// BW1W120 00999654 BW1M119 01612efc
const float CharingIncrease = 0.04f;
// BW1W120 00999658 BW1M119 01612ec4
const float CharingLifeThreshold = 0.6f;
// BW1W120 00999660 BW1M119 01612e6c
const float FlameFadeInTime = 1.0f;
// BW1W120 00999664 BW1M119 01612eb4
const float FlameLifetime = 4.3f;
// BW1W120 00999668 BW1M119 01612e94
const float FlameFrameRate = -25.0f;
// BW1W120 0099966c BW1M119 01612e90
const float SteamFrameRate = 25.0f;
// BW1W120 00999670 BW1M119 01612ea0
const float SteamEmissionRate = 4.0f;
// BW1W120 00999674 BW1M119 01612e84
const float WindScale = 0.5f;
// BW1W120 00999678 BW1M119 01612eac
const float WindDrag = 0.1f;
// BW1W120 0099967c BW1M119 01612e6c
const float SteamRise = 1.0f;
// BW1W120 00999680 BW1M119 01612e78
const float SteamLifetime = 3.0f;
// BW1W120 00999684 BW1M119 016d464c
const float SteamStartSize = 0.2f;
// BW1W120 00999688 BW1M119 016d4650
const float SteamEndSize = 2.6f;
// BW1W120 0099968c BW1M119 016d4658
const float SteamEndAlpha = 0.0f;
// BW1W120 00999690 BW1M119 016d4654
const float SteamStartAlpha = 100.0f;
// BW1W120 00999694 BW1M119 01612e9c
const float SteamDuration = 30.0f;
// BW1W120 00999698 BW1M119 01612e6c
const float InitialVelocityScale = 1.0f;
// BW1W120 009996bc BW1M119 01612e84
const float LargeObjectFlameScale = 0.5f;
// BW1W120 009996c0 BW1M119 01612e84
const float SmallObjectFlameScale = 0.5f;
// BW1W120 009996c4 BW1M119 01612e80
const float ComplexObjectFlameScale = 0.3f;
// BW1W120 009996c8 BW1M119 01612e80
const float CitadelPartFlameScale = 0.3f;
// BW1W120 009996cc BW1M119 01612e7c
const float TreeFlameScale = 0.2f;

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

// BW1W120 00da09c8 BW1M119 01a6ac4c
static TBurnSounds BurnSounds;

// BW1W120 00da09c0 BW1M119 01612f00
static float OneOverCharingLifeThreshold = 1.0f / CharingLifeThreshold;

// BW1W120 00da0980 BW1M119 01a6ac00
static EffectValues BurnValues(EFFECT_TYPE_BURN, 100.0f, NULL, 1.0f, NULL);

// BW1W120 00da09e4 BW1M119 01a6abfd
static uint8_t CurrentProcessSlot = 0;
// BW1W120 00da09e5 BW1M119 01a6abfc
static uint8_t NextProcessSlot = 0;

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
#ifdef VERSION_BW1WCI
			life = BurningObject->ReduceLifeDueToBurning(damage, Player);
#else
			BurningObject->ReduceLifeDueToBurning(damage, Player);
#endif
			if (BurningObject == NULL)
			{
				return;
			}
#ifdef VERSION_BW1WCI
			if (!BurningObject->IsAvailable() || life <= 0.0f)
#else
			if (!BurningObject->IsAvailable() || BurningObject->GetLife() <= 0.0f)
#endif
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
#ifdef VERSION_BW1WCI
		if (life <= 0.0f)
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
#endif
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

float FireEffect::GetFireFraction()
{
	float ceiling = GetObjectCombustionCeiling();
	float range = ceiling - GetObjectCombustionTemperature() * FIRE_GLOW_START_FRACTION;
	float fraction = (Temperature - GetObjectCombustionTemperature() * FIRE_GLOW_START_FRACTION) / range;
	fraction = min(fraction, BurningObject->GetLife() * 2.0f);
	return boundf(0.0f, fraction, 1.0f);
}

uint32_t FireEffect::GetFireEffectSpecularColor()
{
	float intensity = Temperature * SpecularTemperatureScale;
	float phase = (GGame::g_game->GetGameTurn() + GGame::g_game->TurnFraction) * FireFlickerRate +
	              (int)((uint32_t)this & FIRE_FLICKER_PHASE_MASK);
	intensity *= Noise::VLNoise1To1(phase) * SpecularFlickerAmount + 1.0f;
	intensity = boundf(0.0f, intensity, 1.0f);
	return LH3D_SCALE_COLOR(FIRE_SPECULAR_COLOR, (uint8_t)(intensity * (1.0f - Charing) * 255.0f));
}

uint32_t FireEffect::GetFireEffectCharingColor()
{
	return LH3D_BLEND_COLOR(LH3D_COLOR_WHITE, FIRE_CHARING_COLOR, (uint8_t)(Charing * 255.0f));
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
	if (fabsf(change) > fabsf(max_change))
	{
		change = max_change;
	}
	Temperature += change;
}

void FireEffect::ApplyEffectToFireEffectIfNecessary(Object* object, EffectValues& values)
{
	object = (Object*)object->GetActualObjectToEffect(values.GetCausedPlayer(), true);
	if (object == NULL)
	{
		return;
	}
	float temperature = ConvertToTemperature(values);
	if (temperature == 0.0f)
	{
		return;
	}
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL && temperature > 0.0f)
	{
		GameThing* source = values.AppliedBy;
		fire = Create(object, values.GetPlayer(), source);
	}
	if (fire == NULL)
	{
		return;
	}
	float difference = fire->GetObjectMapTemperature() + temperature - fire->GetObjectTemperature();
	float heat = ConvertTempDiffToHeatValue(difference);
	fire->AddHeat(heat, difference);
	if (object->IsVillager(NULL) && ((Villager*)object)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
	{
		((Villager*)object)->SetupOnFire(NULL);
	}
}

#ifdef VERSION_BW1WCI
void FireEffect::RemoveFiresInRadius(LHPoint pos, float radius)
{
	FOREACH_LH_LIST_HEAD_SAFE(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		Object* object = fire->GetObjectA();
		if (object != NULL && GUtils::GetDistance(pos, object->Pos.Get3DPoint()) < radius)
		{
			fire->ToBeDeleted(false);
		}
	}
}
#endif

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
		GameThing* source = fire->Source;
		copy = Create(to, fire->GetPlayer(), source);
	}
	if (copy == NULL)
	{
		return;
	}
	fire->AddToMyFireGroup(copy);
	copy->Temperature = copy->PreviousTemperature = max(fire->Temperature, copy->Temperature);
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

void FireEffect::AddFireman(Villager* villager)
{
	GetFirstCaused()->Firemen.Add(villager);
}

void FireEffect::RemoveFireman(Villager* villager)
{
	GetFirstCaused()->Firemen.Remove(villager);
}

bool32_t FireEffect::IsHeadOfGroup()
{
	return GetFirstCaused() == this;
}

void FireEffect::StartedMoving(bool32_t in_magic_hand)
{
	RemoveFromFireGroup();
	if (FireReaction != NULL)
	{
		FireReaction = NULL;
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
	}
	if (in_magic_hand)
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
	if (GameThing::Save(file))
	{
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
		file.WriteSafe(FireFlags);
		file.WritePtr(NextCaused);
		file.WritePtr(FirstCaused);
		if (file.WriteSafe(Firemen))
		{
			file.WriteSafe(CurrentProcessSlot);
			file.WriteSafe(NextProcessSlot);
		}
		return true;
	}
	return false;
}

bool32_t FireEffect::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Charing);
		file.ReadSafe(CurrentProcessSlot);
		file.ReadSafe(ProcessSlot);
		file.ReadSafe(NextProcessSlot);
		file.ReadIt(Temperature);
		file.ReadIt(PreviousTemperature);
		file.ReadPtr((GameThing**)&BurningObject);
		file.ReadPtr(&Source);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&FireReaction);
		file.ReadSafe(FireFlags);
		file.ReadPtr((GameThing**)&NextCaused);
		file.ReadPtr((GameThing**)&FirstCaused);
		if (file.ReadSafe(Firemen))
		{
			file.ReadSafe(CurrentProcessSlot);
			file.ReadSafe(NextProcessSlot);
		}
		return true;
	}
	return false;
}

void FireEffect::ResolveLoad()
{
	CreateSprites();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

// BW1W120 00da0960 BW1M119 01a6abc0
GJBitmap FireGraphic::LightMapBitmap;

// BW1W120 00da09e8 BW1M119 01a6abf8
LH3DSprite* FireGraphic::FireSprite = NULL;
// BW1W120 00da09ec BW1M119 01a6abf4
LH3DMaterial* FireGraphic::FlameMaterial = NULL;
// BW1W120 00da09f0 BW1M119 01a6abf0
LH3DMaterial* FireGraphic::SteamMaterial = NULL;
// BW1W120 00da09f4 BW1M119 01a6abec
LH3DMaterial* FireGraphic::SmokeMaterial = NULL;

FireGraphic* FireGraphic::Create(FireEffect* fire)
{
	if (fire != NULL && fire->BurningObject != NULL && fire->BurningObject->Game3dObject != NULL)
	{
		return NEW(1717) FireGraphic(fire);
	}
	return NULL;
}

FireGraphic::FireGraphic(FireEffect* fire) : Fire(fire)
{
	SetToZero();
	Object* object = fire->BurningObject;
	MorphWithLand = object->Game3dObject->IsMorphWithLand() == true;
	bool drawFlames = FlamesDrawn;
	bool drawSmoke = SmokeDrawn;
	bool drawSteam = SteamDrawn;
	bool drawLight = LightDrawn;
	object->GetFireGPHXDrawn(&drawFlames, &drawSmoke, &drawSteam, &drawLight);
	FlamesDrawn = drawFlames;
	SmokeDrawn = drawSmoke;
	SteamDrawn = drawSteam;
	LightDrawn = drawLight;
	MaxFlames = object->GetPSysFireMaxFlames();
	FlameScale = object->GetPSysFireLocalFlameScale();
	if (LightMapBitmap.Data == NULL)
	{
		LightMapBitmap.LoadBitmapFromFile(FIRE_LIGHT_MAP_PATH, FIRE_LIGHT_MAP_WIDTH, GJ_BITMAP_RGB_DEPTH, 1, 1);
	}
	if ((object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_FIXED) &&
	    object->Get2DRadius() > FIRE_MIN_LIGHT_MAP_RADIUS)
	{
		LightMap.Bitmap = &LightMapBitmap;
	}
	if (FireSprite == NULL)
	{
		FireSprite = LH3DSprite::Create(1, false);
		FireSprite->SetShapeOnly(1.0f, 2.0f);
	}
	if (FlameMaterial == NULL)
	{
		FlameMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                               GJUtils::CreateSharedTexture(FIRE_FLAME_TEXTURE_PATH));
	}
	if (SteamMaterial == NULL)
	{
		SteamMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                               GJUtils::CreateSharedTexture(FIRE_STEAM_SMOKE_TEXTURE_PATH));
	}
	if (SmokeMaterial == NULL)
	{
		SmokeMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                           GJUtils::CreateSharedTexture(FIRE_STEAM_SMOKE_TEXTURE_PATH));
	}
}

FireGraphic::~FireGraphic()
{
	Flames.DeleteAll();
	Steam.DeleteAll();
	Smoke.DeleteAll();
}

void FireGraphic::SetToZero()
{
	FlamesToEmit = 0.0f;
	FlamesEmitted = 0;
	SteamToEmit = 0.0f;
	SteamEmitted = 0;
	SteamStartTurn = 0;
	SteamStartTemperature = 0.0f;
	SmokeToEmit = 0.0f;
	SmokeEmitted = 0;
	SmokeStartTurn = 0;
	SmokePos = LHPoint(0.0f, 0.0f, 0.0f);
	MaxFlames = 0;
	FlameScale = 1.0f;
	Scale = 1.0f;
	ExplosionStarted = false;
	LastUpdateTurn = FIRE_GRAPHIC_NEVER_UPDATED;
	LastFireFraction = 0.0f;
	MorphWithLand = false;
	FlamesDrawn = true;
	SmokeDrawn = true;
	SteamDrawn = true;
	LightDrawn = true;
}

void FireGraphic::PlaySteamSound()
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = LH_SAMPLE_G_STEAM_01;
	options.AttachedObject = this;
	options.Positional = true;
	options.XPos = Matrix.GetPos().x;
	options.YPos = Matrix.GetPos().y;
	options.ZPos = Matrix.GetPos().z;
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

void FireGraphic::Update(FireEffect* fire, float dt)
{
	float fireFraction = fire->GetFireFraction();
	if (fire->BurningObject != NULL)
	{
		fire->BurningObject->GetPSysFireFlameMatrix(&Matrix);
		Scale = 1.0f;
	}
	if (LastUpdateTurn != FIRE_GRAPHIC_NEVER_UPDATED &&
	    GGame::g_game->GetGameTurn() - LastUpdateTurn > FIRE_CATCH_UP_TURNS && fireFraction != LastFireFraction)
	{
		float catchUp =
			(float)((LastUpdateTurn - GGame::g_game->GetGameTurn()) * GGameInfo::Info.MillisecondsPerGameTurn);
		dt += min(catchUp, FlameLifetime);
	}
	if (FlamesDrawn)
	{
		UpdateFlames(fire, dt);
	}
	if (SteamDrawn)
	{
		UpdateSteam(fire, dt);
	}
	if (SmokeDrawn)
	{
		UpdateSmoke(fire, dt);
	}
	if (LightDrawn && LightMap.Bitmap != NULL && LightMap.Bitmap->Data != NULL)
	{
		if (LightMap.Bitmap->Depth != GJ_BITMAP_RGB_DEPTH && LightMap.Bitmap->Depth != GJ_BITMAP_GREY_DEPTH)
		{
			return;
		}
		float intensity = fire->GetFireFraction() * FIRE_LIGHT_INTENSITY;
		float phase = (GGame::g_game->GetGameTurn() + GGame::g_game->TurnFraction) * FireFlickerRate +
		              (int)((uint32_t)this & FIRE_FLICKER_PHASE_MASK);
		float flicker = Noise::VLNoise1To1(phase) * LightFlickerAmount + 1.0f;
		intensity = (flicker * intensity) * (1.0f - fire->Charing);
		intensity = boundf(0.0f, intensity, 1.0f);
		if (intensity > 0.0f)
		{
			LightMap.Intensity = intensity;
			LightMap.Position = Matrix.GetPos();
			PSysLightMaps::List.Maps.PushBack(&LightMap);
		}
	}
	LastUpdateTurn = GGame::g_game->GetGameTurn();
	LastFireFraction = fireFraction;
}

void FireGraphic::UpdateFlames(FireEffect* fire, float dt)
{
	Object* object = fire->BurningObject;
	float   fraction = fire->GetFireFraction();
	if (fraction != 0.0f)
	{
		FlamesToEmit += MaxFlames / FlameLifetime * fraction * dt;
		if (fire->Exploding && !ExplosionStarted)
		{
			ExplosionStarted = true;
			FlamesToEmit += MaxFlames;
		}
		if (fire->Ignited)
		{
			FlamesToEmit += (MaxFlames + 1) / 2;
		}
	}
	while (FlamesEmitted < FlamesToEmit)
	{
		FlamesEmitted++;
		LHPoint pos;
		int     boneIndex;
		if (object->GetPSysFireLocalRndFlamePos(&pos, &boneIndex))
		{
			Flames.InsertIntoList(NEW(1949) SpritePos(pos, boneIndex));
		}
	}
	float                                 fadeIn = 1.0f / FlameFadeInTime;
	float                                 fadeOut = 1.0f / (FlameLifetime - FlameFadeInTime);
	GJDoubleLinkList<SpritePos>::Iterator sprite(Flames.Head());
	while (!sprite.IsFinished())
	{
		GJDoubleLinkList<SpritePos>::Iterator next = sprite.GetNext();
		sprite->Age += dt;
		if (sprite->Age > FlameLifetime)
		{
			Flames.DeleteFromList(sprite.GetRef());
		}
		else
		{
			float size = (fraction + 1.0f) * 0.5f;
			sprite->Size = size * FlameScale;
			float alpha =
				sprite->Age < FlameFadeInTime ? sprite->Age * fadeIn : 1.0f - (sprite->Age - FlameFadeInTime) * fadeOut;
			alpha = boundf(0.0f, alpha, 1.0f);
			sprite->Alpha = (uint8_t)boundf(0.0f, alpha * FIRE_FLAME_MAX_ALPHA, 255.0f);
		}
		sprite = next;
	}
}

void FireGraphic::UpdateSteam(FireEffect* fire, float dt)
{
	Object* object = fire->BurningObject;
	if (SteamStartTurn == 0 && fire->Steaming && fire->Temperature > MinSteamTemperature &&
	    fire->Temperature > SteamStartTemperature)
	{
		SteamStartTurn = GGame::g_game->GetGameTurn();
		SteamEmitted = 0;
		SteamToEmit = 0.0f;
		SteamStartTemperature = fire->Temperature;
		PlaySteamSound();
	}
	else if (SteamStartTurn != 0)
	{
		if (GGame::g_game->GetGameTurn() > SteamStartTurn + SteamDuration)
		{
			SteamStartTurn = 0;
		}
		else
		{
			SteamToEmit += SteamEmissionRate * dt;
			while (SteamToEmit > SteamEmitted)
			{
				SteamEmitted++;
				LHPoint pos;
				int     boneIndex;
				if (!object->GetPSysFireLocalRndFlamePos(&pos, &boneIndex))
				{
					continue;
				}
				object->GetPSysFireWorldFlamePos(pos, boneIndex, &pos);
				SpritePos* sprite = NEW(2018) SpritePos(pos, boneIndex);
				Steam.InsertIntoList(sprite);
				float scale = FlameScale * Scale;
				sprite->Scale = scale;
				sprite->Velocity =
					LHPoint(GRand::LocalFloatRand(2.0f) - 1.0f, 0.0f, GRand::LocalFloatRand(2.0f) - 1.0f) *
					InitialVelocityScale;
			}
		}
	}
	float                                 invLifetime = 1.0f / SteamLifetime;
	LHPoint                               wind = GClimate::GetWindAtPoint(&Matrix.GetPos(), true);
	GJDoubleLinkList<SpritePos>::Iterator it(Steam.Head());
	while (!it.IsFinished())
	{
		GJDoubleLinkList<SpritePos>::Iterator next = it.GetNext();
		it->Age += dt;
		if (it->Age > SteamLifetime)
		{
			Steam.DeleteFromList(it.GetRef());
		}
		else
		{
			float fraction = it->Age * invLifetime;
			it->Size = GJUtils::Linterp(SteamStartSize, SteamEndSize, fraction) * it->Scale;
			it->Alpha = FloatToInt(GJUtils::Linterp(SteamStartAlpha, SteamEndAlpha, fraction));
			it->Velocity += (wind * WindScale - it->Velocity) * WindDrag * dt;
			it->Velocity.y += SteamRise * dt;
			it->Pos += it->Velocity * (dt * it->Scale);
		}
		it = next;
	}
}

long FireGraphic::FireGetOffsetFromAge(float age)
{
	return (long)((float)fmod(FlameFrameRate * age, FIRE_ANIMATION_FRAMES) + (float)FIRE_ANIMATION_FRAMES);
}

long FireGraphic::SteamGetOffsetFromAge(float age)
{
	return (long)fmod(SteamFrameRate * age, FIRE_ANIMATION_FRAMES);
}

void FireGraphic::Draw()
{
	DrawFlames();
	DrawSteam();
	DrawSmoke();
}

void FireGraphic::DrawFlames()
{
	if (Flames.GetCount() == 0 || Fire->BurningObject == NULL)
	{
		return;
	}
	LH3DRender::SetMaterial(FlameMaterial, 0);
	float altitude = MorphWithLand ? LH3DIsland::GetAltitude(Matrix.GetPos()) : 0.0f;
	for (GJDoubleLinkList<SpritePos>::Iterator it(Flames.Head()); !it.IsFinished(); it++)
	{
		Fire->BurningObject->GetPSysFireWorldFlamePos(it->Pos, it->BoneIndex, &FireSprite->pos);
		if (MorphWithLand)
		{
			FireSprite->pos.y += LH3DIsland::GetAltitude(FireSprite->pos) - altitude;
		}
		float size = it->Size;
		FireSprite->Size = size * Scale;
		LH3DSprite* sprite = FireSprite;
		sprite->OffsetX = 0.0f;
		sprite->OffsetY = -1.0f * sprite->Aspect * sprite->Size;
		FireSprite->colour = LH3DColor(FIRE_FLAME_RGB | (it->Alpha << 24));
		FireSprite->SetOffset(FireGetOffsetFromAge(it->Age));
		FireSprite->Draw();
	}
}

void FireGraphic::DrawSteam()
{
	if (Steam.GetCount() == 0)
	{
		return;
	}
	LH3DRender::SetMaterial(SteamMaterial, 0);
	for (GJDoubleLinkList<SpritePos>::Iterator it(Steam.Head()); !it.IsFinished(); it++)
	{
		FireSprite->pos = it->Pos;
		float size = it->Size;
		FireSprite->Size = size;
		FireSprite->colour = LH3DColor(LH3D_COLOR_RGB_MASK | (it->Alpha << 24));
		FireSprite->SetOffset(SteamGetOffsetFromAge(it->Age));
		FireSprite->Draw();
	}
}

void FireGraphic::DrawSmoke()
{
	if (Smoke.GetCount() == 0)
	{
		return;
	}
	LH3DRender::SetMaterial(SmokeMaterial, 0);
	for (GJDoubleLinkList<SpritePos>::Iterator it(Smoke.Head()); !it.IsFinished(); it++)
	{
		FireSprite->pos = it->Pos;
		float size = it->Size;
		FireSprite->Size = size;
		FireSprite->colour = LH3DColor(FIRE_SMOKE_RGB | (it->Alpha << 24));
		FireSprite->SetOffset(SteamGetOffsetFromAge(it->Age));
		FireSprite->Draw();
	}
}

void FireGraphic::AddDrawing()
{
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&FireGraphic::Draw,
	                                  LH3DTech::GetValueForZSorter(Matrix.GetPos()), 0);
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
	if (Game3dObject == NULL)
	{
		*world_pos = pos;
		return false;
	}
	if (Game3dObject->IsComplex())
	{
		if (Game3dObject->GetMesh() == NULL)
		{
			return false;
		}
		LH3DComplexObject* complex = (LH3DComplexObject*)Game3dObject;
		if (complex != NULL && complex->BoneMatrices != NULL)
		{
			LHPoint bonePos = complex->BoneMatrices[bone_index].GetPos();
			*world_pos = bonePos;
			return true;
		}
		return false;
	}
	else
	{
		Game3dObject->matrix.TransformPoint(*world_pos, pos);
		return true;
	}
}

bool Object::GetPSysFireLocalRndFlamePos(LHPoint* point, int* bone_index)
{
	if (Game3dObject == NULL)
	{
		*bone_index = 0;
		return false;
	}
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh == NULL)
	{
		return false;
	}
	if (Game3dObject->IsAnimated())
	{
		LHMatrix identity;
		identity.SetIdentity();
		LH3DAnim::SetTransform(LH3DMesh::GetListMatrix(), mesh, identity);
		int boneCount = mesh->flags & LH3D_MESH_FLAGS_BONE_COUNT_MASK;
		*bone_index = GRand::LocalRand(boneCount);
		LHMatrix bone = LH3DMesh::GetListMatrix()[*bone_index];
		*point = bone.GetPos();
		return true;
	}
	else if (Game3dObject->IsComplex())
	{
		LH3DComplexObject* complex = (LH3DComplexObject*)Game3dObject;
		if (complex != NULL)
		{
			LHMatrix* matrices = complex->BoneMatrices;
			if (matrices != NULL)
			{
				*bone_index = GRand::LocalRand(mesh->flags & LH3D_MESH_FLAGS_BONE_COUNT_MASK);
				LHMatrix bone = matrices[*bone_index];
				*point = bone.GetPos();
				return true;
			}
		}
		return false;
	}
	else
	{
		GJUtils::GetRandomLocalSurfacePos(mesh, point, NULL);
		if (IsAnyKindOfTree())
		{
			*point *= 0.5f;
		}
		return true;
	}
}

float Object::GetPSysFireLocalFlameScale()
{
	if (Game3dObject == NULL)
	{
		return 0.0f;
	}
	float radius = Get2DRadius();
	float height = GetHeight();
	float size = max(radius, height);
	float scale;
	if (IsAnyKindOfTree())
	{
		scale = TreeFlameScale;
	}
	else if (Game3dObject->IsComplex())
	{
		scale = ComplexObjectFlameScale;
	}
	else if (IsCitadelPart())
	{
		scale = CitadelPartFlameScale;
	}
	else if (size < FIRE_LARGE_OBJECT_SIZE)
	{
		scale = SmallObjectFlameScale;
	}
	else
	{
		scale = LargeObjectFlameScale;
	}
	return GetHeight() * scale;
}

uint32_t Object::GetPSysFireMaxFlames()
{
	if (Game3dObject == NULL)
	{
		return 0;
	}
	float radius = Get2DRadius();
	float height = GetHeight();
	float size = max(radius, height);
	if (IsAnyKindOfTree())
	{
		return FIRE_SMALL_OBJECT_MAX_FLAMES;
	}
	return size < FIRE_LARGE_OBJECT_SIZE ? FIRE_SMALL_OBJECT_MAX_FLAMES : FIRE_LARGE_OBJECT_MAX_FLAMES;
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
