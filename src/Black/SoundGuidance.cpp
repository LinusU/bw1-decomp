#include "GameTimeConstants.h"
#include "SoundGuidance.h"

#include "ColourConstants.h" /* For White */
#include "Animal.h"
#include "DeadTree.h"
#include "GameThing.h"
#include "Game.h"
#include "GJUtils.h"
#include "Pot.h"
#include "Tree.h"
#include "CreatureInfo.h"
#include "HelpSpritesGuidance.h"
#include "SpellSeedInfo.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For class LH_SamplePlayOptions */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <math.h>
#include <vector>
#include <time.h>
#include "Audio.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "Global.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "Rand.h"
#include "StoragePit.h"
#include "Town.h"
#include "Villager.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "Spell.h"
#include "SpellSeed.h"
#include "Belief.h"
#include "EffectValues.h"
#include "WorshipSite.h"

// BW1W120 00980188 BW1M119 01699580
extern const float DestroyBuildingGuidanceFraction = 0.4f;

// BW1W120 00d99bd8
GHelpSpritesGuidance GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LAST];

extern bool32_t CreatureInTemple;

// BW1W120 00980190
static const struct
{
	int RepeatDelay;
	int field_0x4;
	int field_0x8;
} OneOffGuidanceInfos[33] = {
	{50, 1, 0},    {25, 1, 0},    {40, 1, 1},   {50, 1, 0},   {0, 0, 1},    {30, 1, 1},   {0, 1, 1},
	{0, 1, 1},     {100, 1, 1},   {1000, 2, 0}, {1500, 2, 0}, {2000, 3, 0}, {1000, 2, 0}, {1000, 3, 1},
	{2500, 3, 0},  {2500, 3, 0},  {1000, 4, 0}, {2500, 2, 0}, {3000, 3, 0}, {1000, 2, 0}, {1000, 2, 0},
	{200, 1, 1},   {1000, 2, 0},  {1000, 2, 0}, {500, 2, 0},  {5000, 2, 1}, {5000, 2, 1}, {600, 1, 0},
	{10000, 2, 0}, {10000, 2, 0}, {1000, 3, 1}, {0, 0, 1},    {0, 0, 1},
};

#define HEART_BEAT_DEBUG_CATEGORY 4

// The heart beat value is recomputed every this many game turns.
static const uint32_t HEART_BEAT_UPDATE_INTERVAL = 10;

// Keeps the ratios of smoothed to current values finite.
static const float HEART_BEAT_RATIO_EPSILON = 0.001f;

static const float HEART_BEAT_SMOOTHING = 0.1f;

// A creature this close to one of the player's towns raises the heart beat.
static const float HEART_BEAT_CREATURE_NEAR_DISTANCE = 100.0f;

static const float HEART_BEAT_CREATURE_FAR_DISTANCE = 400.0f;

// Beats per second for a pulse value of zero and the extra for each unit of it.
static const float         HEART_BEAT_PITCH_BASE = 30.0f;

static const float         HEART_BEAT_PITCH_RANGE = 70.0f;

static const float         HEART_BEAT_PITCH_SMOOTHING = 0.1f;

static const float         HEART_BEAT_PITCH_PER_FREQUENCY = 100.0f * 0.4f;

static const float         HEART_BEAT_PHASE_PER_PITCH = 0.025f;

static const float         MILLISECONDS_PER_SECOND = 1000.0f;

static const float         HEART_BEAT_SOUND_RANGE = 500.0f;

static const unsigned long HEART_BEAT_SAMPLE = 0x2d;

static const unsigned long HEART_BEAT_VOLUME = 0x7f;

static const unsigned long HEART_BEAT_PAN = 0x5a;

// The guidance sound that every help sprites message waits on, and the one for villagers that are being killed.
#define GUIDANCE_SFX_TYPE_HELP_SPRITES   ((GGuidance::GUIDANCE_SFX_TYPE)8)
#define GUIDANCE_SFX_TYPE_KILLING_PEOPLE ((GGuidance::GUIDANCE_SFX_TYPE)0x18)
#define GUIDANCE_SFX_TYPE_SPOKEN_ONLY    ((GGuidance::GUIDANCE_SFX_TYPE)0x1f)
#define HELP_SET_CATEGORY_HELP_SPRITES   HELP_SET_CATEGORY_8
#define GUIDANCE_SFX_TYPE_COUNT          0x21
#define HELP_SPRITES_SAMPLE_COUNT        0x22

// Whether it is time for the help sprites to say something of this kind.
// BW1W120 0071aff0 BW1M119 inlined
static bool32_t HelpSpritesPlayNow(GGuidance& guidance, GGuidance::GUIDANCE_SFX_TYPE type)
{
	return guidance.PlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES) && guidance.PlayNow(type);
}

// The help sprites only warn about a shortage of a resource when the player is this close to the town.
#define HELP_SPRITES_RESOURCE_WARNING_DISTANCE 300.0f
#define GUIDANCE_SFX_TYPE_LOW_ON_FOOD          ((GGuidance::GUIDANCE_SFX_TYPE)0xe)
#define GUIDANCE_SFX_TYPE_LOW_ON_WOOD          ((GGuidance::GUIDANCE_SFX_TYPE)0xf)

