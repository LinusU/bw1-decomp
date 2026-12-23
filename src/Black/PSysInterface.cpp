#include <string>
#include <string.h> /* For strlen */

#include "GameTimeConstants.h"
#include "PSysInterface.h"

#include "Audio.h"                /* For GAudio */
#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For Creature */
#include "CreatureReceiveSpell.h" /* For CreatureReceiveSpell */
#include "FireEffect.h"           /* For FireEffect */
#include "Game.h"                 /* For GGame */
#include "GJAnimVolFX.h"          /* For GJAnimVolFX */
#include "Global.h"               /* For GGlobal */
#include "Interface.h"            /* For GInterface */
#include "InterfaceStatus.h"      /* For GInterfaceStatus */
#include "JPSysInterface.h"       /* For GJPSysInterface */
#include "MagicSysPhase.h"        /* For MagicSysPhase */
#include "MagicVortex.h"          /* For LandscapeVortex */
#include "PSysEditor.h"           /* For PSysEditorInterface */
#include "PSysFileData.h"         /* For PSysFileData */
#include "PSysGesture.h"          /* For DisplayGestures */
#include "PSysGlobal.h"           /* For PSysGlobal */
#include "PSysLightMaps.h"        /* For PSysLightMaps */
#include "PSysModifiers.h"        /* For DrawOffsetDecay */
#include "PSysProperties.h"       /* For UR_Lightning_CollectionData */
#include "PSysRules.h"            /* For UR_GesturingRecognised, UR_LightSheetOnObject, UR_VolFXOnObject */
#include "PSysSound.h"            /* For PSysSoundsInterface */
#include "PSysUtilityPSys.h"      /* For PSysUtilityPSys */
#include "Spell.h"                /* For Spell::GetPlayer */
#include "SpellPointInf.h"
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>
#include "SpriteBank.h"
#include "GJVnoise.h"

// The intro movie, which the script can play as a sequence.
#define INTRO_VIDEO_PATH "data\\intro.bik"

// The intro movie fades out between these two points, given in seconds.
#define INTRO_VIDEO_FADE_START_SECONDS 58
#define INTRO_VIDEO_FADE_END_SECONDS   60

// The screen is faded back to normal at once when a sequence starts.
#define SEQUENCE_SCREEN_FADE_TIME            0
#define CAMERA_SHAKE_MILLISECONDS_PER_SECOND 1000.0f
#define PSYS_FILE_DATA_PATH                  ".\\Data\\Spells\\ZSpellFiles\\"
#define PSYS_TIMER_SECONDS_PER_TICK          3.33f
#define PSYS_TIMER_TIME_SCALE                0.001f

static bool FileNamesInitialised;

bool32_t PSysGlobal::WireframeMeshes;
bool32_t PSysGlobal::FadeMeshEdges;
long     PSysGlobal::SpellEventMode;
bool32_t PSysGlobal::ChainSharpJoints;
bool32_t PSysGlobal::ChainUseUpVector;

// The mana path leaves a sprite behind once this much has built up, which takes longer for a fainter path.
static const float MANA_PATH_SPRITE_INTERVAL = 10.0f;
static const float MANA_PATH_SPRITE_SPEED = 1.0f;
static const float MANA_PATH_ALPHA_SCALE = 255.0f;

// Handling food or wood is felt and heard while the player's own hand does it.
static const float PICKUP_PITCH_PER_FRACTION = 180.0f;
static const float PICKUP_PITCH_BASE = 60.0f;

// Read from memory, as the original does, so that the division is not folded into the time scale.
static float TimerSecondsPerTick = PSYS_TIMER_SECONDS_PER_TICK;

// BW1W120 0068e8f0 BW1M119 014191c0
void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius);

uint32_t PSysInterface::PSysCheckSum;

// BW1W120 00d4ebc0 BW1M119 01b42938
static GJArray<PSysFileData*> FileData;
// BW1W120 00d4ebb0 BW1M119 01b42924
static GJArray<const char*> FileNames;
// BW1W120 00d4ebec BW1M119 01b4291c
static bool32_t ReloadFileData = false;
// BW1W120 00d4ebf8 BW1M119 01b42914
static float PhaseFraction = 0.0f;
// BW1W120 00d4ebfc BW1M119 01b42910
static long TimerCount = 0;
// BW1W120 00d4ebf4 BW1M119 01b42918
static bool32_t DebugDrawFireEffects = false;

