
#include "PSysFileData.h"
#include "Game.h"            /* For GGame */
#include "GameInfo.h"        /* For GGameInfo */
#include "Interface.h"       /* For GInterface */
#include "InterfaceStatus.h" /* For GInterfaceStatus */
#include "JPSysInterface.h"
#include "ParticleCreator.h"
#include "PSysAtomCore.h"
#include "PSysUtilityPSys.h"
#include "Rand.h" /* For struct GRand */
#include "SpellEventInfo.h"
#include "Camera.h"      /* For GCamera */
#include "ControlHand.h" /* For CHand */
#include "Creature.h"    /* For Creature */
#include "Player.h"      /* For GPlayer */
#include "SpellSeed.h"
#include "SpellSeedInfo.h"
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "Landscape.h" /* For GLandscape */
#include "PSysBaseModifiers.h"
#include "PSysEvents.h"
#include "PSysGlobal.h"
#include "PSysProcessInfo.h"
#include "Spell.h"
#include "MagicInfo.h"
#include "PSysManager.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

#define PSYS_FILE_DATA_MAX_GROUPS           25
#define PSYS_CAMERA_FORWARD_MIN_LENGTH_2    0.0001f
#define PSYS_MILLISECONDS_TO_SECONDS        0.001f
#define PSYS_MANAGER_ALIVE                  1
#define PSYS_MANAGER_FINISHED               5
#define PSYS_RAND_R3_RANGE                  2.0f
#define PSYS_MODIFIER_CREATES_ATOMS         4
#define PSYS_MODIFIER_CREATES_OR_EMITS      6
#define PSYS_UTILITY_PICKUP_LIFETIME        60.0f
#define PSYS_UTILITY_GESTURE_DISTANCE_COUNT 4
#define INTERFACE_FLAGS_SPELL_SEED_APPLY    8
#define GESTURE_IMMERSION_ITERATIONS        0x80000000

static const float GestureDistances[PSYS_UTILITY_GESTURE_DISTANCE_COUNT] = {0.0f, 50.0f, 500.0f, 1500.0f};
static const float GestureScales[PSYS_UTILITY_GESTURE_DISTANCE_COUNT] = {0.2f, 1.0f, 1.0f, 1.5f};

PSysUtilityPSys* PSysUtilityPSys::Instance;

long SpellTargets::GetNumObjects()
{
	return Objects.GetSize();
}

unsigned long PSysFileData::GetMaxGroups()
{
	return ARRAY_SIZE(Groups);
}

void PSysFileData::SetMaxGroups(unsigned long max_groups) {}

uint32_t PSysManager::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_MANAGER;
}

GPlayer* PSysManager::GetPlayer()
{
	return Player;
}

char* PSysManager::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

// BW1W120 005cef50
static bool SpellSeedInHandReady(GInterface* iface)
{
	SpellSeed* seed = iface->GetSpellSeedInHand();
	return seed != NULL && seed->DrawnInHand && seed->CastMagicType == MAGIC_TYPE_NONE && seed->Icon.Get() != NULL;
}

// BW1W120 005cf200
static bool SpellSeedInHandApplying(GInterface* iface)
{
	return iface->GetSpellSeedInHand() != NULL && (iface->flags.LockGameTurn & INTERFACE_FLAGS_SPELL_SEED_APPLY);
}

// BW1W120 005cf1c0
static bool HandReadyForObject(GInterface* iface)
{
	iface->SpellSelectionActive = iface->SpellSelectionActive && iface->status->IsHandReadyForObject();
	return iface->SpellSelectionActive;
}

// BW1W120 005cefb0
static bool LeashStillOn(GInterface* iface)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL || (!iface->SelectingLeashType && creature->GetInterfaceStatusLeashOn() != iface->status))
	{
		iface->LeashSelectionActive = false;
	}
	return iface->LeashSelectionActive;
}

static PSysInterface* CreatePSys(PARTICLE_TYPE type, PSysInterface::NET_GAME_TYPE game_type, bool set_player)
{
	PSysInterface* psys =
		GJPSysInterface::Create(NULL, type, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f), 1.0f, game_type);
	if (psys != NULL && set_player)
		psys->SetPlayer(GGame::g_game->MyPlayer());
	return psys;
}

static void ResetPSys(PSysInterface*& psys)
{
	delete psys;
	psys = NULL;
}

static void DrawPSys(PSysInterface* psys)
{
	if (psys != NULL)
		psys->Draw(true);
}

// Runs a particle system that only needs the game turn to advance; true once it has finished.
static bool ProcessPSys(PSysInterface* psys, unsigned long milliseconds)
{
	PSysProcessInfo info;
	return psys->Process(info, milliseconds) == PSYS_MANAGER_FINISHED;
}

PSysUtilityPSys::~PSysUtilityPSys()
{
	Reset();
	while (PSysFileData::List.First != NULL)
	{
		delete PSysFileData::List.First;
	}
}