static bool32_t TownNeedsHelpSpritesResourceWarning(GGuidance& guidance, Town& town, GGuidance::GUIDANCE_SFX_TYPE type)
{
	if (!HelpSpritesPlayNow(guidance, type) || town.stats.NumMales + town.stats.NumFemales == 0)
	{
		return false;
	}
	StoragePit* pit = town.GetStoragePit();
	if (pit == NULL || !pit->IsFunctional())
	{
		return false;
	}
	return town.Pos.GetDistance(GGame::g_game->MyInterface()->interface_collide.pos) <
	       HELP_SPRITES_RESOURCE_WARNING_DISTANCE;
}

struct OneOffGuidanceSaying
{
	uint32_t Text;
	float    Probability;
};

static const OneOffGuidanceSaying OneOffGuidanceSayings[] = {
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_05, 0.02f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_14, 0.0002f}, //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_15, 0.01f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_18, 0.01f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_22, 0.05f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_23, 0.1f},    //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_25, 0.025f},  //
};

#define GUIDANCE_SFX_TYPE_ONE_OFF ((GGuidance::GUIDANCE_SFX_TYPE)0x20)

// The guidance sound for the help sprites noticing the player attack somebody else's town.
#define GUIDANCE_SFX_TYPE_ATTACKING_TOWN ((GGuidance::GUIDANCE_SFX_TYPE)0xd)

// How much of the smoothed alignment change survives each game turn.
static const float ALIGNMENT_CHANGE_SMOOTHING = 0.95f;

// How many times the player's maximum alignment change per turn the smoothed change must exceed to be noticed.
static const float ALIGNMENT_CHANGE_NOTICE_MULTIPLE = 2.0f;

// How far from neutral the alignment must be for the help sprites to comment on it growing further.
static const float ALIGNMENT_STRENGTHENING_NOTICE_THRESHOLD = 0.75f;

// How far from neutral the alignment must be for the help sprites to comment on it being worked against.
static const float ALIGNMENT_WEAKENING_NOTICE_THRESHOLD = 0.4f;

#define GUIDANCE_SFX_TYPE_GOOD_BEING_EVIL ((GGuidance::GUIDANCE_SFX_TYPE)0x19)
#define GUIDANCE_SFX_TYPE_EVIL_BEING_GOOD ((GGuidance::GUIDANCE_SFX_TYPE)0x1a)
#define GUIDANCE_SFX_TYPE_VERY_GOOD       ((GGuidance::GUIDANCE_SFX_TYPE)0x1c)
#define GUIDANCE_SFX_TYPE_VERY_EVIL       ((GGuidance::GUIDANCE_SFX_TYPE)0x1d)
#define MOON_PHASE_GUIDANCE_RETRY_DELAY     600000
#define MOON_PHASE_GUIDANCE_FULL_MOON_RANGE 0.15
#define MOON_PHASE_GUIDANCE_DELAY_SCALE     12000.0f
#define MOON_PHASE_GUIDANCE_MOON_ROT_OFFSET 3.14159265f
#define LATE_NIGHT_FIRST_HOUR               23
#define LATE_NIGHT_LAST_HOUR                5
#define LATE_NIGHT_EVENING_FIRST_HOUR       20
#define LATE_NIGHT_EVENING_FIRST_MINUTE     45
#define LATE_NIGHT_EVENING_LAST_HOUR        21

// BW1W120 00c221d0
static long MoonPhaseCheckDelay = 1;

// BW1W120 0072e3b0
static bool32_t IsLateNightByClock()
{
	time_t now;
	time(&now);
	struct tm* local = localtime(&now);
	if (local->tm_hour >= LATE_NIGHT_FIRST_HOUR || local->tm_hour <= LATE_NIGHT_LAST_HOUR)
	{
		return true;
	}
	if (local->tm_hour >= LATE_NIGHT_EVENING_FIRST_HOUR && local->tm_min >= LATE_NIGHT_EVENING_FIRST_MINUTE &&
	    local->tm_hour < LATE_NIGHT_EVENING_LAST_HOUR)
	{
		return true;
	}
	return false;
}

#define TOWN_DESIRE_SFX_MIN_STRENGTH 0.3f
#define TOWN_DESIRE_SFX_RANDOM_SCALE 0.5f
#define TOWN_DESIRE_SFX_RANGE_SCALE  200.0f
#define TOWN_DESIRE_SFX_VOLUME       0x7f
#define TOWN_DESIRE_SFX_PITCH        0x64
#define TOWN_DESIRE_SFX_PAN          0x5a
#define PLAY_NOW_REPEAT_DELAY_SPREAD 5
#define PLAY_NOW_FIRST_LAND          1