// BW1W120 0068ea00 BW1M119 0109fc40
void GJPSysInterface::InitFileNames()
{
	if (FileNamesInitialised)
		return;
	PSysFileData* no_data = NULL;
	FileData.SetSize(PARTICLE_TYPE_LAST);
	FileData.FillWith(FileData.GetSize(), no_data);
	const char* no_name = "";
	FileNames.SetSize(PARTICLE_TYPE_LAST);
	FileNames.FillWith(FileNames.GetSize(), no_name);
	FileNames[PARTICLE_TYPE_KB_TEST] = PSYS_FILE_DATA_PATH "SF_Fireworks2.txt";
	FileNames[PARTICLE_TYPE_SPELL_SELECTION] = PSYS_FILE_DATA_PATH "SF_SpellSelection.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM] = PSYS_FILE_DATA_PATH "SF_SimpleBeam.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCitadel.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_CREATURE_SWAP] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureSwap.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES] = PSYS_FILE_DATA_PATH "SF_Butterflies.txt";
	FileNames[PARTICLE_TYPE_FLIES] = PSYS_FILE_DATA_PATH "SF_Flies.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_ButterfliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_FliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_GROUND_DUST] = PSYS_FILE_DATA_PATH "SF_FlockGroundDust.txt";
	FileNames[PARTICLE_TYPE_BONFIRE] = PSYS_FILE_DATA_PATH "SF_Bonfire.txt";
	FileNames[PARTICLE_TYPE_SMOKE] = PSYS_FILE_DATA_PATH "SF_Smoke.txt";
	FileNames[PARTICLE_TYPE_EVIL_SMOKE] = PSYS_FILE_DATA_PATH "SF_EvilSmoke.txt";
	FileNames[PARTICLE_TYPE_STEAM] = PSYS_FILE_DATA_PATH "SF_Steam.txt";
	FileNames[PARTICLE_TYPE_BANG] = PSYS_FILE_DATA_PATH "SF_SmokeExplode.txt";
	FileNames[PARTICLE_TYPE_FLASH] = PSYS_FILE_DATA_PATH "SF_Flash.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_FISH] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodFish.txt";
	FileNames[PARTICLE_TYPE_WOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpWood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_WOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownWood.txt";
	FileNames[PARTICLE_TYPE_TOWN_BELIEF] = PSYS_FILE_DATA_PATH "SF_TownBelief.txt";
	FileNames[PARTICLE_TYPE_CREATURE_GESTURE] = PSYS_FILE_DATA_PATH "SF_CreatureGestureChain.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_TeleportOnHolder.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_TeleportInHand.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_VORTEX] = PSYS_FILE_DATA_PATH "SF_TeleportVortex.txt";
	FileNames[PARTICLE_TYPE_VILLAGER_TELEPORT] = PSYS_FILE_DATA_PATH "SF_TeleportVillager.txt";
	FileNames[PARTICLE_TYPE_SPELLDISPENSER_VORTEX] = PSYS_FILE_DATA_PATH "SF_SpellDispenserVortex.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OBJECT_MOVER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexObjectMover.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexLightMap.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInAfter.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInBefore.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexOutAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoBefore.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoLightMap.txt";
	FileNames[PARTICLE_TYPE_FIREWORK] = PSYS_FILE_DATA_PATH "SF_FireWorks.txt";
	FileNames[PARTICLE_TYPE_PLAYER_ICON_FOUNTAIN] = PSYS_FILE_DATA_PATH "SF_PlayerIconFountain.txt";
	FileNames[PARTICLE_TYPE_SPELL_FAIL] = PSYS_FILE_DATA_PATH "SF_FailedApply.txt";
	FileNames[PARTICLE_TYPE_GRIP_LANDSCAPE] = PSYS_FILE_DATA_PATH "SF_GripLandscape.txt";
	FileNames[PARTICLE_TYPE_MAGIC_OBJECT_CREATED] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated.txt";
	FileNames[PARTICLE_TYPE_OBJECT_APPEAR] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated2.txt";
	FileNames[PARTICLE_TYPE_CREATURE_TARGET] = PSYS_FILE_DATA_PATH "SF_CreatureTarget.txt";
	FileNames[PARTICLE_TYPE_CREATURE_CAST_VISUAL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureCast.txt";
	FileNames[PARTICLE_TYPE_FOREST_CREATED] = PSYS_FILE_DATA_PATH "SF_ForestCreated.txt";
	FileNames[PARTICLE_TYPE_SINGING_STONES_HEAL] = PSYS_FILE_DATA_PATH "SF_SingingStonesHeal.txt";
	FileNames[PARTICLE_TYPE_PILEFOOD_SPEEDUP] = PSYS_FILE_DATA_PATH "SF_SparklesFromObject.txt";
	FileNames[PARTICLE_TYPE_HIGHLIGHT_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_HighlightOnObject.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_VolFXArtifact.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX] = PSYS_FILE_DATA_PATH "SF_VolFX.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_VolFXCitadel.txt";
	FileNames[PARTICLE_TYPE_ON_FIRE] = PSYS_FILE_DATA_PATH "SF_OnFire.txt";
	FileNames[PARTICLE_TYPE_EXPLODE_OBJECT] = PSYS_FILE_DATA_PATH "SF_ExplodeObject.txt";
	FileNames[PARTICLE_TYPE_MANA_PATH] = PSYS_FILE_DATA_PATH "SF_ManaPathNew.txt";
	FileNames[PARTICLE_TYPE_BELIEF_SPRITE] = PSYS_FILE_DATA_PATH "SF_BeliefSprite.txt";
	FileNames[PARTICLE_TYPE_GESTURE] = PSYS_FILE_DATA_PATH "SF_Gesture.txt";
	FileNames[PARTICLE_TYPE_GESTURE_LOCAL] = PSYS_FILE_DATA_PATH "SF_GestureChain.txt";
	FileNames[PARTICLE_TYPE_LEAVES] = PSYS_FILE_DATA_PATH "SF_Forest.txt";
	FileNames[PARTICLE_TYPE_SHIELD] = PSYS_FILE_DATA_PATH "SF_DefenseSphere.txt";
	FileNames[PARTICLE_TYPE_PHYSICAL_SHIELD_FX] = PSYS_FILE_DATA_PATH "SF_PhysicalShieldFX.txt";
	FileNames[PARTICLE_TYPE_SHIELD_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_DefenseSphereOnHolder.txt";
	FileNames[PARTICLE_TYPE_SHIELD_IN_HAND] = PSYS_FILE_DATA_PATH "SF_DefenseSphereInHand.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionSingle.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionMany.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_TWO] = PSYS_FILE_DATA_PATH "SF_BeamExplosionLoads.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_CITADEL] = PSYS_FILE_DATA_PATH "SF_BeamExplosionCitadel.txt";
	FileNames[PARTICLE_TYPE_BEAM_EXPLOSION_FX] = PSYS_FILE_DATA_PATH "SF_BeamExplosionFX.txt";
	FileNames[PARTICLE_TYPE_WOOD] = PSYS_FILE_DATA_PATH "SF_Wood.txt";
	FileNames[PARTICLE_TYPE_FIREBALL] = PSYS_FILE_DATA_PATH "SF_FireBallThrow.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_TWO] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU2.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_FireBallInHand.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_FireBallOnHolder.txt";
	FileNames[PARTICLE_TYPE_HEAL] = PSYS_FILE_DATA_PATH "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_FX] = PSYS_FILE_DATA_PATH "SF_HealChakra.txt";
	FileNames[PARTICLE_TYPE_HEAL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_HealChakraPU.txt";
	FileNames[PARTICLE_TYPE_HEAL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_HealChakraInHand.txt";
	FileNames[PARTICLE_TYPE_HEAL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_HealChakraOnHolder.txt";
	FileNames[PARTICLE_TYPE_FOOD] = PSYS_FILE_DATA_PATH "SF_Food.txt";
	FileNames[PARTICLE_TYPE_FOOD_POISONED] = PSYS_FILE_DATA_PATH "SF_Food.txt";
	FileNames[PARTICLE_TYPE_WATER] = PSYS_FILE_DATA_PATH "SF_Water.txt";
	FileNames[PARTICLE_TYPE_WATER_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND] = PSYS_FILE_DATA_PATH "SF_WaterInHand.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterInHandPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_WaterOnHolder.txt";
	FileNames[PARTICLE_TYPE_STORM_CAST] = PSYS_FILE_DATA_PATH "SF_StormCast.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningStormInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU1.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU2.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningStormOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT] = PSYS_FILE_DATA_PATH "SF_LightningBolt.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningBoltOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_SINGLE_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningSingleStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING] = PSYS_FILE_DATA_PATH "SF_LightningStormPush.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_PHYSICAL] = PSYS_FILE_DATA_PATH "SF_CreatureSpellGeneric.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItch.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_IN_HAND] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchInHand.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchOnHolder.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsSilver.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_BRONZE_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsBronze.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveSilver.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreeze.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreezeOnHolder.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION] = PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassion.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION_ON_HOLDER] =
		PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassionOnHolder.txt";
	FileNames[PARTICLE_TYPE_SEE_THIS_BEAM] = PSYS_FILE_DATA_PATH "SF_SeeThisBeam.txt";
	FileNames[PARTICLE_TYPE_TICKER_TAPE] = PSYS_FILE_DATA_PATH "SF_TickerTape.txt";
	FileNamesInitialised = true;
}