// BW1W120 00671110
PSysInterface* PSysUtilityPSys::GetOrCreateLocalGesturePSys()
{
	if (LocalGesturePSys == NULL)
		LocalGesturePSys = CreatePSys(PARTICLE_TYPE_GESTURE_LOCAL, PSysInterface::NET_GAME_TYPE_LOCAL, true);
	return LocalGesturePSys;
}

// BW1W120 00671260
PSysInterface* PSysUtilityPSys::GetOrCreateGesturePSys()
{
	if (GesturePSys == NULL)
		GesturePSys = CreatePSys(PARTICLE_TYPE_GESTURE, PSysInterface::NET_GAME_TYPE_LOCAL, true);
	return GesturePSys;
}

// BW1W120 006716d0
PSysInterface* PSysUtilityPSys::GetOrCreateFirePSys()
{
	if (FirePSys == NULL)
		FirePSys = CreatePSys(PARTICLE_TYPE_ON_FIRE, PSysInterface::NET_GAME_TYPE_GAME, false);
	return FirePSys;
}

// BW1W120 006718e0
PSysInterface* PSysUtilityPSys::GetOrCreateExplodeObjectPSys()
{
	if (ExplodeObjectPSys == NULL)
		ExplodeObjectPSys = CreatePSys(PARTICLE_TYPE_EXPLODE_OBJECT, PSysInterface::NET_GAME_TYPE_LOCAL, false);
	return ExplodeObjectPSys;
}

// BW1W120 00671970
PSysInterface* PSysUtilityPSys::GetOrCreateLightningStrikePSys()
{
	if (LightningStrikePSys == NULL)
		LightningStrikePSys = CreatePSys(PARTICLE_TYPE_LIGHTNING_STRIKE, PSysInterface::NET_GAME_TYPE_GAME, false);
	return LightningStrikePSys;
}

// BW1W120 00671ad0
PSysInterface* PSysUtilityPSys::GetOrCreateSpellPointPSys()
{
	if (SpellPointPSys == NULL)
		SpellPointPSys = CreatePSys(PARTICLE_TYPE_MANA_PATH, PSysInterface::NET_GAME_TYPE_LOCAL, false);
	return SpellPointPSys;
}

// BW1W120 00671c30
PSysInterface* PSysUtilityPSys::GetOrCreateBeliefSpritePSys()
{
	if (BeliefSpritePSys == NULL)
		BeliefSpritePSys = CreatePSys(PARTICLE_TYPE_BELIEF_SPRITE, PSysInterface::NET_GAME_TYPE_LOCAL, true);
	return BeliefSpritePSys;
}

// BW1W120 006711d0
PSysInterface* PSysUtilityPSys::GetOrCreateSpellSelectionPSys()
{
	if (SpellSelectionPSys == NULL)
		SpellSelectionPSys = CreatePSys(PARTICLE_TYPE_SPELL_SELECTION, PSysInterface::NET_GAME_TYPE_LOCAL, false);
	return SpellSelectionPSys;
}

// BW1W120 006711b0
void PSysUtilityPSys::ResetLocalGesturePSys()
{
	ResetPSys(LocalGesturePSys);
	LocalGestureActive = false;
}

// BW1W120 00671300
void PSysUtilityPSys::ResetGesturePSys()
{
	ResetPSys(GesturePSys);
}

// BW1W120 00671690
void PSysUtilityPSys::ResetFirePSys()
{
	ResetPSys(FirePSys);
}

// BW1W120 006718c0
void PSysUtilityPSys::ResetExplodeObjectPSys()
{
	ResetPSys(ExplodeObjectPSys);
}

// BW1W120 00671950
void PSysUtilityPSys::ResetLightningStrikePSys()
{
	ResetPSys(LightningStrikePSys);
}

// BW1W120 00671ab0
void PSysUtilityPSys::ResetSpellPointPSys()
{
	ResetPSys(SpellPointPSys);
}

// BW1W120 00671c10
void PSysUtilityPSys::ResetBeliefSpritePSys()
{
	ResetPSys(BeliefSpritePSys);
}

// BW1W120 00671240
void PSysUtilityPSys::ResetSpellSelectionPSys()
{
	ResetPSys(SpellSelectionPSys);
	SpellSelectionActive = false;
}

// BW1W120 00671320
void PSysUtilityPSys::ResetPutdownPSys()
{
	ResetPSys(PutdownPSys);
}

// BW1W120 006714d0
void PSysUtilityPSys::ResetPickupPSys()
{
	ResetPSys(PickupPSys);
}

// BW1W120 006715f0
void PSysUtilityPSys::CreatePickupPSys(PSysGlobal::PICKUP_TYPE type)
{
	ResetPickupPSys();
	PARTICLE_TYPE particle_type;
	switch (type)
	{
	case PSysGlobal::PICKUP_TYPE_POISONED_FOOD:
		particle_type = PARTICLE_TYPE_FOOD_PICKUP_POISONED;
		break;
	case PSysGlobal::PICKUP_TYPE_WOOD:
		particle_type = PARTICLE_TYPE_WOOD_PICKUP;
		break;
	case PSysGlobal::PICKUP_TYPE_FOOD_FISH:
		particle_type = PARTICLE_TYPE_FOOD_PICKUP_FISH;
		break;
	default:
		particle_type = PARTICLE_TYPE_FOOD_PICKUP;
		break;
	}
	PickupPSys = CreatePSys(particle_type, PSysInterface::NET_GAME_TYPE_LOCAL, false);
}