// BW1W120 0071aee0
static uint32_t GetRandomRepeatDelay(GGuidance::GUIDANCE_SFX_TYPE type)
{
	float random = GRand::LocalFloatRand(1.0f);
	float random_cubed = random * random * random;
	long  delay = OneOffGuidanceInfos[type].RepeatDelay;
	return delay + GRand::LocalRand((long)((1.0f - random_cubed) * (delay * PLAY_NOW_REPEAT_DELAY_SPREAD)));
}

// How close, in map units, the hand of another player has to be to where this player is looking, to be noticed.
#define PLAYER_WATCHING_DISTANCE 100.0f

// How near a town has to be to the dropped resource for its villagers to comment.
#define RESOURCE_DROP_TOWN_DISTANCE 100.0f

// At or above this much desire for the resource, the villagers ask for more; below the lower one they have plenty.
#define RESOURCE_DROP_HIGH_DESIRE     0.5f
#define RESOURCE_DROP_LOW_DESIRE      0.25f
#define RESOURCE_DROP_SAMPLE_VARIANTS 3
#define RESOURCE_DROP_SFX_VOLUME      0x7f
#define RESOURCE_DROP_SFX_PITCH       0x64
#define RESOURCE_DROP_SFX_PAN         0x5a
#define RESOURCE_DROP_SFX_RANGE       200.0f

// The sound ids of the villagers' remarks when a resource is dropped near their town.
enum
{
	RESOURCE_DROP_SAMPLE_FOOD_WANTED = 0x1352,
	RESOURCE_DROP_SAMPLE_WOOD_WANTED = 0x1355,
	RESOURCE_DROP_SAMPLE_WOOD_PLENTIFUL = 0x1358,
	RESOURCE_DROP_SAMPLE_FOOD_PLENTIFUL = 0x135b,
};

// Picks a remark about the resource, or nothing when the town's desire for it is neither high nor low.
// BW1W120 0071b5f0 BW1M119 inlined
static unsigned long GetResourceDropSample(Town& town, RESOURCE_RAIN_TYPE type)
{
	TOWN_DESIRE_INFO desire_type;
	switch (type)
	{
	case RESOURCE_RAIN_TYPE_FOOD:
		desire_type = TOWN_DESIRE_INFO_FOR_FOOD;
		break;
	case RESOURCE_RAIN_TYPE_WOOD:
		desire_type = TOWN_DESIRE_INFO_FOR_WOOD;
		break;
	default:
		return 0;
	}
	float desire = town.GetRawDesire(desire_type);
	if (desire >= RESOURCE_DROP_HIGH_DESIRE)
	{
		unsigned long wanted =
			type == RESOURCE_RAIN_TYPE_FOOD ? RESOURCE_DROP_SAMPLE_FOOD_WANTED : RESOURCE_DROP_SAMPLE_WOOD_WANTED;
		return wanted + GRand::LocalRand(RESOURCE_DROP_SAMPLE_VARIANTS);
	}
	if (desire < RESOURCE_DROP_LOW_DESIRE)
	{
		unsigned long plentiful =
			type == RESOURCE_RAIN_TYPE_FOOD ? RESOURCE_DROP_SAMPLE_FOOD_PLENTIFUL : RESOURCE_DROP_SAMPLE_WOOD_PLENTIFUL;
		return plentiful + GRand::LocalRand(RESOURCE_DROP_SAMPLE_VARIANTS);
	}
	return 0;
}

// The guidance sound for a town that is being attacked, and for the help sprites warning of it.
#define GUIDANCE_SFX_TYPE_TOWN_ATTACK         ((GGuidance::GUIDANCE_SFX_TYPE)2)
#define GUIDANCE_SFX_TYPE_TOWN_BEING_ATTACKED ((GGuidance::GUIDANCE_SFX_TYPE)9)

// The sounds of a town being attacked: ten for any attack, and ten more when the attack burns.
#define TOWN_ATTACK_SAMPLE_FIRST      0x131a
#define TOWN_ATTACK_SAMPLE_COUNT      10
#define TOWN_ATTACK_BURN_SAMPLE_FIRST 0x1324
#define TOWN_ATTACK_BURN_SAMPLE_COUNT 10

// How many times the sound that the attacker makes is in the choice, so that it is heard more often.
#define TOWN_ATTACK_ATTACKER_SAMPLE_WEIGHT 10

// The weight of burning among the effects, which burn far more than they crush or hit.
#define TOWN_ATTACK_BURN_WEIGHT 0.001f
#define TOWN_ATTACK_NO_EFFECT   EFFECT_TYPE_LAST
#define TOWN_ATTACK_SFX_VOLUME  0x7f
#define TOWN_ATTACK_SFX_PITCH   0x64
#define TOWN_ATTACK_SFX_PAN     0x5a
#define TOWN_ATTACK_SFX_RANGE   200.0f

// How much of the interaction with the town makes the sound carry further, and the most that it adds.
#define TOWN_ATTACK_RANGE_PER_INTERACTION 0.2f

// The aggression that the town has to have seen before the help sprites warn about the player who attacks it.
#define TOWN_ATTACK_WARNING_AGGRESSION 1.0f