static bool IsPickupWood(PSysGlobal::PICKUP_TYPE type)
{
	return type == PSysGlobal::PICKUP_TYPE_WOOD;
}

static IMMERSION_EFFECT_TYPE PickupImmersion(bool32_t wood)
{
	return wood ? IMMERSION_EFFECT_TYPE_SPRINKLE_WOOD : IMMERSION_EFFECT_TYPE_SPRINKLE_FOOD;
}

static uint32_t PickupSample(bool32_t wood)
{
	return wood ? LH_SAMPLE_G_PICKUPWOOD : LH_SAMPLE_G_PICKUPFOOD;
}

void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius)
{
	PSysGlobal::AddLightningStrike(pos, radius);
}

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

// BW1W120 0068f2f0 BW1M119 0109a710
GJPSysInterface* GJPSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                         const LHPoint& velocity, float strength,
                                         PSysInterface::NET_GAME_TYPE game_type)
{
	if (particle_type == PARTICLE_TYPE_NONE)
		return NULL;
	InitFileNames();
	if (FileData[particle_type] == NULL || ReloadFileData)
		LoadFileData(particle_type);
	if (FileData[particle_type] == NULL)
		return NULL;

	GJPSysInterface* particles = NEW(372) GJPSysInterface();
	particles->manager = NEW(524) PSysManager(*FileData[particle_type]);
	particles->manager->OwnerSpell = spell;
	particles->SetOrigin(position);
	particles->manager->UseGameRand = game_type == PSysInterface::NET_GAME_TYPE_GAME;
	if (spell != NULL)
		particles->SetPlayer(spell->GetPlayer());
	particles->manager->Magnitude = strength;
	particles->manager->SetInitialVelocity(velocity);
	particles->manager->Start();
	return particles;
}