// BW1W120 00671420
GJPSysInterface* PSysUtilityPSys::CreatePutdownPSys(RESOURCE_TYPE type, bool poisoned, float scale)
{
	ResetPutdownPSys();
	PARTICLE_TYPE particle_type;
	if (type != RESOURCE_TYPE_FOOD)
		particle_type = PARTICLE_TYPE_WOOD_PUTDOWN;
	else
		particle_type = poisoned ? PARTICLE_TYPE_FOOD_PUTDOWN_POISONED : PARTICLE_TYPE_FOOD_PUTDOWN;
	PutdownPSys = CreatePSys(particle_type, PSysInterface::NET_GAME_TYPE_LOCAL, false);
	PutdownLifetime = scale;
	PutdownPosition = GGame::g_game->MyInterface()->hand.Get()->position;
	return static_cast<GJPSysInterface*>(PutdownPSys);
}

// BW1W120 00671740
void PSysUtilityPSys::ProcessFirePSys(unsigned long milliseconds)
{
	PSysInterface* psys = GetOrCreateFirePSys();
	if (psys != NULL && ProcessPSys(psys, milliseconds))
		ResetFirePSys();
}

// BW1W120 006717f0
void PSysUtilityPSys::ProcessExplodeObjectPSys()
{
	PSysInterface* psys = GetOrCreateExplodeObjectPSys();
	if (psys != NULL && ProcessPSys(psys, GGameInfo::Info.MillisecondsPerGameTurn))
		ResetExplodeObjectPSys();
}

// BW1W120 006719e0
void PSysUtilityPSys::ProcessLightningStrikePSys()
{
	PSysInterface* psys = GetOrCreateLightningStrikePSys();
	if (psys != NULL && ProcessPSys(psys, GGameInfo::Info.MillisecondsPerGameTurn))
		ResetLightningStrikePSys();
}

// BW1W120 00671b40
void PSysUtilityPSys::ProcessSpellPointPSys()
{
	PSysInterface* psys = GetOrCreateSpellPointPSys();
	if (psys != NULL && ProcessPSys(psys, GGameInfo::Info.MillisecondsPerGameTurn))
		ResetSpellPointPSys();
}

// BW1W120 00671cd0
void PSysUtilityPSys::ProcessBeliefSpritePSys()
{
	PSysInterface* psys = GetOrCreateBeliefSpritePSys();
	if (psys != NULL && ProcessPSys(psys, GGameInfo::Info.MillisecondsPerGameTurn))
		ResetBeliefSpritePSys();
}

// BW1W120 00672100
void PSysUtilityPSys::ProcessGesturePSys()
{
	PSysInterface* psys = GetOrCreateGesturePSys();
	if (psys != NULL && ProcessPSys(psys, GGameInfo::Info.MillisecondsPerGameTurn))
		ResetGesturePSys();
}

// BW1W120 006721b0
void PSysUtilityPSys::GameLoop()
{
	ProcessExplodeObjectPSys();
	if (PSysGlobal::ProcessFire)
		ProcessFirePSys(GGameInfo::Info.MillisecondsPerGameTurn);
	if (PSysGlobal::ProcessManaPath)
	{
		ProcessSpellPointPSys();
		if (PSysGlobal::ProcessManaPath)
			ProcessBeliefSpritePSys();
	}
	if (PSysGlobal::ProcessGesture)
		ProcessGesturePSys();
	ProcessLightningStrikePSys();
}

// BW1W120 00671340
void PSysUtilityPSys::ProcessPutdownPSys()
{
	if (PutdownPSys == NULL)
		return;
	PSysProcessInfo info;
	info.GesturePosition = PutdownPosition;
	if (static_cast<GJPSysInterface*>(PutdownPSys)->manager->Age <= PutdownLifetime)
	{
		unsigned long milliseconds = max(LH3DTech::g_game_time_inc, 1);
		if (PutdownPSys->Process(info, milliseconds) != PSYS_MANAGER_FINISHED)
		{
			PutdownPSys->Draw(1.0f, true);
			return;
		}
	}
	ResetPutdownPSys();
}

// BW1W120 006714f0
void PSysUtilityPSys::ProcessPickupPSys()
{
	if (PickupPSys == NULL)
		return;
	PSysProcessInfo info;
	info.GesturePosition = GGame::g_game->MyInterface()->hand.Get()->position;
	if (static_cast<GJPSysInterface*>(PickupPSys)->manager->Age <= PSYS_UTILITY_PICKUP_LIFETIME)
	{
		unsigned long milliseconds = max(LH3DTech::g_game_time_inc, 1);
		if (PickupPSys->Process(info, milliseconds) != PSYS_MANAGER_FINISHED)
		{
			PickupPSys->Draw(1.0f, true);
			return;
		}
	}
	ResetPickupPSys();
}