// The kind of effect that is hurting the town most, or EFFECT_TYPE_LAST when it is not hurting it.
// BW1W120 0071be40 BW1M119 inlined
static int GetStrongestAttackEffect(EffectValues& values)
{
	float best = 0.0f;
	int   strongest = TOWN_ATTACK_NO_EFFECT;
	for (int type = EFFECT_TYPE_BURN; type < EFFECT_TYPE_LAST; type++)
	{
		if (type == EFFECT_TYPE_HEAL || type == EFFECT_TYPE_ALIGNMENT_MODIFICATION ||
		    type == EFFECT_TYPE_BELIEF_MODIFICATION)
		{
			continue;
		}
		float value = values.numbers.values[type];
		if (type == EFFECT_TYPE_BURN)
		{
			value = min(value * TOWN_ATTACK_BURN_WEIGHT, 1.0f);
		}
		if (value > best)
		{
			best = value;
			strongest = type;
		}
	}
	return strongest;
}

// The help sprites warn the player that somebody else is attacking their town.
// BW1W120 0071c870 BW1M119 inlined
static void HelpSpritesTownBeingAttacked(GGuidance& guidance, Town& town, EffectValues& values)
{
	GPlayer* attacker = values.GetCausedPlayer();
	GPlayer* mine = GGame::g_game->MyPlayer();
	if (town.GetPlayer() != mine || attacker == NULL || attacker == mine ||
	    town.stats.NumMales + town.stats.NumFemales == 0 || !guidance.PlayNow(GUIDANCE_SFX_TYPE_TOWN_BEING_ATTACKED) ||
	    !(town.PlayerInteract[attacker->GetPlayerNumber()].Aggression > TOWN_ATTACK_WARNING_AGGRESSION))
	{
		return;
	}
	guidance.HelpSpiritSay(GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_TOWN_BEING_ATTACKED].GetRandomSample(),
	                       GUIDANCE_SFX_TYPE_TOWN_BEING_ATTACKED);
}

#define SPELL_SAMPLE_LIGHTNING_FIRST         0x132e
#define SPELL_SAMPLE_LIGHTNING_COUNT         10

// BW1W120 0071aa60 BW1M119 01515320
GHelpSpritesGuidance::~GHelpSpritesGuidance() {}

// BW1W120 0071ab10 BW1M119 0151a190
GGuidance::GGuidance() {}


GGuidance::~GGuidance() {}

GGuidance::LastThings::LastThings(GameThingWithPos* thing) : Thing(thing), Turn(GGame::g_game->data.GetGameTurn()) {}

// BW1W120 0071abf0 BW1M119 0151a060
void GGuidance::Close()
{
	if (PlayOptions != NULL)
	{
		delete PlayOptions;
		PlayOptions = NULL;
	}
	lastThings.RemoveAll();
}

// BW1W120 0071ac70 BW1M119 01519d90
void GGuidance::Init(GInterfaceStatus& status)
{
	PlayOptions = NEW(252) LH_SamplePlayOptions();
	PlayOptions->Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	PlayOptions->Positional = false;
	PlayOptions->Follow = false;
	PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	for (int i = 0; i < 33; i++)
	{
		int turn = GGame::g_game->GetGameTurn() - GRand::LocalRand(OneOffGuidanceInfos[i].RepeatDelay);
		if (turn > 0)
		{
			turn = GGame::g_game->GetGameTurn() - GRand::LocalRand(OneOffGuidanceInfos[i].RepeatDelay);
		}
		else
		{
			turn = 0;
		}
		field_0xc[i] = turn;
	}
	lastThings.RemoveAll();
	field_0x98 = 0;
	field_0x9c = 0;
	field_0xa0 = 0;
	HeartBeatSFXFrequencyPerSecond = 0;
	HeartBeatValue = 0;
	HeartBeatPhase = 0;
	NonInterpedHeartBeatPulseValue = 0;
	PreviousHeartBeatPulseValue = 0;
	SmoothedBelief = 0;
	SmoothedInfluence = 0;
	field_0xbc = 0;
	SmoothedAlignmentChange = 0.0f;
	HeartBeatPitch = 30.0f;
	InterfaceStatus = &status;
	memset(field_0xd0, 0, sizeof(field_0xd0));
	CreatureInTemple = true;
}

// BW1W120 0071af50 BW1M119 01099d00
bool32_t GGuidance::PlayNow(GUIDANCE_SFX_TYPE type)
{
	if (OneOffGuidanceInfos[type].field_0x8 == 0 && GGame::g_game->LandNumber == PLAY_NOW_FIRST_LAND &&
	    !GGame::g_game->IsMultiplayerGame() && !GGame::g_game->SkirmishGame)
	{
		return false;
	}
	if (GGame::g_game->help_system->GetHelpLevel() < OneOffGuidanceInfos[type].field_0x4)
	{
		return false;
	}
	uint32_t delay = GetRandomRepeatDelay(type);
	return GGame::g_game->GetGameTurn() - field_0xc[type] > delay;
}