// BW1W120 0068f400 BW1M119 01418cd0
void PSysGlobal::StartCameraShake(LHPoint pos, float radius, float amplitude, float duration)
{
	LH3DCameraChecker::Create(radius, pos, amplitude, FloatToInt(duration * CAMERA_SHAKE_MILLISECONDS_PER_SECOND),
	                          false);
}

// BW1W120 0068f450 BW1M119 01418b70
void PSysGlobal::StartAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	GGame* game = GGame::g_game;
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		game->KickOffFallingSpellVideo();
		GGame::g_game->script->SetupScreenFadeBackToNormal(SEQUENCE_SCREEN_FADE_TIME);
	}
	else if (sequence == SCRIPT_AVI_SEQUENCE_INTRO)
	{
		game->PlayIntro((char*)INTRO_VIDEO_PATH, NULL);
		if (GGame::g_game->VideoPlayer != NULL)
		{
			GGame::g_game->VideoFadeStartFrame = GGame::g_game->VideoPlayer->FrameRate * INTRO_VIDEO_FADE_START_SECONDS;
			GGame::g_game->VideoFadeEndFrame = GGame::g_game->VideoPlayer->FrameRate * INTRO_VIDEO_FADE_END_SECONDS;
			GGame::g_game->field_0x250530 = 1;
			GGame::g_game->script->SetupScreenFadeBackToNormal(SEQUENCE_SCREEN_FADE_TIME);
		}
	}
}