// BW1W120 00671da0
void PSysUtilityPSys::DrawGesturePSys()
{
	GInterface* iface = GGame::g_game->MyInterface();
	CHand*      hand = iface->hand.Get();
	if (hand == NULL)
		return;
	DrawPSys(GesturePSys);

	unsigned long  milliseconds = LH3DTech::g_game_time_inc;
	PSysInterface* local = GetOrCreateLocalGesturePSys();
	if (local != NULL)
	{
		if (milliseconds > 0)
		{
			bool previous = LocalGestureActive;
			bool active = iface->flags.RSystemInProgress || SpellSeedInHandReady(iface) ||
			              SpellSeedInHandApplying(iface) || GInterface::ForceGestureTrail || HandReadyForObject(iface);
			if (!active)
			{
				Object* held = iface->status->GetFirstObjectInCurrentHand();
				if (held != NULL)
				{
					SpellSeed* seed = held->IsSpellSeed();
					active = seed != NULL && seed->GetSpellSeedInfo()->CastGesture == GESTURE_TYPE_CIRCLE;
				}
			}
			LocalGestureActive = active;
			if (active != previous)
			{
				if (active)
					iface->StartImmersion(IMMERSION_EFFECT_TYPE_GESTURE_TRAIL, GESTURE_IMMERSION_ITERATIONS);
				else
					iface->StopImmersion(IMMERSION_EFFECT_TYPE_GESTURE_TRAIL);
			}

			PSysProcessInfo info;
			info.GesturePosition = hand->position;
			info.Strength = 1.0f;
			info.Active = active;

			float scale = 1.0f;
			if (active)
			{
				float distance = GGame::g_game->GetCamera()->GetDistance(hand->position);
				if (distance <= GestureDistances[0])
				{
					scale = GestureScales[0];
				}
				else if (distance >= GestureDistances[PSYS_UTILITY_GESTURE_DISTANCE_COUNT - 1])
				{
					scale = GestureScales[PSYS_UTILITY_GESTURE_DISTANCE_COUNT - 1];
				}
				else
				{
					long segment = 0;
					while (distance > GestureDistances[segment + 1])
						segment++;
					float fraction = (distance - GestureDistances[segment]) /
					                 (GestureDistances[segment + 1] - GestureDistances[segment]);
					scale = GestureScales[segment] + (GestureScales[segment + 1] - GestureScales[segment]) * fraction;
				}
			}
			local->SetMagnitude(hand->DistanceScale * scale);
			local->Process(info, milliseconds);
		}
		local->Draw(1.0f, true);
	}

	PSysInterface* selection = GetOrCreateSpellSelectionPSys();
	if (selection != NULL)
	{
		if (milliseconds > 0)
		{
			bool previous = SpellSelectionActive;
			bool active = HandReadyForObject(iface) || LeashStillOn(iface);
			SpellSelectionActive = active;
			if (active != previous)
			{
				if (active)
					iface->StartImmersion(IMMERSION_EFFECT_TYPE_SPELL_CRACKLE, GESTURE_IMMERSION_ITERATIONS);
				else
					iface->StopImmersion(IMMERSION_EFFECT_TYPE_SPELL_CRACKLE);
			}
			PSysProcessInfo info;
			info.GesturePosition = hand->position;
			info.Strength = hand->DistanceScale;
			info.Active = active;
			selection->Process(info, milliseconds);
		}
		selection->Draw(1.0f, true);
	}
}

// BW1W120 00672210
void PSysUtilityPSys::DrawLoop()
{
	DrawPSys(FirePSys);
	ProcessPickupPSys();
	ProcessPutdownPSys();
	DrawPSys(ExplodeObjectPSys);
	DrawPSys(SpellPointPSys);
	DrawPSys(BeliefSpritePSys);
	DrawPSys(LightningStrikePSys);
	DrawGesturePSys();
}

// BW1W120 00672250
void PSysUtilityPSys::Reset()
{
	ResetFirePSys();
	ResetPickupPSys();
	ResetPutdownPSys();
	ResetLocalGesturePSys();
	ResetGesturePSys();
	ResetLightningStrikePSys();
	ResetSpellPointPSys();
	ResetBeliefSpritePSys();
	ResetSpellSelectionPSys();
	ResetExplodeObjectPSys();
}

static bool IsThereAModifierOfType(PSysManager* manager, long flags)
{
	for (LHLinkedNode<AtomCollection*>* node = manager->Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsThereAModifierOfType(flags))
		{
			return true;
		}
	}
	return false;
}

static bool IsFinished(PSysManager* manager)
{
	if (manager->NumAtoms == 0)
	{
		unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
		if (manager->IsInState(closeDown) && !IsThereAModifierOfType(manager, PSYS_MODIFIER_CREATES_ATOMS))
		{
			return true;
		}
		if (!IsThereAModifierOfType(manager, PSYS_MODIFIER_CREATES_OR_EMITS))
		{
			return true;
		}
	}
	float maxAge = manager->FileData->MaxSpellAge;
	return maxAge > 0.0f && maxAge < manager->Age;
}