// BW1W120 0071b020 BW1M119 01084710
void GGuidance::ProcessTownDesireSFX(GInterfaceStatus& status)
{
	if (GGame::g_game->GetGameTurn() % HEART_BEAT_UPDATE_INTERVAL != 0)
	{
		return;
	}
	GGuidance* guidance = status.guidance;
	if (!guidance->PlayNow(GUIDANCE_SFX_TYPE_0))
	{
		return;
	}
	uint32_t          desire_type = 0;
	float             strength = 0.0f;
	GameThingWithPos* thing = NULL;
	guidance->CheckTownDesiresSFX(&desire_type, &strength, &thing);
	guidance->CheckWorshipSiteDesiresSFX(&desire_type, &strength, &thing);
	if (strength <= TOWN_DESIRE_SFX_MIN_STRENGTH)
	{
		return;
	}
	float range = (strength - GRand::LocalFloatRand(strength * TOWN_DESIRE_SFX_RANDOM_SCALE));
	if (thing == NULL)
	{
		return;
	}
	range *= TOWN_DESIRE_SFX_RANGE_SCALE;
	status.guidance->PlaySample(true, desire_type, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_0,
	                            TOWN_DESIRE_SFX_VOLUME, TOWN_DESIRE_SFX_PITCH, TOWN_DESIRE_SFX_PAN, thing->Pos, range,
	                            true);
	status.guidance->field_0x98 = desire_type;
}

// BW1W120 0071b570 BW1M119 01518d40
void GGuidance::ResourceDropSFX(GInterfaceStatus& status, const MapCoords& pos, RESOURCE_RAIN_TYPE type)
{
	if (!status.guidance->PlayNow(GUIDANCE_SFX_TYPE_RESOURCE_DROP))
	{
		return;
	}
	Town* town = pos.GetNearestTown(RESOURCE_DROP_TOWN_DISTANCE);
	if (town == NULL)
	{
		return;
	}
	unsigned long sample = GetResourceDropSample(*town, type);
	if (sample == 0)
	{
		return;
	}
	status.guidance->PlaySample(true, sample, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_RESOURCE_DROP,
	                            RESOURCE_DROP_SFX_VOLUME, RESOURCE_DROP_SFX_PITCH, RESOURCE_DROP_SFX_PAN, pos,
	                            RESOURCE_DROP_SFX_RANGE, true);
}

// BW1W120 0071b7c0 BW1M119 01517b10
void GGuidance::TownAttackSFX(GInterfaceStatus& status, Town& town, EffectValues& values)
{
	GGuidance* guidance = status.guidance;
	int        effect = GetStrongestAttackEffect(values);
	if (guidance->PlayNow(GUIDANCE_SFX_TYPE_TOWN_ATTACK) && town.stats.NumMales + town.stats.NumFemales != 0 &&
	    effect != TOWN_ATTACK_NO_EFFECT)
	{
		std::vector<unsigned long> samples;
		for (int i = 0; i < TOWN_ATTACK_SAMPLE_COUNT; i++)
		{
			samples.push_back(TOWN_ATTACK_SAMPLE_FIRST + i);
		}
		if (effect == EFFECT_TYPE_BURN)
		{
			for (int i = 0; i < TOWN_ATTACK_BURN_SAMPLE_COUNT; i++)
			{
				samples.push_back(TOWN_ATTACK_BURN_SAMPLE_FIRST + i);
			}
		}
		if (values.AppliedBy != NULL)
		{
			unsigned long attacker_sample = values.AppliedBy->GetSampleForAttack();
			if (attacker_sample != 0)
			{
				for (int i = 0; i < TOWN_ATTACK_ATTACKER_SAMPLE_WEIGHT; i++)
				{
					samples.push_back(attacker_sample);
				}
			}
		}
		float         range_scale = min(town.OtherInteractionTotal * TOWN_ATTACK_RANGE_PER_INTERACTION, 1.0f) + 1.0f;
		unsigned long sample = samples[GRand::LocalRand(samples.size())];
		guidance->PlaySample(true, sample, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_TOWN_ATTACK,
		                     TOWN_ATTACK_SFX_VOLUME, TOWN_ATTACK_SFX_PITCH, TOWN_ATTACK_SFX_PAN, town.Pos,
		                     TOWN_ATTACK_SFX_RANGE * range_scale, true);
	}
	GInterfaceStatus* my_status = GGame::g_game->MyInterfaceStatus();
	GPlayer*          town_player = town.GetPlayer();
	if (town_player != NULL && town_player->IsMemberOfThisPlayer(my_status))
	{
		HelpSpritesTownBeingAttacked(*my_status->guidance, town, values);
	}
}


uint32_t GameThing::GetSampleForAttack()
{
	return 0;
}

// BW1W120 0071bc30 BW1M119 015179f0
uint32_t Spell::GetSampleForAttack()
{
	if (SpellSeedLink != NULL &&
	    GSpellSeedInfo::GetTypeFromInfo(SpellSeedLink->GetSpellSeedInfo()) == SPELL_SEED_TYPE_LIGHTNING_BOLT)
	{
		return SPELL_SAMPLE_LIGHTNING_FIRST + GRand::LocalRand(SPELL_SAMPLE_LIGHTNING_COUNT);
	}
	return 0;
}