PSysFileData* GJPSysInterface::GetOrCreatePSysFileData(PARTICLE_TYPE type)
{
	InitFileNames();
	if (FileData[type] == NULL || ReloadFileData)
		LoadFileData(type);
	return FileData[type];
}

void GJPSysInterface::LoadFileData(PARTICLE_TYPE type)
{
	if (type == PARTICLE_TYPE_NONE)
		return;
	InitFileNames();
	const char* fileName = FileNames[type];
	if (strlen(fileName) == 0)
		return;
	if (FileData[type] == NULL || ReloadFileData)
	{
		if (type != PARTICLE_TYPE_MAGICBALL && fileName != NULL)
		{
			FileData[type] = NEW(335) PSysFileData();
			FileData[type]->LoadFromFile(type, FileNames[type]);
		}
	}
	if (FileData[type] != NULL)
		FileData[type]->PreLoadData();
}

void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
}

void PSysGlobal::LoadNextFileData()
{
	// BW1W120 00d4ebf0 BW1M119 016d4dac
	static long preloadIndex = 0;
	if (preloadIndex != ARRAY_SIZE(PreloadTypes) && GGame::g_game->GetGameTurn() % PSYS_PRELOAD_INTERVAL == 0)
	{
		GJPSysInterface::LoadFileData(PreloadTypes[preloadIndex]);
		preloadIndex++;
	}
}

void PSysGlobal::GameLoopStart()
{
	if (RunGameLoop)
	{
		LoadNextFileData();
		UR_Lightning_CollectionData::ValidateRefs();
	}
}

void PSysGlobal::GameLoopEnd()
{
	if (RunGameLoop)
	{
		LandscapeVortex::ProcessAll();
		GJAnimVolFX::ProcessAll();
		PSysUtilityPSys::Instance->GameLoop();
		PSysSoundsInterface::Process();
		PSysLightMaps::ProcessLightMaps();
	}
}

void PSysGlobal::DrawLoop()
{
	if (DebugDrawFireEffects)
		FireEffect::DebugDraw();
	PSysEditorInterface::Draw3D();
	if (RunDrawLoop)
	{
		GJAnimVolFX::DrawAll();
		UR_VolFXOnObject::DrawVolFXs();
		PSysUtilityPSys::Instance->DrawLoop();
		UR_GesturingRecognised::AtomData::DrawLightSheets();
		UR_LightSheetOnObject::DrawLightSheets();
		DisplayGestures::AddDrawingAll();
		UpdateTimer();
		DrawOffsetDecay::ProcessList();
		Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
		if (creature != NULL)
			creature->ReceiveSpell->DrawTargetGraphic();
	}
}

void PSysGlobal::ResetTimer()
{
	PhaseFraction = 0.0f;
	TimerCount = 0;
}

// BW1W120 0068f680 BW1M119 inlined
void PSysGlobal::UpdateTimer()
{
	long elapsed = GGame::g_game->Paused ? 0 : LH3DTech::g_game_time_inc;
	PhaseFraction += elapsed * PSYS_TIMER_TIME_SCALE / TimerSecondsPerTick;
	if (PhaseFraction > 1.0f)
	{
		do
		{
			PhaseFraction -= 1.0f;
			TimerCount++;
		} while (PhaseFraction > 1.0f);
	}
}

// BW1W120 0068f750 BW1M119 01418710
void PSysGlobal::InitializeOneTimeOnly()
{
	if (!Noise::Initialised)
	{
		Noise::ValueTabInit();
	}
	GJPSysInterface::InitFileNames();
	LH3DStorm::g_forkcallback = GJLightningForkCallback;
	if (PSysUtilityPSys::Instance == NULL)
	{
		PSysUtilityPSys::Instance = NEW(244) PSysUtilityPSys();
	}
	PSysUtilityPSys::Instance->InitialiseOneTimeOnly();
}

// BW1W120 0068f7e0 BW1M119 01418680
void PSysGlobal::CloseOneTimeOnly()
{
	PSysUtilityPSys::Instance->Reset();
	PSysUtilityPSys::Instance->CloseOneTimeOnly();
	PSysUtilityPSys* instance = PSysUtilityPSys::Instance;
	if (instance != NULL)
	{
		instance->Reset();
		while (PSysFileData::List.First != NULL)
		{
			delete PSysFileData::List.First;
		}
		delete instance;
		PSysUtilityPSys::Instance = NULL;
	}
}