// BW1W120 00672990 BW1M119 013e5c40
static float NoFunction(float range)
{
	return 0.0f;
}

// BW1W120 006729a0 BW1M119 013e5c10
static long NoFunction(long range)
{
	return 0;
}

static uint32_t UpdateOnce(PSysManager* manager, const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (manager->UseGameRand)
	{
		PSysManager::FloatRandFunction = PSysManager::FloatRand;
		PSysManager::RandFunction = PSysManager::Rand;
	}
	else
	{
		PSysManager::FloatRandFunction = PSysManager::LocalFloatRand;
		PSysManager::RandFunction = PSysManager::LocalRand;
	}
	manager->ProcessInfo = info;
	LHPoint& forward = manager->ProcessInfo.CameraForwardUnitVector;
	forward.y = 0.0f;
	if (forward.x * forward.x + forward.y * forward.y + forward.z * forward.z < PSYS_CAMERA_FORWARD_MIN_LENGTH_2)
	{
		forward.x = 1.0f;
	}
	if (info.Active)
	{
		manager->State |= PSYS_MANAGER_STATE_ENABLED;
	}
	else
	{
		manager->State &= ~PSYS_MANAGER_STATE_ENABLED;
	}
	manager->Targets.Update();
	PSysManager::TimeStep = (float)milliseconds * PSYS_MILLISECONDS_TO_SECONDS;
	PSysManager::OneOverTimeStep = 1.0f / PSysManager::TimeStep;
	for (LHLinkedNode<FloatProvider*>* node = manager->FileData->FloatProviders.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		node->payload->UpdateParams(manager);
	}
	for (LHLinkedNode<AtomCollection*>* collection_node = manager->Collections.GetStart(); collection_node != NULL;
	     collection_node = collection_node->next.Get())
	{
		collection_node->payload->ApplyModifiers();
	}
	for (LHLinkedNode<AtomCollection*>* draw_node = manager->Collections.GetStart(); draw_node != NULL;
	     draw_node = draw_node->next.Get())
	{
		draw_node->payload->CalculateDrawPos(NULL);
	}
	manager->field_0x78 = manager->ProcessInfo.GesturePosition;
	manager->Age += PSysManager::TimeStep;
	uint32_t result = IsFinished(manager) ? PSYS_MANAGER_FINISHED : PSYS_MANAGER_ALIVE;
	PSysManager::FloatRandFunction = NoFunction;
	PSysManager::RandFunction = NoFunction;
	return result;
}

// BW1W120 00673300 BW1M119 01058e80
uint32_t PSysManager::DoOneUpdate(const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (field_0xad)
	{
		UpdateOnce(this, info, milliseconds);
		field_0xad = false;
	}
	return UpdateOnce(this, info, milliseconds);
}

void PSysUtilityPSys::InitialiseOneTimeOnly() {}

void PSysUtilityPSys::CloseOneTimeOnly() {}

// BW1W120 006723b0 BW1M119 013e6490
void PersistentOwner::Clear()
{
	LHLinkedNode<Persistent*>* node;
	while ((node = Objects.GetStart()) != NULL)
	{
		Persistent* object = node->payload;
		delete object;
		Objects.Remove(object);
	}
}

// BW1W120 00672410 BW1M119 013e7ec0
void PersistentOwner::DefineProperties(PropertyList* list) {}

// BW1W120 00672420 BW1M119 013e6910
PersistentOwner::~PersistentOwner()
{
	Clear();
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info)
{
	return Process(info, GGameInfo::Info.MillisecondsPerGameTurn);
}

uint32_t GJPSysInterface::Process(const PSysProcessInfo& info, unsigned long milliseconds)
{
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (manager->IsInState(closeDown) && manager->FileData->DeleteOnCloseDown)
		return 5;
	return manager->DoOneUpdate(info, milliseconds);
}

void GJPSysInterface::Draw(bool draw_flag)
{
	Draw(GGame::g_game->TurnFraction, draw_flag);
}

GJDoubleLinkList<PSysFileData> PSysFileData::List;

PSysFileData::PSysFileData() : PersistentOwner(NULL)
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		Groups[group].TransformHierarchy = 0;
		Groups[group].InitiallyCreated = false;
	}
	Previous = NULL;
	Next = List.First;
	if (List.First != NULL)
	{
		List.First->Previous = this;
	}
	List.First = this;
	List.Count++;
	ParticleType = PARTICLE_TYPE_NONE;
	DeleteOnCloseDown = true;
	MaxSpellAge = -1.0f;
}

// BW1W120 006724b0 BW1M119 013e63a0
PSysFileData::~PSysFileData()
{
	Clear();
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		List.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	List.Count--;
}