uint32_t GameThing::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Pot::GetGuidanceResourceType()
{
	if (GetResourceType() == RESOURCE_TYPE_FOOD)
	{
		return RESOURCE_RAIN_TYPE_FOOD;
	}
	if (GetResourceType() == RESOURCE_TYPE_WOOD)
	{
		return RESOURCE_RAIN_TYPE_WOOD;
	}
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Animal::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_FOOD;
}

uint32_t Tree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

uint32_t DeadTree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

// BW1W120 0071c190 BW1M119 01072600
void GGuidance::ProcessHeartBeatSFX()
{
	if (GGame::g_game->GetGameTurn() % HEART_BEAT_UPDATE_INTERVAL == 0)
	{
		HeartBeatValue = 0;
		for (Town* town = InterfaceStatus->GetPlayer()->GetNextTown(NULL); town != NULL;
		     town = InterfaceStatus->GetPlayer()->GetNextTown(town))
		{
			HeartBeatValue += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_PROTECTION);
		}

		float belief = InterfaceStatus->GetPlayer()->GetProportionOfWorldPopulationWhoBelieveInMe();
		float influence = InterfaceStatus->GetPlayer()->GetProportionOfAllPlayersInfluence();
		float influence_change =
			(SmoothedInfluence + HEART_BEAT_RATIO_EPSILON) / (influence + HEART_BEAT_RATIO_EPSILON) - 1.0f;
		float belief_change = (SmoothedBelief + HEART_BEAT_RATIO_EPSILON) / (belief + HEART_BEAT_RATIO_EPSILON) - 1.0f;
		HeartBeatValue += influence_change + belief_change;
		SmoothedBelief += (belief - SmoothedBelief) * HEART_BEAT_SMOOTHING;
		SmoothedInfluence += (influence - SmoothedInfluence) * HEART_BEAT_SMOOTHING;

		for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
		     player = GGame::g_game->GetNextPlayerAndNeutral(player))
		{
			Creature* creature = player->GetCreature();
			if (creature == NULL || player->GetTempFirstInterfaceStatus() == InterfaceStatus)
			{
				continue;
			}
			Town*         town = NULL;
			unsigned long distance = 0;
			if (creature->Pos.GetNearestTown(&town, &distance, NULL, TRIBE_TYPE_NONE) &&
			    town->GetPlayer()->GetTempFirstInterfaceStatus() == InterfaceStatus &&
			    (float)distance < HEART_BEAT_CREATURE_FAR_DISTANCE)
			{
				float nearness = (float)distance - HEART_BEAT_CREATURE_NEAR_DISTANCE;
				if (nearness < 0.0f)
				{
					nearness = 0.0f;
				}
				HeartBeatValue += 1.0f - nearness / HEART_BEAT_CREATURE_FAR_DISTANCE;
			}
		}

		if (HeartBeatValue < 0.0f)
		{
			HeartBeatValue = 0;
		}
		else if (HeartBeatValue > 1.0f)
		{
			HeartBeatValue = 1.0f;
		}
	}
	HeartBeatSFX(HeartBeatValue);
	GGlobal::Global.debug.SetMessage(HEART_BEAT_DEBUG_CATEGORY, "HeartBeatvalue: %.2f", (double)HeartBeatValue);
}


float GGuidance::GetNonInterpedHeartBeatPulseValue()
{
	return NonInterpedHeartBeatPulseValue;
}

void GGuidance::SetHeartBeatSFXFrequencyPerSecond(float frequency)
{
	HeartBeatSFXFrequencyPerSecond = frequency;
}

float GGuidance::GetInterpedHeartBeatPulseValue()
{
	return GJUtils::LinterpNoBoundsCheck(PreviousHeartBeatPulseValue, NonInterpedHeartBeatPulseValue,
	                                     GGame::g_game->TurnFraction);
}