// BW1W120 0068f820 BW1M119 014185d0
void PSysGlobal::OnClearMap()
{
	UR_BeliefSprite::OnClearMap();
	UR_ExplodeObject2::OnClearMap();
	UR_ExplodeObject::OnClearMap();
	UR_GesturingRecognised::OnClearMap();
	UR_ObjectArcer::OnClearMap();
	UR_LightningStrike::OnClearMap();
	DisplayGestures::OnClearMap();
	PSysUtilityPSys::Instance->Reset();
	DrawOffsetDecay::OnClearMap();
	PSysSoundsInterface::OnClearMap();
	GJAnimVolFX::Reset();
	SpriteBank::Reset();
	ResetTimer();
}

// BW1W120 0068f8c0 BW1M119 014184d0
void PSysGlobal::StartMultiPickup(GInterfaceStatus* status, const MapCoords& pos, PICKUP_TYPE type)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	status->GetInterface()->StartImmersion(PickupImmersion(IsPickupWood(type)), IMM_EFFECT_DONT_CHANGE);
	PSysUtilityPSys::Instance->CreatePickupPSys(type);
}

// BW1W120 0068f930 BW1M119 01418330
void PSysGlobal::SetMultiPickUpFraction(GInterfaceStatus* status, PICKUP_TYPE type, float fraction)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	uint32_t             sample = PickupSample(IsPickupWood(type));
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = sample;
	options.AttachedObject = NULL;
	options.Positional = true;
	options.Follow = false;
	options.XPos = status->ReportedHandPos.x;
	options.YPos = status->ReportedHandPos.y;
	options.ZPos = status->ReportedHandPos.z;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	GGlobal::Global.audio->SampleSetPitch(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME), 0, sample,
	                                      (unsigned long)(fraction * PICKUP_PITCH_PER_FRACTION + PICKUP_PITCH_BASE));
}

float MagicSysPhase::GetPhase()
{
	return PhaseFraction;
}

float MagicSysPhase::GetTimeSincePhaseAt(float phase)
{
	float elapsed = PhaseFraction <= phase ? PhaseFraction + 1.0f : PhaseFraction;
	return (elapsed - phase) * MAGIC_SYS_PHASE_CYCLE_SECONDS;
}

void PSysGlobal::StopMultiPickup(GInterfaceStatus* status)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	status->GetInterface()->StopImmersion(PickupImmersion(false));
	status->GetInterface()->StopImmersion(PickupImmersion(true));
	PSysUtilityPSys::Instance->ResetPickupPSys();
	GGlobal::Global.audio->StopPlayingSoundEffect(PickupSample(false), 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->StopPlayingSoundEffect(PickupSample(true), 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

void PSysGlobal::StartMultiPutdown(GInterfaceStatus* status, RESOURCE_TYPE type, bool poisoned, float scale)
{
	if (status != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	PSysUtilityPSys::Instance->CreatePutdownPSys(type, poisoned, scale);
}

// BW1W120 0068fb20 BW1M119 01417f60
void PSysGlobal::AddManaPathSprite(const MapCoords& start, const MapCoords& end, LH3DColor color, float alpha)
{
	static float elapsed = 0.0f;
	elapsed += (float)LH3DTech::g_game_time_inc * alpha;
	if (elapsed <= MANA_PATH_SPRITE_INTERVAL)
	{
		return;
	}
	elapsed = 0.0f;
	uint32_t       scale = (uint8_t)(int)(alpha * MANA_PATH_ALPHA_SCALE);
	PSysInterface* psys = PSysUtilityPSys::Instance->GetOrCreateSpellPointPSys();
	if (psys == NULL)
	{
		return;
	}
	uint32_t word = *(uint32_t*)&color;
	uint32_t scaled = 0;
	for (int shift = 0; shift < 32; shift += 8)
	{
		scaled |= (((word >> shift) & 0xff) * scale >> 8) << shift;
	}
	psys->AddTarget(NEW(868) SpellPointInf(start.GetLHPoint(), MANA_PATH_SPRITE_SPEED, end.GetLHPoint(), scaled));
}

void PSysGlobal::FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status)
{
	UR_GesturingRecognised::FakeGestureOnLandscape(gesture, pos, scale, status);
}