// BW1W120 00672620 BW1M119 013e5f70
void PSysFileData::OnLoaded()
{
	for (LHLinkedNode<Persistent*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
	{
		Persistent* object = node->payload;
		if (AtomCollectionModifier* modifier = dynamic_cast<AtomCollectionModifier*>(object))
		{
			Groups[modifier->Group].Modifiers.Add(modifier);
		}
		else if (FloatProvider* provider = dynamic_cast<FloatProvider*>(object))
		{
			FloatProviders.Add(provider);
		}
		else if (ParticleCreator* creator = dynamic_cast<ParticleCreator*>(object))
		{
			ParticleCreators.Add(creator);
		}
		else if (TEventCondition* condition = dynamic_cast<TEventCondition*>(object))
		{
			EventConditions.Add(condition);
		}
	}
}

// BW1W120 00672860 BW1M119 013e5c70
void PSysFileData::Clear()
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		Groups[group].Modifiers.RemoveAll();
	}
	ParticleCreators.RemoveAll();
	FloatProviders.RemoveAll();
	EventConditions.RemoveAll();
}

void PSysFileData::PreLoadData()
{
	for (LHLinkedNode<ParticleCreator*>* node = ParticleCreators.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->PreLoadData();
	}
}

bool PSysFileData::GetInitiallyCreated(unsigned long group)
{
	return Groups[group].InitiallyCreated;
}

void PSysFileData::SetInitiallyCreated(unsigned long group, bool initially_created)
{
	Groups[group].InitiallyCreated = initially_created;
}

bool PSysFileData::GetTransformHierarchy(unsigned long group)
{
	return Groups[group].TransformHierarchy == PSYS_FILE_DATA_TRANSFORM_HIERARCHY;
}

// BW1W120 006725f0 BW1M119 013e61c0
void PSysFileData::SetTransformHierarchy(unsigned long group, bool transform_hierarchy)
{
	Groups[group].TransformHierarchy = transform_hierarchy ? PSYS_FILE_DATA_TRANSFORM_HIERARCHY : 0;
}

// BW1W120 00670b10 BW1M119 0107f5e0
bool TEventCondition::TestConditionOnAtom(AtomCore* core)
{
	if (ConditionAlwaysTrueForCollection())
	{
		return ConditionTrueForAtom(core) != InvertResponse;
	}
	return ConditionTrueForCollection(core->Collection) != InvertResponse;
}

static void ConvertTargetObjectToPoint(GameThingWithPos* object, LHPoint* point)
{
	if (object != NULL)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, *point);
	}
}

void SpellTargets::AddTarget(GameThing* target)
{
	GTPointer<GameThing> pointer;
	pointer.GameTurnValidated = GGame::g_game->GetGameTurn();
	pointer.Pointer = target;
	Objects.PushBack(pointer);
}

void SpellTargets::AddTarget(const LHPoint& point)
{
	Points.PushBack(point);
}

void SpellTargets::Update()
{
	long index = 0;
	while (index < Objects.GetSize())
	{
		GTPointer<GameThing>& target = Objects[index];
		if (target.Pointer == NULL || target.Pointer->IsAvailable() == 1)
		{
			target.GameTurnValidated = GGame::g_game->GetGameTurn();
			index++;
		}
		else
		{
			Objects.RemoveAt(index);
		}
	}
}

// BW1W120 00670e30 BW1M119 013e7b60
void SpellTargets::GetNext(LHPoint* point)
{
	long size = GetSize();
	if (size == 0)
	{
		*point = LHPoint(0.0f, 0.0f, 0.0f);
		return;
	}
	CurrentTarget = (CurrentTarget + 1) % size;
	if (CurrentTarget < Points.GetSize())
	{
		*point = Points[CurrentTarget];
		return;
	}
	GameThing* object = Objects[CurrentTarget - Points.GetSize()].Pointer;
	ConvertTargetObjectToPoint(dynamic_cast<GameThingWithPos*>(object), point);
}

// BW1W120 00670f00 BW1M119 013e7a20
void SpellTargets::TakeTarget(LHPoint* point)
{
	if (GetSize() == 0)
	{
		*point = LHPoint(0.0f, 0.0f, 0.0f);
		return;
	}
	if (Points.GetSize() > 0)
	{
		*point = Points[Points.GetSize() - 1];
		Points.Size--;
		return;
	}
	if (Objects.GetSize() > 0)
	{
		GameThing* object = Objects[Objects.GetSize() - 1].Pointer;
		Objects.Size--;
		ConvertTargetObjectToPoint(dynamic_cast<GameThingWithPos*>(object), point);
	}
}

// BW1W120 00671030 BW1M119 013e7960
GameThingWithPos* SpellTargets::TakeTargetObject()
{
	GameThing* object = NULL;
	if (Objects.GetSize() > 0)
	{
		object = Objects[Objects.GetSize() - 1].Pointer;
		Objects.Size--;
	}
	return dynamic_cast<GameThingWithPos*>(object);
}

GameThing* SpellTargets::TakeTargetGameThing()
{
	if (Objects.GetSize() == 0)
	{
		return NULL;
	}
	GTPointer<GameThing> object = Objects[Objects.GetSize() - 1];
	Objects.Size--;
	return object.Pointer;
}