// BW1W120 0071c460 BW1M119 01072360
void GGuidance::HeartBeatSFX(float value)
{
	if (HeartBeatSFXFrequencyPerSecond != 0.0f)
	{
		HeartBeatPitch = HeartBeatSFXFrequencyPerSecond * HEART_BEAT_PITCH_PER_FREQUENCY;
	}
	else
	{
		float target = value * HEART_BEAT_PITCH_RANGE + HEART_BEAT_PITCH_BASE;
		HeartBeatPitch += (target - HeartBeatPitch) * HEART_BEAT_PITCH_SMOOTHING;
	}

	HeartBeatPhase +=
		HeartBeatPitch * HEART_BEAT_PHASE_PER_PITCH * GGameInfo::Info.MillisecondsPerGameTurn / MILLISECONDS_PER_SECOND;
	while (HeartBeatPhase > 1.0f)
	{
		HeartBeatPhase -= 1.0f;
	}
	PreviousHeartBeatPulseValue = NonInterpedHeartBeatPulseValue;
	NonInterpedHeartBeatPulseValue = (1.0f - cosf(HeartBeatPhase * TWO_PI)) * 0.5f;

	if (InterfaceStatus != GGame::g_game->MyInterfaceStatus())
	{
		return;
	}
	Citadel* citadel = InterfaceStatus->GetPlayer()->GetCitadel();
	if (citadel == NULL)
	{
		return;
	}
	CitadelHeart* heart = citadel->GetCitadelHeart();
	if (heart == NULL || !heart->IsBuilt() || !(heart->GetLife() > 0.0f))
	{
		return;
	}

	unsigned long player_number = InterfaceStatus->GetPlayer()->GetPlayerNumber();
	unsigned long pitch = (unsigned long)HeartBeatPitch;
	GAudio*       audio = GGlobal::Global.audio;
	PlayOptions->Bank = audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	PlayOptions->LoopCount = LH_SAMPLE_LOOP_FOREVER;
	PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	PlaySample(true, HEART_BEAT_SAMPLE, player_number, GUIDANCE_SFX_TYPE_HEART_BEAT, HEART_BEAT_VOLUME, pitch,
	           HEART_BEAT_PAN, citadel->Pos, HEART_BEAT_SOUND_RANGE, false);
	PlayOptions->Bank = audio->AudioBanks[AUDIO_SFX_BANK_TYPE_GUIDANCE];
	PlayOptions->LoopCount = 0;
	audio->SampleSetPitch(audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], player_number, HEART_BEAT_SAMPLE, pitch);
}

// The help sprites speak up when the player attacks a town that is not their own.
// BW1W120 0071c9f0 BW1M119 01516560
void GGuidance::HelpSpritesAttackingTown(Town& town, EffectValues& values)
{
	if (town.GetPlayer() != GGame::g_game->MyPlayer() && HelpSpritesPlayNow(*this, GUIDANCE_SFX_TYPE_ATTACKING_TOWN) &&
	    town.stats.NumMales + town.stats.NumFemales != 0)
	{
		HelpSpiritSay(GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_ATTACKING_TOWN].GetRandomSample(),
		              GUIDANCE_SFX_TYPE_ATTACKING_TOWN);
	}
}

// BW1W120 0071ca60 BW1M119 null
void GGuidance::HelpSpritesLowOnFood(Town& town, float strength)
{
	if (TownNeedsHelpSpritesResourceWarning(*this, town, GUIDANCE_SFX_TYPE_LOW_ON_FOOD))
	{
		HelpSpiritSay(
			GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LOW_ON_FOOD].GetRandomSampleBasedOnValue(strength),
			GUIDANCE_SFX_TYPE_LOW_ON_FOOD);
	}
}

// BW1W120 0071caf0 BW1M119 null
void GGuidance::HelpSpritesLowOnWood(Town& town, float strength)
{
	if (TownNeedsHelpSpritesResourceWarning(*this, town, GUIDANCE_SFX_TYPE_LOW_ON_WOOD))
	{
		HelpSpiritSay(
			GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LOW_ON_WOOD].GetRandomSampleBasedOnValue(strength),
			GUIDANCE_SFX_TYPE_LOW_ON_WOOD);
	}
}

// The help sprites speak up when a villager that is on screen has been killed.
// BW1W120 0071ce70 BW1M119 01515960
void GGuidance::HelpSpritesKillingPeople(Villager& villager)
{
	if (HelpSpritesPlayNow(*this, GUIDANCE_SFX_TYPE_KILLING_PEOPLE) && IsObjectOnScreen(villager.Game3dObject))
	{
		HelpSpiritSay(GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_KILLING_PEOPLE].GetRandomSample(),
		              GUIDANCE_SFX_TYPE_KILLING_PEOPLE);
	}
}

// The help sprites comment on how the player's alignment is being pushed by their recent actions.
// BW1W120 0071ceb0 BW1M119 010257a0
void GGuidance::HelpSpritesAlignmentProcess(float change)
{
	SmoothedAlignmentChange = ALIGNMENT_CHANGE_SMOOTHING * SmoothedAlignmentChange + change;
	GPlayer* player = InterfaceStatus->GetPlayer();
	if (fabsf(SmoothedAlignmentChange) <= ALIGNMENT_CHANGE_NOTICE_MULTIPLE * player->GetMaxAlignmentChangePerGameTurn())
	{
		return;
	}
	float    alignment = player->GetAlignmentValue();
	bool32_t strengthening = alignment * SmoothedAlignmentChange > 0.0f;
	float threshold = strengthening ? ALIGNMENT_STRENGTHENING_NOTICE_THRESHOLD : ALIGNMENT_WEAKENING_NOTICE_THRESHOLD;
	if (fabsf(alignment) <= threshold)
	{
		return;
	}
	bool32_t              positive = alignment > 0.0f;
	GUIDANCE_SFX_TYPE     type;
	HELP_SPRITES_GUIDANCE guidance;
	if (strengthening)
	{
		type = positive ? GUIDANCE_SFX_TYPE_VERY_EVIL : GUIDANCE_SFX_TYPE_VERY_GOOD;
		guidance = positive ? HELP_SPRITES_GUIDANCE_VERY_EVIL : HELP_SPRITES_GUIDANCE_VERY_GOOD;
	}
	else
	{
		type = positive ? GUIDANCE_SFX_TYPE_GOOD_BEING_EVIL : GUIDANCE_SFX_TYPE_EVIL_BEING_GOOD;
		guidance = positive ? HELP_SPRITES_GUIDANCE_GOOD_BEING_EVIL : HELP_SPRITES_GUIDANCE_EVIL_BEING_GOOD;
	}
	if (HelpSpritesPlayNow(*this, type))
	{
		HelpSpiritSay(GHelpSpritesGuidance::Infos[guidance].GetRandomSample(), type);
	}
}

