// Native implementations of the particle system start-up. Upstream has no bodies for them yet.
#include <Black/Creature.h>
#include <Black/CreatureReceiveSpell.h>
#include <Black/DisplayGesture.h>
#include <Black/FireEffect.h>
#include <Black/GJAnimVolFX.h>
#include <Black/GJVnoise.h>
#include <Black/MagicVortex.h>
#include <Black/Player.h>
#include <Black/PSysEditor.h>
#include <Black/PSysLightMaps.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysProperties.h>
#include <Black/PSysRules.h>
#include <Black/PSysSound.h>
#include <Black/SpriteBank.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/JPSysInterface.h>
#include <Black/PSysFileData.h>
#include <Black/Spell.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysUtilityPSys.h>

#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h> /* For LH3DStorm::g_forkcallback */
#include <Lionhead/LHLib/ver5.0/LHWin.h>            /* For NEW */

#include <stdio.h>  /* For fprintf */
#include <stdlib.h> /* For getenv */
#include <string.h> /* For memset */

#define PSYS_FILE_DATA_PATH ".\\Data\\Spells\\ZSpellFiles\\"

// BW1W120 00d4e0e8
PSysUtilityPSys* PSysUtilityPSys::Instance;

static const char* FileNames[PARTICLE_TYPE_LAST];
static bool        FileNamesInitialised;

// BW1W120 00d4ebc0
static PSysFileData* FileData[PARTICLE_TYPE_LAST];
// Set while the particle files are being edited, so that every particle system reads its file again.
// BW1W120 00d4ebec
static bool32_t ReloadFileData = false;

#define PSYS_PRELOAD_INTERVAL       20
#define PSYS_TIMER_SECONDS_PER_TICK 3.33f
#define PSYS_TIMER_TIME_SCALE       0.001f

static const PARTICLE_TYPE PreloadTypes[] = {
	PARTICLE_TYPE_GESTURE,    PARTICLE_TYPE_GESTURE_LOCAL,  PARTICLE_TYPE_MANA_PATH, PARTICLE_TYPE_MAGIC_OBJECT_CREATED,
	PARTICLE_TYPE_SPELL_FAIL, PARTICLE_TYPE_GRIP_LANDSCAPE, PARTICLE_TYPE_ON_FIRE,
};
#define PSYS_PRELOAD_COUNT ((long)(sizeof(PreloadTypes) / sizeof(PreloadTypes[0])))

// BW1W120 00c02980
static long PreloadIndex = 0;
// BW1W120 00d4ebf4
static bool32_t DebugDrawFireEffects = false;
// BW1W120 00d4ebf8
static float TimerFraction = 0.0f;
// BW1W120 00d4ebfc
static long TimerCount = 0;

// BW1W120 006722a0 BW1M119 013e69f0
void PSysUtilityPSys::InitialiseOneTimeOnly() {}

// BW1W120 006722b0 BW1M119 013e69b0
void PSysUtilityPSys::CloseOneTimeOnly() {}