// BW1W120 00671080 BW1M119 013e7800
GameThingWithPos* SpellTargets::GetTargetObject()
{
	GameThing* object = NULL;
	if (Objects.GetSize() > 0)
	{
		object = Objects[Objects.GetSize() - 1].Pointer;
	}
	return dynamic_cast<GameThingWithPos*>(object);
}

// BW1W120 006710b0 BW1M119 013e7780
long SpellTargets::GetSize()
{
	return Objects.GetSize() + Points.GetSize();
}

// BW1W120 006710d0 BW1M119 013e7620
long SpellTargets::GetNumPoints()
{
	return Points.GetSize();
}

float PSysManager::TimeStep = 0.0f;
float PSysManager::OneOverTimeStep = 0.0f;

float (*PSysManager::FloatRandFunction)(float range);
long (*PSysManager::RandFunction)(long range);

float PSysManager::PSysFloatRand(float range)
{
	return FloatRandFunction(range);
}

float PSysManager::PSysFloatRand(float min, float max)
{
	return FloatRandFunction(max - min) + min;
}

// BW1W120 006729f0 BW1M119 0101d3f0
void PSysManager::PSysRandR3(LHPoint* point)
{
	do
	{
		point->x = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
		point->y = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
		point->z = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
	} while ((point->z * point->z + point->y * point->y) + point->x * point->x > 1.0f);
}

// BW1W120 00672c10 BW1M119 013e5670
PSysManager::PSysManager()
	: NumAtoms(0), Player(NULL), Origin(0.0f, 0.0f, 0.0f), Alpha(0xff), Age(0.0f), State(0),
	  field_0x78(0.0f, 0.0f, 0.0f), InitialVelocity(0.0f, 0.0f, 0.0f), InitialDirection(0.0f, 0.0f, 0.0f),
	  InitialSpeed(0.0f), Magnitude(0.0f), CloseDownAge(0.0f), OwnerSpell(NULL), UseGameRand(true), field_0xad(true),
	  UseZSorter(false), field_0xaf(0), DrawInterpolation(0.0f), FileData(NULL)
{
}

// BW1W120 00672ce0 BW1M119 01008520
PSysManager::PSysManager(const PSysFileData& file_data)
	: NumAtoms(0), Player(NULL), Origin(0.0f, 0.0f, 0.0f), Alpha(0xff), Age(0.0f), State(0),
	  field_0x78(0.0f, 0.0f, 0.0f), InitialVelocity(0.0f, 0.0f, 0.0f), InitialDirection(0.0f, 0.0f, 0.0f),
	  InitialSpeed(0.0f), Magnitude(0.0f), CloseDownAge(0.0f), OwnerSpell(NULL), UseGameRand(true), field_0xad(true),
	  UseZSorter(false), field_0xaf(0), DrawInterpolation(0.0f), FileData(const_cast<PSysFileData*>(&file_data))
{
}

long PSysManager::PSysRand(long range)
{
	return RandFunction(range);
}

class RandInit
{
public:
	// BW1W120 inlined BW1M119 null
	RandInit()
	{
		PSysManager::FloatRandFunction = NoFunction;
		PSysManager::RandFunction = NoFunction;
		Scale = 1.0f / GDATA_FLOAT_RAND_RANGE;
	}

	float Scale;
};

// BW1W120 00d4e0b8 BW1M119 0164e188
static RandInit rand_init;

void PSysManager::OnClearMap() {}

float PSysManager::FloatRand(float range)
{
	return GAME_RAND(1019, GDATA_FLOAT_RAND_RANGE) * rand_init.Scale * range;
}

long PSysManager::Rand(long range)
{
	return GAME_RAND(1024, range);
}

float PSysManager::LocalFloatRand(float range)
{
	return GRand::LocalRand(GDATA_FLOAT_RAND_RANGE) * rand_init.Scale * range;
}

long PSysManager::LocalRand(long range)
{
	return GRand::LocalRand(range);
}

PSysManager::~PSysManager()
{
	Collections.DeleteAll();
}

const LHPoint* PSysManager::GetOrigin() const
{
	return &Origin;
}

void PSysManager::SetOrigin(const LHPoint& origin)
{
	Origin = origin;
}

// BW1W120 00672e30 BW1M119 013e5200
void PSysManager::SetOriginAndMoveAllAtoms(const LHPoint& origin)
{
	if (origin.x == Origin.x && origin.y == Origin.y && origin.z == Origin.z)
	{
		return;
	}
	LHPoint offset(origin.x - Origin.x, origin.y - Origin.y, origin.z - Origin.z);
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->RecursiveMoveAllGlobalAtomsBy(offset);
	}
	Origin = origin;
}