// BW1W120 0071d0b0 BW1M119 null
void GGuidance::HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE type)
{
	if (field_0xd0[type] == 0 && GRand::LocalFloatRand(1.0f) <= OneOffGuidanceSayings[type].Probability)
	{
		HelpSpiritSay(OneOffGuidanceSayings[type].Text, GUIDANCE_SFX_TYPE_ONE_OFF);
		field_0xd0[type] = 1;
	}
}

// BW1W120 0071d100 BW1M119 01514f40
void GGuidance::HelpSpritesCheckPlayerWatching(GPlayer* player)
{
	if (player == NULL || player == GGame::g_game->MyPlayer())
	{
		return;
	}
	MapCoords watched = GGame::g_game->MyInterface()->interface_collide.GetPos();
	for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
	     status = player->GetNextInterfaceStatus(status))
	{
		MapCoords handCoords = status->GetHandMapCoords();
		if (watched.GetDistance(handCoords) < PLAYER_WATCHING_DISTANCE)
		{
			HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE_PLAYER_WATCHING);
		}
	}
}

// BW1W120 0071d1c0 BW1M119 010852f0
void GGuidance::HelpSpritesCheckMoonPhase()
{
	MoonPhaseCheckDelay--;
	if (MoonPhaseCheckDelay >= 1 || !GGameInfo::Info.IsVisualNight())
	{
		return;
	}
	bool32_t changed;
	float    moonRot = LH3DSky::CalcMoonRot(changed) - MOON_PHASE_GUIDANCE_MOON_ROT_OFFSET;
	if (IsLateNightByClock() && fabs(moonRot) < MOON_PHASE_GUIDANCE_FULL_MOON_RANGE)
	{
		GGame::g_game->MyInterfaceStatus()->guidance->HelpSpritesSayOneOffGuidanceIfNecessary(
			ONE_OFF_GUIDANCE_TYPE_MOON_PHASE);
		MoonPhaseCheckDelay = MOON_PHASE_GUIDANCE_RETRY_DELAY;
		return;
	}
	MoonPhaseCheckDelay = (long)(moonRot * moonRot * moonRot * MOON_PHASE_GUIDANCE_DELAY_SCALE);
}

// Shows what the help sprites say, and notes when they last spoke of it.
// BW1W120 0071d270 BW1M119 01514d30
void GGuidance::HelpSpiritSay(unsigned long text, GUIDANCE_SFX_TYPE sfx)
{
	if (sfx == GUIDANCE_SFX_TYPE_SPOKEN_ONLY)
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithNoText");
	}
	else
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithText");
	}
	GGame::g_game->help_system->TriggerCategory(HELP_SET_CATEGORY_HELP_SPRITES);
	if ((int)sfx < GUIDANCE_SFX_TYPE_COUNT)
	{
		field_0xc[sfx] = GGame::g_game->GetGameTurn();
	}
	field_0xc[GUIDANCE_SFX_TYPE_HELP_SPRITES] = GGame::g_game->GetGameTurn();
}

// Picks one of the samples that the help sprites have for what they are saying.
// BW1W120 0071d300 BW1M119 01514c60
uint32_t GHelpSpritesGuidance::GetRandomSample() const
{
	const uint32_t* samples = (const uint32_t*)field_0x10;
	uint32_t        count = 0;
	while (count < HELP_SPRITES_SAMPLE_COUNT && samples[count] != 0)
	{
		count++;
	}
	if (count == HELP_SPRITES_SAMPLE_COUNT)
	{
		count--;
	}
	return samples[GRand::LocalRand(count)];
}

// Picks a sample from the quieter end of the list for a small value, and from the louder end for a large one.
// BW1W120 0071d320 BW1M119 null
uint32_t GHelpSpritesGuidance::GetRandomSampleBasedOnValue(float value) const
{
	const uint32_t* samples = (const uint32_t*)field_0x10;
	uint32_t        count = 0;
	while (count < HELP_SPRITES_SAMPLE_COUNT && samples[count] != 0)
	{
		count++;
	}
	if (count == HELP_SPRITES_SAMPLE_COUNT)
	{
		count--;
	}
	if (value < 0.0f)
	{
		value = 0.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	return samples[GRand::LocalRand((int32_t)((float)count * value))];
}