// BW1W120 0068ea00 BW1M119 0109fc40
void GJPSysInterface::InitFileNames()
{
	if (FileNamesInitialised)
		return;
	for (int i = 0; i < PARTICLE_TYPE_LAST; i++)
		FileNames[i] = "";
	FileNames[PARTICLE_TYPE_LEAVES] = PSYS_FILE_DATA_PATH "SF_Forest.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING] = PSYS_FILE_DATA_PATH "SF_LightningStormPush.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT] = PSYS_FILE_DATA_PATH "SF_LightningBolt.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionSingle.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_ONE] = PSYS_FILE_DATA_PATH "SF_BeamExplosionMany.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_ONE_PU_TWO] = PSYS_FILE_DATA_PATH "SF_BeamExplosionLoads.txt";
	FileNames[PARTICLE_TYPE_EXPLOSION_CITADEL] = PSYS_FILE_DATA_PATH "SF_BeamExplosionCitadel.txt";
	FileNames[PARTICLE_TYPE_WOOD] = PSYS_FILE_DATA_PATH "SF_Wood.txt";
	FileNames[PARTICLE_TYPE_WATER] = PSYS_FILE_DATA_PATH "SF_Water.txt";
	FileNames[PARTICLE_TYPE_WATER_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterPU1.txt";
	FileNames[PARTICLE_TYPE_WATER_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_WaterOnHolder.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND] = PSYS_FILE_DATA_PATH "SF_WaterInHand.txt";
	FileNames[PARTICLE_TYPE_WATER_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_WaterInHandPU1.txt";
	FileNames[PARTICLE_TYPE_MANA_PATH] = PSYS_FILE_DATA_PATH "SF_ManaPathNew.txt";
	FileNames[PARTICLE_TYPE_EXPLODE_OBJECT] = PSYS_FILE_DATA_PATH "SF_ExplodeObject.txt";
	FileNames[PARTICLE_TYPE_BELIEF_SPRITE] = PSYS_FILE_DATA_PATH "SF_BeliefSprite.txt";
	FileNames[PARTICLE_TYPE_TOWN_BELIEF] = PSYS_FILE_DATA_PATH "SF_TownBelief.txt";
	FileNames[PARTICLE_TYPE_SPELL_FAIL] = PSYS_FILE_DATA_PATH "SF_FailedApply.txt";
	FileNames[PARTICLE_TYPE_SPELL_SELECTION] = PSYS_FILE_DATA_PATH "SF_SpellSelection.txt";
	FileNames[PARTICLE_TYPE_GRIP_LANDSCAPE] = PSYS_FILE_DATA_PATH "SF_GripLandscape.txt";
	FileNames[PARTICLE_TYPE_MAGIC_OBJECT_CREATED] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated.txt";
	FileNames[PARTICLE_TYPE_CREATURE_GESTURE] = PSYS_FILE_DATA_PATH "SF_CreatureGestureChain.txt";
	FileNames[PARTICLE_TYPE_VILLAGER_TELEPORT] = PSYS_FILE_DATA_PATH "SF_TeleportVillager.txt";
	FileNames[PARTICLE_TYPE_CREATURE_TARGET] = PSYS_FILE_DATA_PATH "SF_CreatureTarget.txt";
	FileNames[PARTICLE_TYPE_CREATURE_CAST_VISUAL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureCast.txt";
	FileNames[PARTICLE_TYPE_GESTURE] = PSYS_FILE_DATA_PATH "SF_Gesture.txt";
	FileNames[PARTICLE_TYPE_KB_TEST] = PSYS_FILE_DATA_PATH "SF_Fireworks2.txt";
	FileNames[PARTICLE_TYPE_ON_FIRE] = PSYS_FILE_DATA_PATH "SF_OnFire.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX] = PSYS_FILE_DATA_PATH "SF_VolFX.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_VolFXArtifact.txt";
	FileNames[PARTICLE_TYPE_MAGIC_FX_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_VolFXCitadel.txt";
	FileNames[PARTICLE_TYPE_FIREBALL] = PSYS_FILE_DATA_PATH "SF_FireBallThrow.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_FireBallInHand.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_FireBallOnHolder.txt";
	FileNames[PARTICLE_TYPE_GESTURE_LOCAL] = PSYS_FILE_DATA_PATH "SF_GestureChain.txt";
	FileNames[PARTICLE_TYPE_HEAL_IN_HAND] = PSYS_FILE_DATA_PATH "SF_HealChakraInHand.txt";
	FileNames[PARTICLE_TYPE_HEAL_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_HealChakraOnHolder.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU.txt";
	FileNames[PARTICLE_TYPE_FIREBALL_PU_TWO] = PSYS_FILE_DATA_PATH "SF_FireBallThrowPU2.txt";
	FileNames[PARTICLE_TYPE_HEAL_PU_ONE] = PSYS_FILE_DATA_PATH "SF_HealChakraPU.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningStormInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU1.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningStormInHandPU2.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STORM_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningStormOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHand.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_LightningBoltOnHolder.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningStrike.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_SINGLE_STRIKE] = PSYS_FILE_DATA_PATH "SF_LightningSingleStrike.txt";
	FileNames[PARTICLE_TYPE_SHIELD] = PSYS_FILE_DATA_PATH "SF_DefenseSphere.txt";
	FileNames[PARTICLE_TYPE_SHIELD_IN_HAND] = PSYS_FILE_DATA_PATH "SF_DefenseSphereInHand.txt";
	FileNames[PARTICLE_TYPE_SHIELD_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_DefenseSphereOnHolder.txt";
	FileNames[PARTICLE_TYPE_PHYSICAL_SHIELD_FX] = PSYS_FILE_DATA_PATH "SF_PhysicalShieldFX.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltPUTwo.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_ONE] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUOne.txt";
	FileNames[PARTICLE_TYPE_LIGHTNING_BOLT_IN_HAND_PU_TWO] = PSYS_FILE_DATA_PATH "SF_LightningBoltInHandPUTwo.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_VORTEX] = PSYS_FILE_DATA_PATH "SF_TeleportVortex.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_TeleportOnHolder.txt";
	FileNames[PARTICLE_TYPE_TELEPORT_IN_HAND] = PSYS_FILE_DATA_PATH "SF_TeleportInHand.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OBJECT_MOVER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexObjectMover.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexLightMap.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_IN_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexInAfter.txt";
	FileNames[PARTICLE_TYPE_LANDSCAPE_VORTEX_OUT_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVortexOutAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_BEFORE] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoBefore.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_AFTER] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoAfter.txt";
	FileNames[PARTICLE_TYPE_VOLCANO_VORTEX_LIGHTMAP] = PSYS_FILE_DATA_PATH "SF_LandscapeVolcanoLightMap.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_PHYSICAL] = PSYS_FILE_DATA_PATH "SF_CreatureSpellGeneric.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItch.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_IN_HAND] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchInHand.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_ITCHY_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellItchOnHolder.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreeze.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_FREEZE_ON_HOLDER] = PSYS_FILE_DATA_PATH "SF_CreatureSpellFreezeOnHolder.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION] = PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassion.txt";
	FileNames[PARTICLE_TYPE_CREATURE_SPELL_COMPASSION_ON_HOLDER] =
		PSYS_FILE_DATA_PATH "SF_CreatureSpellCompassionOnHolder.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsSilver.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_BRONZE_GLINTS] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightGlintsBronze.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_GOLD_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveGold.txt";
	FileNames[PARTICLE_TYPE_SCRIPT_HIGHLIGHT_SILVER_ACTIVE] = PSYS_FILE_DATA_PATH "SF_ScriptHighlightActiveSilver.txt";
	FileNames[PARTICLE_TYPE_STORM_CAST] = PSYS_FILE_DATA_PATH "SF_StormCast.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_FOOD_PICKUP_FISH] = PSYS_FILE_DATA_PATH "SF_MultiPickUpFoodFish.txt";
	FileNames[PARTICLE_TYPE_WOOD_PICKUP] = PSYS_FILE_DATA_PATH "SF_MultiPickUpWood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN_POISONED] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFoodPoisoned.txt";
	FileNames[PARTICLE_TYPE_WOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownWood.txt";
	FileNames[PARTICLE_TYPE_FOOD_PUTDOWN] = PSYS_FILE_DATA_PATH "SF_MultiPutDownFood.txt";
	FileNames[PARTICLE_TYPE_STEAM] = PSYS_FILE_DATA_PATH "SF_Steam.txt";
	FileNames[PARTICLE_TYPE_SMOKE] = PSYS_FILE_DATA_PATH "SF_Smoke.txt";
	FileNames[PARTICLE_TYPE_BONFIRE] = PSYS_FILE_DATA_PATH "SF_Bonfire.txt";
	FileNames[PARTICLE_TYPE_EVIL_SMOKE] = PSYS_FILE_DATA_PATH "SF_EvilSmoke.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM] = PSYS_FILE_DATA_PATH "SF_SimpleBeam.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_ON_CITADEL] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCitadel.txt";
	FileNames[PARTICLE_TYPE_MAGIC_BEAM_CREATURE_SWAP] = PSYS_FILE_DATA_PATH "SF_SimpleBeamCreatureSwap.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingCastEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainGood.txt";
	FileNames[PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL] = PSYS_FILE_DATA_PATH "SF_FlockFlyingRainEvil.txt";
	FileNames[PARTICLE_TYPE_FLOCK_GROUND_DUST] = PSYS_FILE_DATA_PATH "SF_FlockGroundDust.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES] = PSYS_FILE_DATA_PATH "SF_Butterflies.txt";
	FileNames[PARTICLE_TYPE_BUTTERFLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_ButterfliesOnObject.txt";
	FileNames[PARTICLE_TYPE_FLIES] = PSYS_FILE_DATA_PATH "SF_Flies.txt";
	FileNames[PARTICLE_TYPE_FLIES_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_FliesOnObject.txt";
	FileNames[PARTICLE_TYPE_OBJECT_APPEAR] = PSYS_FILE_DATA_PATH "SF_MagicObjectCreated2.txt";
	FileNames[PARTICLE_TYPE_PLAYER_ICON_FOUNTAIN] = PSYS_FILE_DATA_PATH "SF_PlayerIconFountain.txt";
	FileNames[PARTICLE_TYPE_BANG] = PSYS_FILE_DATA_PATH "SF_SmokeExplode.txt";
	FileNames[PARTICLE_TYPE_HIGHLIGHT_ON_OBJECT] = PSYS_FILE_DATA_PATH "SF_HighlightOnObject.txt";
	FileNames[PARTICLE_TYPE_BEAM_EXPLOSION_FX] = PSYS_FILE_DATA_PATH "SF_BeamExplosionFX.txt";
	FileNames[PARTICLE_TYPE_FLASH] = PSYS_FILE_DATA_PATH "SF_Flash.txt";
	FileNames[PARTICLE_TYPE_TICKER_TAPE] = PSYS_FILE_DATA_PATH "SF_TickerTape.txt";
	FileNames[PARTICLE_TYPE_FOREST_CREATED] = PSYS_FILE_DATA_PATH "SF_ForestCreated.txt";
	FileNames[PARTICLE_TYPE_SINGING_STONES_HEAL] = PSYS_FILE_DATA_PATH "SF_SingingStonesHeal.txt";
	FileNames[PARTICLE_TYPE_PILEFOOD_SPEEDUP] = PSYS_FILE_DATA_PATH "SF_SparklesFromObject.txt";
	FileNames[PARTICLE_TYPE_SPELLDISPENSER_VORTEX] = PSYS_FILE_DATA_PATH "SF_SpellDispenserVortex.txt";
	FileNames[PARTICLE_TYPE_SEE_THIS_BEAM] = PSYS_FILE_DATA_PATH "SF_SeeThisBeam.txt";
	FileNamesInitialised = true;
}

static void __stdcall LightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius)
{
	BW1_UNIMPLEMENTED("PSysGlobal lightning fork callback (fn_00693A80)");
}

// BW1W120 0068f750 BW1M119 01418710
void PSysGlobal::InitializeOneTimeOnly()
{
	if (!Noise::Initialised)
		Noise::ValueTabInit();
	GJPSysInterface::InitFileNames();
	LH3DStorm::g_forkcallback = LightningForkCallback;
	if (PSysUtilityPSys::Instance == NULL)
		PSysUtilityPSys::Instance = NEW(64) PSysUtilityPSys();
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
		while (PSysFileData::List != NULL)
		{
			delete PSysFileData::List;
		}
		delete instance;
		PSysUtilityPSys::Instance = NULL;
	}
}

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

// BW1W120 0068f240 BW1M119 01418ef0
void GJPSysInterface::LoadFileData(PARTICLE_TYPE type)
{
	if (type == PARTICLE_TYPE_NONE)
		return;
	GJPSysInterface::InitFileNames();
	const char* fileName = FileNames[type];
	if (fileName[0] == '\0')
		return;
	if (FileData[type] == NULL || ReloadFileData)
	{
		if (type != PARTICLE_TYPE_MAGICBALL)
		{
			FileData[type] = NEW(335) PSysFileData();
			FileData[type]->LoadFromFile(type, fileName);
		}
	}
	if (FileData[type] != NULL)
		FileData[type]->PreLoadData();
}

// BW1W120 0068f200 BW1M119 01419010
PSysFileData* GJPSysInterface::GetOrCreatePSysFileData(PARTICLE_TYPE type)
{
	InitFileNames();
	if (FileData[type] == NULL || ReloadFileData)
		LoadFileData(type);
	return FileData[type];
}

// BW1W120 0068f2f0 BW1M119 0109a710
GJPSysInterface* GJPSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                         const LHPoint& velocity, float strength,
                                         PSysInterface::NET_GAME_TYPE game_type)
{
	// BW1_NO_PSYS=1 lets a test run go on without particles, as the original does when a particle type has no file
	// data.
	static int noParticles = -1;
	if (noParticles < 0)
	{
		noParticles = getenv("BW1_NO_PSYS") != NULL;
		if (noParticles)
			fprintf(stderr, "BW1_NO_PSYS: particle systems are disabled\n");
	}
	if (noParticles)
		return NULL;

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

// BW1W120 00673690 BW1M119 01068bd0
void GJPSysInterface::Process(const PSysProcessInfo& info)
{
	Process(info, GGameInfo::Info.MillisecondsPerGameTurn);
}

// BW1W120 006736b0 BW1M119 01064210
uint32_t GJPSysInterface::Process(const PSysProcessInfo& info, unsigned long milliseconds)
{
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (manager->IsInState(closeDown) && manager->FileData->DeleteOnCloseDown)
		return 5;
	return manager->DoOneUpdate(info, milliseconds);
}

// BW1W120 00673700 BW1M119 0106aa20
void GJPSysInterface::Draw(bool draw_flag)
{
	Draw(GGame::g_game->TurnFraction, draw_flag);
}

// BW1W120 0068f540 BW1M119 inlined
void PSysGlobal::LoadNextFileData()
{
	if (PreloadIndex != PSYS_PRELOAD_COUNT && GGame::g_game->GetGameTurn() % PSYS_PRELOAD_INTERVAL == 0)
	{
		GJPSysInterface::LoadFileData(PreloadTypes[PreloadIndex]);
		PreloadIndex++;
	}
}

// BW1W120 0068f660 BW1M119 inlined
void PSysGlobal::ResetTimer()
{
	TimerFraction = 0.0f;
	TimerCount = 0;
}

// BW1W120 0068f680 BW1M119 inlined
void PSysGlobal::UpdateTimer()
{
	unsigned long elapsed = GGame::g_game->Paused ? 0 : LH3DTech::g_game_time_inc;
	TimerFraction += elapsed * PSYS_TIMER_TIME_SCALE / PSYS_TIMER_SECONDS_PER_TICK;
	if (TimerFraction > 1.0f)
	{
		do
		{
			TimerFraction -= 1.0f;
			TimerCount++;
		} while (TimerFraction > 1.0f);
	}
}

// BW1W120 0068f710 BW1M119 inlined
float PSysGlobal::GetTimerFraction()
{
	return TimerFraction;
}

// BW1W120 0068f720 BW1M119 inlined
float PSysGlobal::GetSecondsSinceTimerFraction(float fraction)
{
	float elapsed = TimerFraction <= fraction ? TimerFraction + 1.0f : TimerFraction;
	return (elapsed - fraction) * PSYS_TIMER_SECONDS_PER_TICK;
}

// BW1W120 0068f590 BW1M119 01091210
void PSysGlobal::GameLoopStart()
{
	if (RunGameLoop)
	{
		LoadNextFileData();
		UR_Lightning_CollectionData::ValidateAllTargets();
	}
}

// BW1W120 0068f5b0 BW1M119 01085520
void PSysGlobal::GameLoopEnd()
{
	if (RunGameLoop)
	{
		LandscapeVortex::ProcessAll();
		GJAnimVolFX::ProcessAll();
		PSysUtilityPSys::Instance->GameLoop();
		PSysSound::ProcessAll();
		PSysLightMaps::ProcessLightMaps();
	}
}

// BW1W120 0068f5e0 BW1M119 01031ea0
void PSysGlobal::DrawLoop()
{
	if (DebugDrawFireEffects)
		FireEffect::DebugDraw();
	PSysEditorInterface::Draw3D();
	if (RunDrawLoop)
	{
		GJAnimVolFX::DrawAll();
		UR_VolFXOnObject::AtomData::DrawAll();
		PSysUtilityPSys::Instance->DrawLoop();
		UR_GesturingRecognised::AtomData::DrawAllLightSheets();
		UR_LightSheetOnObject::AtomData::DrawAll();
		DisplayGestures::AddDrawingAll();
		UpdateTimer();
		DrawOffsetDecay::ProcessList();
		Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
		if (creature != NULL)
			creature->ReceiveSpell->DrawTargetGraphic();
	}
}

// BW1W120 0068f820 BW1M119 014185d0
void PSysGlobal::OnClearMap()
{
	ClearBeliefSprites();
	ClearSecondaryExplosions();
	ClearExplosions();
	ClearGestures();
	ClearObjectArcers();
	ClearLightningStrikes();
	DisplayGestures::OnClearMap();
	PSysUtilityPSys::Instance->Reset();
	DrawOffsetDecay::OnClearMap();
	PSysSound::ClearAll();
	GJAnimVolFX::Reset();
	SpriteBank::Reset();
	ResetTimer();
}