// BW1W120 00672ec0 BW1M119 0109d500
void PSysManager::SetInitialVelocity(const LHPoint& velocity)
{
	InitialVelocity = velocity;
	InitialDirection = velocity;
	InitialSpeed = sqrtf((velocity.y * velocity.y + velocity.z * velocity.z) + velocity.x * velocity.x);
	if (InitialSpeed > PSYS_CAMERA_FORWARD_MIN_LENGTH_2)
	{
		InitialDirection *= 1.0f / InitialSpeed;
	}
	else
	{
		InitialDirection = LHPoint(1.0f, 0.0f, 0.0f);
		InitialSpeed = 0.0f;
	}
}

// BW1W120 00672ff0 BW1M119 010a2890
void PSysManager::SetState(const unsigned long& state)
{
	if (state == PSYS_MANAGER_STATE_CLOSE_DOWN && !IsInState(state))
	{
		CloseDownAge = Age;
		if (OwnerSpell != NULL && static_cast<Spell*>(OwnerSpell)->ClosedDown == 0)
		{
			static_cast<Spell*>(OwnerSpell)->CloseDown();
		}
	}
	State |= state;
}

bool PSysManager::IsInState(const unsigned long& state) const
{
	return (State & state) != 0;
}

// BW1W120 00673110 BW1M119 0109b110
AtomCollection* PSysManager::CreateCollection(long group, AtomCore* parent_atom)
{
	if (group == -1)
	{
		return NULL;
	}
	AtomCollection* collection = new (__FILE__, 0) AtomCollection(parent_atom, this, group);
	if (parent_atom == NULL && collection != NULL)
	{
		Collections.Add(collection);
	}
	return collection;
}

// BW1W120 00673180 BW1M119 013e4df0
AtomCollection* PSysManager::FindBaseCollection(long group)
{
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Group == group)
		{
			return node->payload;
		}
	}
	return NULL;
}

// BW1W120 006731b0 BW1M119 013e4d10
AtomCore* PSysManager::CreateAtomInBaseGroup(long group, long next_group)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_group);
	return core;
}

// BW1W120 006731f0 BW1M119 013e4c30
AtomCore* PSysManager::CreateAtomInBaseGroup(long group, const GJArray<long>& next_groups)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_groups);
	return core;
}

void PSysManager::Start()
{
	Age = 0.0f;
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		if (FileData->Groups[group].InitiallyCreated)
		{
			CreateCollection(group, NULL);
		}
	}
	SpellEventInfo info(SPELL_EVENT_TYPE_START, Origin);
	SpellEvent(info);
}

// BW1W120 006734c0 BW1M119 013e4b20
bool32_t PSysManager::SpellEvent(const SpellEventInfo& info) const
{
	if (OwnerSpell != NULL && PSysGlobal::ApplyLightningEffect)
	{
		return static_cast<Spell*>(OwnerSpell)->SpellEvent(info);
	}
	return PSysGlobal::SpellEventMode != 1;
}

bool PSysManager::GetNetUnsafeCanTakeCamera()
{
	return NetUnsafeIsMyInterfaceCasting();
}

// BW1W120 00673540 BW1M119 0101bb40
bool PSysManager::NetUnsafeIsMyInterfaceCasting()
{
	if (OwnerSpell == NULL)
	{
		return true;
	}
	return static_cast<Spell*>(OwnerSpell)->NetUnsafeIsMyInterfaceCasting() == 1;
}

// BW1W120 006735d0 BW1M119 inlined
LHPoint PSysManager::GetNetUnsafePos()
{
	return GGame::g_game->MyInterface()->hand.Get()->position;
}

// BW1W120 00673560 BW1M119 inlined
bool PSysManager::IsCreatureCasting()
{
	if (OwnerSpell == NULL)
	{
		return false;
	}
	return static_cast<Spell*>(OwnerSpell)->IsCreatureCasting() == 1;
}

// BW1W120 006735a0 BW1M119 inlined
bool PSysManager::IsScriptCasting()
{
	if (OwnerSpell == NULL)
	{
		return false;
	}
	return static_cast<Spell*>(OwnerSpell)->IsScriptCasting() == 1;
}

// BW1W120 00673580 BW1M119 013e4190
bool PSysManager::IsHumanPlayerCasting()
{
	if (OwnerSpell == NULL)
	{
		return false;
	}
	return static_cast<Spell*>(OwnerSpell)->IsHumanPlayerCasting() == 1;
}

void PSysManager::GetCurrentGesturePosn(LHPoint* pos)
{
	*pos = ProcessInfo.GesturePosition;
}

float PSysManager::GetCurrentGestureAngularVel()
{
	return ProcessInfo.GestureAngularVelocity;
}

float PSysManager::GetCurrentHeading()
{
	return atan2f(ProcessInfo.CameraForwardUnitVector.z, ProcessInfo.CameraForwardUnitVector.x);
}

void PSysManager::GetCurrentHeading(LHPoint* heading)
{
	*heading = ProcessInfo.CameraForwardUnitVector;
	heading->y = 0.0f;
}

long PSysManager::GetPowerUpLevel()
{
	if (OwnerSpell != NULL)
	{
		return static_cast<Spell*>(OwnerSpell)->GetMagicInfo()->PowerUpType;
	}
	return POWER_UP_TYPE_NONE;
}
