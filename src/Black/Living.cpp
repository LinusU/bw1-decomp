#include "MapCellConstants.h"

#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "Living.h"
#include "ReactionDoneWhen.h"

#include "ColourConstants.h" /* For White */
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "DataPath.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "Interface.h"
#include "ScriptedCamera.h"
#include "Game.h"
#include "GameInfo.h"
#include "Creature3D.h"
#include "Flock.h"
#include "FootpathNode.h"
#include "WorshipTotem.h"
#include "Global.h"
#include "PhysicsObject.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DWay.h>
#include <Lionhead/LH3DLib/development/RPFollow.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DObjectCollide.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <math.h>
#include <stdio.h>
#include "LivingInfo.h"
#include "GroupBehaviour.h"
#include "DanceGroup.h"
#include "Flock.h"
#include "Creature.h"
#include "CreaturePlanSettings.h"
#include "Footpath.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Rand.h"
#include "SoundTag.h"
#include "Reaction.h"
#include "Utils.h"
#include "Villager.h"
#include "Audio.h"
#include "EffectValues.h"
#include "MapCoordsMeters.h"
#include "ValueSpinner.h"
#include "WorshipSite.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 2223 ? (line) : (line) + 58)
#endif

const uint32_t NumTurnsToDieOver = 600;
const int16_t  NumTurnsDowned = 300;

// A table of names the original builds from two string tables; the source does not build them yet.
struct NamedEntry
{
	int32_t id;
	char    name[200];
	uint8_t flag;
	int32_t value;

	NamedEntry()
	{
		id = -1;
		name[0] = '\0';
	}
	~NamedEntry() {}
};

// BW1W120 00d23150
static NamedEntry LargeNameTable[255];
// BW1W120 00d20568
static NamedEntry SmallNameTable[53];

uint32_t LivingAction::StateDebugCount;
uint8_t  LivingAction::DebugStates[1000];
uint32_t LivingAction::StateCheckSum;
uint32_t LivingAction::PosCheckSum;
uint32_t LivingAction::DestPosCheckSum;
uint32_t LivingAction::DataCheckSum;
uint32_t LivingAction::ReactionCheckSum;

uint32_t DataForScriptRemind::GetSaveType()
{
	return GAME_THING_TYPE_DATA_FOR_SCRIPT_REMIND;
}

char* DataForScriptRemind::GetDebugText()
{
	return "DataForScriptRemind:";
}

DataForScriptRemind* DataForScriptRemind::Create()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP)
		return NULL;
	return NEW(2223) DataForScriptRemind;
}

// BW1W120 005ef1d0
void DataForScriptRemind::KeepThatInMind(Living* living)
{
	Target = living->target.Get();
	Goal = *living->GetDestPos();
	Villager* villager = dynamic_cast<Villager*>(living);
	if (villager == NULL)
		return;
	ReactionPos = villager->ReactionPos;
	ScriptWanderRadius = villager->ScriptWanderRadius;
	WanderArea = villager->WanderArea;
	MapCoords zero;
	zero.SetWholeX(0);
	zero.SetWholeZ(0);
	zero.altitude = 0.0f;
	if (zero == Goal && OverrideState != VILLAGER_STATE_SCRIPT_PLAY_ANIM)
		Goal = villager->Pos;
}

// BW1W120 005ef2a0
void DataForScriptRemind::RememberMe(Living* living)
{
	living->target = Target.Get();
	living->goal = Goal;
	Villager* villager = dynamic_cast<Villager*>(living);
	if (villager == NULL)
		return;
	villager->ReactionPos = ReactionPos;
	villager->ScriptWanderRadius = ScriptWanderRadius;
	villager->WanderArea = WanderArea;
}

// BW1W120 005ef360
bool32_t DataForScriptRemind::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
		return false;
	file.WritePtr((GameThing*)Target.Get());
	file.WriteIt(Goal);
	file.WriteIt(field_0x24);
	file.WriteIt(ReactionPos);
	file.WriteIt(ScriptWanderRadius);
	file.WriteIt(WanderArea.x);
	file.WriteIt(WanderArea.z);
	file.WriteIt(OverrideAnim);
	file.WriteIt(OverrideState);
	file.WritePtr(field_0x40);
	return true;
}

// BW1W120 005ef570
bool32_t DataForScriptRemind::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
		return false;
	file.ReadPtr((GameThing**)&Target);
	file.ReadIt(Goal);
	file.ReadIt(field_0x24);
	file.ReadIt(ReactionPos);
	file.ReadIt(ScriptWanderRadius);
	file.ReadIt(WanderArea.x);
	file.ReadIt(WanderArea.z);
	file.ReadIt(OverrideAnim);
	file.ReadIt(OverrideState);
	file.ReadPtr(&field_0x40);
	return true;
}

static const float SecondsPerGameTurn = 0.1f;
static const float DataPathMinRatio = 0.01f;
static const float DataPathMinDistanceSquared = 0.001f;
static const float DataPathMetresToMapUnits = 6553.6f;

static const int LIVING_CALC_RANDOM_POS_ATTEMPTS = 2;
static const int LIVING_CALC_RANDOM_POS_SPIRAL_STEPS = 25;

static void GetDataPathFocus(DataPath* path, LHPoint* focus)
{
	LHPoint position;
	long    time;
	if (path->Reverse)
		time = (long)path->Frame;
	else
		time = (long)((float)path->scripted_camera->GetDuration() - path->Frame);
	path->scripted_camera->GetPositionAndFocus(time, &position, focus);
}

// BW1W120 005ecd00 BW1M119 0138b3a0
bool32_t Living::MoveOnStructure()
{
	int     result = MoveToPos();
	LHPoint point;
	point.y = LH3DIsland::GetAltitude(Pos) + Pos.altitude;
	point.x = (float)Pos.WholeX() * (10.0f / 65536.0f);
	point.z = (float)Pos.WholeZ() * (10.0f / 65536.0f);
	if (StructureMovingOn != NULL && StructureMovingOn->IsAvailable())
	{
		LH3DObjectCollide* collide = reinterpret_cast<LH3DObjectCollide*>(StructureMovingOn->GetObjectCollide());
		if (collide->SetAltitude(&point))
		{
			Pos.altitude = point.y - LH3DIsland::GetAltitude(Pos);
			Flags |= GAME_THING_WITH_POS_FLAG_ON_STRUCTURE;
			return result;
		}
	}
	else
	{
		StructureMovingOn = NULL;
	}
	Flags &= ~GAME_THING_WITH_POS_FLAG_ON_STRUCTURE;
	return result;
}

MapCoords Living::CalcRandomPos(const MapCoords& centre, float min_distance, float max_distance)
{
	float     range = max_distance - min_distance;
	MapCoords pos;
	pos.Clear();
	for (uint16_t attempt = 0; attempt < LIVING_CALC_RANDOM_POS_ATTEMPTS; attempt++)
	{
		float angle = GAME_FLOAT_RAND(1161, TWO_PI);
		float distance = GAME_FLOAT_RAND(1162, range) + min_distance;
		pos = centre;
		pos.SetMetersX(pos.MetersX() + distance * (float)cos(angle));
		pos.SetMetersZ(pos.MetersZ() + distance * (float)sin(angle));
		long spiralX = 1;
		long spiralZ = 1;
		for (int step = 0; step < LIVING_CALC_RANDOM_POS_SPIRAL_STEPS; step++)
		{
			if (pos.InBounds() && !pos.Collide(GetCollideMask()) && IsPosValidForTurnAngle(pos) &&
			    IsPosValidForMapCellExistance(pos))
				return pos;
			pos += *GUtils::Spiral(spiralX, spiralZ);
		}
	}
	if (IsPosValidForTurnAngle(centre))
		return centre;
	return Pos + GUtils::GetPosFromAngle(GameAngle, 10L);
}

uint32_t DataPath::GetSaveType()
{
	return GAME_THING_TYPE_DATA_PATH;
}

char* DataPath::GetDebugText()
{
	return "DataPath:";
}

bool32_t DataPath::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(TrackNo);
		file.ReadIt(EndPercentage);
		file.ReadIt(Reverse);
		file.ReadIt(Frame);
		file.ReadIt(FramesPerTurn);
		file.ReadIt(field_0x2c);
		return true;
	}
	return false;
}

bool32_t DataPath::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(TrackNo);
		file.WriteIt(EndPercentage);
		file.WriteIt(Reverse);
		file.WriteIt(Frame);
		file.WriteIt(FramesPerTurn);
		file.WriteIt(field_0x2c);
		return true;
	}
	return false;
}

DataPath::~DataPath()
{
	if (scripted_camera != NULL)
	{
		scripted_camera->Release();
		scripted_camera = NULL;
	}
}

// BW1W120 005ef110
DataForScriptRemind::DataForScriptRemind()
{
	field_0x24 = 0;
	ScriptWanderRadius = 0.0f;
	field_0x40 = NULL;
	OverrideState = 0;
	OverrideAnim = (uint32_t)-2;
}

// BW1W120 005ef170
DataForScriptRemind::~DataForScriptRemind() {}

void DataForScriptRemind::CallVirtualFunctionsForCreation(const MapCoords& coords) {}

void DataForScriptRemind::ResolveLoad() {}

bool32_t Living::CanBecomeAPhysicsObject()
{
	return true;
}

bool32_t Living::InvalidState()
{
	return false;
}

bool32_t Living::Flying()
{
	return true;
}

bool32_t Living::InHand()
{
	return true;
}

void Living::Birthday() {}

bool32_t Living::ExitInLanded(uint8_t state)
{
	return true;
}

bool32_t Living::CreatureMustAvoid(Creature* param_1)
{
	return false;
}

uint32_t Living::EnterMoveToPos(VILLAGER_STATES param_1, VILLAGER_STATES param_2)
{
	return 1;
}

bool32_t Living::ExitBeingEaten(uint8_t state)
{
	return true;
}

bool32_t Living::EnterMoveOnPath(uint8_t current, uint8_t destination)
{
	return true;
}

IMMERSION_EFFECT_TYPE Living::GetInHandImmersionTexture()
{
	return IMMERSION_EFFECT_TYPE_ANIMATING_IN_HAND;
}

#ifndef VERSION_BW1W100
bool32_t Living::IsMovingForAnimation()
{
	return IsMoving();
}

void Living::ResolveLoad()
{
	Object::ResolveLoad();
}
#endif

int Living::MoveToPos()
{
	if (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
	{
		return 0;
	}
	int result = MoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
	{
		PopFromAgenda();
	}
	return result;
}

bool32_t Living::WaitForCounter()
{
	if (--TurnsUntilNextStateChange <= 0)
	{
		PopFromAgenda();
	}
	return true;
}

uint32_t Living::GetNumTurnsToDieOver()
{
	return NumTurnsToDieOver;
}

bool32_t Living::Dying()
{
	PlayAnimThenSetState(VILLAGER_STATE_DEAD, 1);
	return true;
}

bool32_t Living::Downed()
{
	PlayAnimThenSetState(VILLAGER_STATE_BEING_EATEN, 1);
	TurnsUntilNextStateChange = NumTurnsDowned;
	return true;
}

bool32_t Living::ExitMoveToPos(uint8_t state)
{
	circle_hug_info.Reset(this);
	target = NULL;
	return true;
}

LivingAction::LivingAction()
{
	states[LIVING_ACTION_INDEX_TOP] = 0;
	states[LIVING_ACTION_INDEX_FINAL] = 0;
	states[LIVING_ACTION_INDEX_PREVIOUS] = 0;
	FootballSubState = 0;
	TurnsSinceStateChange = 0;
}

void LivingAction::SetState(uint32_t index, uint8_t state)
{
	states[index] = state;
	if (index == LIVING_ACTION_INDEX_TOP)
	{
		TurnsSinceStateChange = 0;
	}
}

// BW1W120 005ec000 (inlined)
MobileWallHug::MobileWallHug(const MapCoords& coords, const GMobileWallHugInfo* info) : Mobile(coords, info)
{
	SetToZero();
	SetSpeed(info->speed);
}

void Living::SetToZero()
{
	StructureMovingOn = NULL;
	FlockRank = 0;
	field_0x9c = 0;
	SetLife(0.0f);
	reaction = NULL;
	dance_group = NULL;
	status = 0;
	data_path = NULL;
	data_for_script_remind = NULL;
	footpath = NULL;
	footpath_node = NULL;
	flock = NULL;
	DanceIndex = 0;
	PromenadeState = 0;
}

// BW1W120 005ebec0 BW1M119 0138c3a0
Living::Living(const MapCoords& coords, const GLivingInfo* info) : MobileWallHug(coords, info)
{
	reaction = NULL;
	reaction_done_when.Head.Set(NULL);
	next = NULL;
	flock = NULL;
	ReactionObject = NULL;
	dance_group = NULL;
	SetToZero();
	field_0x9c = (int)info->Strength;
	SetLife(info->life);
	uint32_t age = info->field_0x134;
	BirthTurn = 0;
	SetAge(GAME_RAND(64, age >> 1) + (age - (age >> 2)));
	SpecularColor = 0;
	GGame::g_game->GameLists.LivingList.AddToFirst(this);
	ReactionObject = NULL;
	data_path = NULL;
	data_for_script_remind = NULL;
}

bool32_t Living::IsDancing()
{
	return dance_group.Get() != NULL;
}

// BW1W120 005ecf60
MapCoords* Living::GetDomainCentrePos()
{
	return flock.Get() != NULL ? &flock->Pos : NULL;
}

// BW1W120 005ecfa0
uint16_t Living::GetDomainRadius()
{
	return flock.Get() != NULL ? flock->DomainRadius : 0;
}

// BW1W120 005ecfc0
uint16_t Living::GetFlockDistance()
{
	return flock.Get() != NULL ? flock->FlockDistance : 0;
}

// BW1W120 005ecf40
MapCoords* Living::GetFlockPos()
{
	return flock.Get() != NULL ? flock->GetFlockPos() : NULL;
}

// BW1W120 005ecf70
bool32_t Living::IAmFlockLeader()
{
	if (flock.Get() == NULL)
		return false;
	return flock->Members.GetLast() == this;
}

bool32_t Living::CanBeHealedByHealSpell()
{
	return !IsDead();
}

bool32_t Living::IsDeathState(uint32_t state) const
{
	return state >= VILLAGER_STATE_SET_DYING && state <= VILLAGER_STATE_DOWNED;
}

uint32_t Living::GetAge()
{
	return (GGame::g_game->data.GameTurn - BirthTurn) / GGameInfo::Info.TimeScale;
}

void Living::SetAge(uint32_t age)
{
	BirthTurn = GGame::g_game->data.GameTurn - age * GGameInfo::Info.TimeScale;
}

void Living::PopFromAgenda()
{
	SetTopState(action.states[LIVING_ACTION_INDEX_FINAL]);
}

bool32_t Living::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	StorePreviousState();
	SetTopState(VILLAGER_STATE_IN_HAND);
	return true;
}

bool32_t Living::StateInScript()
{
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	return true;
}

Reaction* Living::GetReaction()
{
	return dynamic_cast<Reaction*>(reaction.Get());
}

uint32_t Living::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	return dynamic_cast<WorshipTotem*>(object) != NULL;
}

void Living::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	SetAnim(1);
}

// BW1W120 005ec960
bool32_t Living::IsReadyForNewAnimation(uint32_t index)
{
	return action.TurnsSinceStateChange * GGameInfo::Info.MillisecondsPerGameTurn >=
	       Game3dObject->GetCurrentAnim()->Duration * index;
}

bool32_t Living::WaitForAnimation()
{
	if (IsReadyForNewAnimation(1))
	{
		PopFromAgenda();
		return false;
	}
	return true;
}

bool32_t Living::MoveToPos3D()
{
	int result = MoveTo3D();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		PopFromAgenda();
	return result;
}

void Living::GetFinalDestPos(MapCoords* out)
{
	if (footpath != NULL && footpath_node != NULL &&
	    footpath->GetEndNonHiddenNode(*out, (status & LIVING_STATUS_FOOTPATH_BACKWARDS) != 0) != NULL)
		return;
	*out = *GetDestPos();
}

// BW1W120 005edd20
bool32_t Living::SetupMoveToOnFootpath(GameThingWithPos& dest, const MapCoords& coords, uint8_t state)
{
	if (Pos == dest.GetArrivePos() && !(coords == Pos))
		return SetupMoveToWithHug(coords, state);
	dest.UseFootpathIfNecessary(this, coords, state);
	return 0;
}

bool32_t Living::SimpleMoveTo()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		return false;
	int result = MobileWallHug::SimpleMoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		PopFromAgenda();
	return result;
}

// BW1W120 005ec2c0
bool32_t Living::MoveToObject()
{
	int result = MoveToObjectPos();
	if (result == 0xa)
	{
		PopFromAgenda();
		target = NULL;
	}
	else if (result == 0x26)
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		target = NULL;
		return true;
	}
	return result;
}

void Living::SpinAround()
{
	SetGameAngle((GameAngle + GAME_ANGLE_FULL_TURN / 16) & GAME_ANGLE_MASK);
}

void Living::SetDowned()
{
	status |= LIVING_STATUS_DOWNED;
	SetLife(0.05f);
	SetTopState(VILLAGER_STATE_DOWNED);
}

// BW1W120 005ec550
bool32_t Living::LookAtPos(const MapCoords& pos, unsigned long speed)
{
	int32_t step;
	switch (speed)
	{
	case LIVING_LOOK_AT_SPEED_SLOW:
		step = 0x40;
		break;
	case LIVING_LOOK_AT_SPEED_NORMAL:
		step = 0x80;
		break;
	case LIVING_LOOK_AT_SPEED_FAST:
		step = 0x100;
		break;
	default:
		step = (int32_t)speed;
		break;
	}
	int32_t angle = GUtils::GetAngleFromXZ(Pos, pos);
	int32_t diff = angle - GameAngle;
	int32_t size = abs(diff);
	if (size < step)
	{
		SetGameAngle((uint16_t)angle);
		return true;
	}
	if (diff > 0 ? diff < 0x400 : size >= 0x400)
		SetGameAngle((GameAngle + step) & 0x7ff);
	else
		SetGameAngle((GameAngle - step) & 0x7ff);
	return false;
}

bool32_t Living::LookAtObject(GameThingWithPos* object, unsigned long speed)
{
	if (object == NULL)
		return true;
	return LookAtPos(object->Pos, speed);
}

void Living::PlayAnimThenSetState(uint8_t state, unsigned long flags)
{
	if (CallExitStateFunction(state))
		CallEntryStateFunction(VILLAGER_STATE_WAIT_FOR_ANIMATION, state);
}

void Living::SetFlock(Flock* new_flock)
{
	if (flock.Get() != NULL)
		flock->RemoveLivingFromFlock(this, true);
	flock = new_flock;
}

// BW1W120 005ee560
uint32_t Living::RemoveFromGame()
{
	if (reaction.Get() != NULL)
		StopReacting();
	GGame::g_game->GameLists.LivingList.Remove(this);
	return 1;
}

bool32_t Living::ExitInHand(uint8_t state)
{
	return state == VILLAGER_STATE_FLYING || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

bool32_t Living::ExitInFlying(uint8_t state)
{
	return state == VILLAGER_STATE_IN_HAND || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

bool32_t Living::ExitReaction(uint8_t state)
{
	circle_hug_info.Reset(this);
	if (reaction.Get() != NULL)
		StopReacting();
	return true;
}

// BW1W120 005ec390
bool32_t Living::SetDying()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
		return false;
	if (!StatusDying)
	{
		SetLife(0.0f);
		SetTopState(VILLAGER_STATE_DYING);
		status |= 0x31;
	}
	TurnsUntilNextStateChange = GetNumTurnsToDieOver();
	return true;
}

// BW1W120 005ec400
bool32_t Living::Dead()
{
	if (flock.Get() != NULL)
	{
		flock->RemoveLivingFromFlock(this, true);
		SetFlock(NULL);
	}
	bool smoke = false;
	if (!(Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
		smoke = TurnsUntilNextStateChange-- == 0;
	if (!smoke && GetDeathReason() != (DEATH_REASON)7)
		return true;
	CreateSmokyStuff(0, 1.0f, LH3DColor(0xffffffff));
	ToBeDeleted(0);
	return 5;
}

// BW1W120 005ecc20
bool32_t Living::IsBeingUsedInTheDanceEditor()
{
	if (!IsDancing() || dance_group.Get() == NULL)
		return false;
	return dynamic_cast<DanceEditState*>(dance_group->behaviour) != NULL;
}

float Living::GetWalkPathPercentage()
{
	return data_path->Frame / (float)data_path->scripted_camera->PositionRunning->way->NumFrames;
}

bool32_t Living::BeingEaten()
{
	if (--TurnsUntilNextStateChange == 0)
	{
		TurnsUntilNextStateChange = LIVING_BEING_EATEN_TURNS;
		if (Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE)
		{
			PlayAnimThenSetState(VILLAGER_STATE_LANDED, 1);
			return true;
		}
		SetLife(0.0f);
		PlayAnimThenSetState(VILLAGER_STATE_DEAD, 1);
	}
	return true;
}

// BW1W120 005ed370
bool32_t Living::HasSunk()
{
	if (!IsAvailable())
		return false;
	GInterfaceStatus* dropper = GetInterfaceStatusWhoLastDroppedMe();
	if (dropper != NULL)
		dropper->GetPlayer()->ConsiderMakingCreatureMimicPlayer(dropper, DETECTED_PLAYER_ACTION_THROW_IN_THE_SEA, this,
		                                                        (MAGIC_TYPE)0);
	SetDying();
	SetTopState(VILLAGER_STATE_DEAD);
	ToBeDeleted(0);
	return true;
}

// BW1W120 005ecb10
void Living::SetStateAnim()
{
	int anim = GetAnimId();
	if (anim < 0)
		return;
	LH3DAnim* packed = LH3DAnim::GetPackedAnim(anim);
	if (packed != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(packed);
		Game3dObject->SetCurrentCycleTime(0);
		if (data_for_script_remind != NULL)
			data_for_script_remind->OverrideAnim = anim;
	}
}

// BW1W120 inlined
void Living::SetAnim(int anim)
{
	SetAnim(GetAnimId(), anim);
}

void Living::SetAnim(int anim, int flags)
{
	if (anim < 0)
		return;
	LH3DAnim* packed = LH3DAnim::GetPackedAnim(anim);
	if (packed != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(packed);
		if (flags && !IsDancing())
			Game3dObject->SetCurrentCycleTime(0);
	}
}

float Living::CalculateDesireChangeByDistance(Object* object, float max_distance)
{
	return CalculateDesireChangeByDistance(object->Pos, max_distance);
}

// BW1W120 inlined
float Living::CalculateDesireChangeByDistance(const MapCoords& pos, float max_distance)
{
	return CalculateDesireChangeByDistance(GUtils::GetDistanceInMetres(Pos, pos), max_distance);
}

bool32_t Living::ExitMoveOnPath(uint8_t state)
{
	if (footpath_node != NULL)
	{
		footpath_node->followers.Remove(this);
		footpath_node = NULL;
	}
	circle_hug_info.Reset(this);
	return true;
}

// BW1W120 005ed010
bool32_t Living::PosWithinDomain(const MapCoords& pos, float scale)
{
	if (flock.Get() == NULL)
		return false;
	float distance = GUtils::GetDistanceInMetres(GetDomainCentrePos(), &pos);
	return !((float)GetDomainRadius() * scale < distance);
}

// BW1W120 005ed2f0
void Living::GetBoundingSphere(LHPoint& centre, float& radius)
{
	float half_height = GetHeight() * 0.5f;
	float half_radius = Get2DRadius() * 0.5f;
	radius = (float)sqrt(half_radius * half_radius + half_height * half_height);
	centre.y = LH3DIsland::GetAltitude(Pos) + Pos.altitude + half_height;
	centre.x = (float)Pos.WholeX() * (10.0f / 65536.0f);
	centre.z = (float)Pos.WholeZ() * (10.0f / 65536.0f);
}

bool32_t Living::MoveByTeleport(const MapCoords& coords)
{
	SoundTag::Create(Pos, LH_SAMPLE_G_SPELLTELEPORTENERGISEGO, false, 2, 0, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME,
	                 0);
	SoundTag::Create(coords, LH_SAMPLE_G_SPELLTELEPORTENERGISEARRIVE, false, 2, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return MoveMapObject(coords);
}

// BW1W120 005ec810
void Living::ProcessLiving()
{
	int32_t planning = 0;
#if defined(BW1_NATIVE)
	LHLinkedNode<Creature*>* node;
	for (node = Creature::CreatureList.head.Get(); node != NULL; node = node->next.Get())
#else
	for (LHLinkedNode<Creature*>* node = Creature::CreatureList.head.Get(); node != NULL; node = node->next.Get())
#endif
	{
		RPFOLLOW_STATE state = node->payload->GetCreature3D()->RpFollow->FollowState;
		if (state == RPFOLLOW_STATE_PLANNING || state == RPFOLLOW_STATE_REPLANNING)
			planning++;
	}
	if (planning == 0)
		planning = 1;
	int32_t updates = 32 / planning;
	if (updates < 1)
		updates = 1;
	for (node = Creature::CreatureList.head.Get(); node != NULL; node = node->next.Get())
		node->payload->GetCreature3D()->RpFollow->UpdatesPerTurn = updates;

	CreaturePlanSettings::NumGoalsToPlanPerTurn = Creature::CreatureList.count < 3 ? 2 : 1;

	Living* living = GGame::g_game->GameLists.LivingList.Get();
	while (living != NULL)
	{
		Living* following = living->next.Get();
		living->coords = living->Pos;
		living->ProcessReaction();
		living->ProcessState();
		living = following;
	}
	GGame::g_game->field_0x2502cc = 0x14;
}

// BW1W120 005ee630
bool32_t Living::Save(GameOSFile& file)
{
	if (!MobileWallHug::Save(file))
		return false;
	file.WritePtr((GameThing*)footpath);
	file.WritePtr((GameThing*)footpath_node);
	file.WriteIt(action);
	file.WritePtr((GameThing*)reaction.Get());
	file.WriteIt(field_0x9c);
	file.WriteIt(BirthTurn);
	file.WriteIt(field_0xa8);
	file.WritePtr(data_path);
	file.WritePtr(data_for_script_remind);
	file.WriteIt(status);
	file.WritePtr((GameThing*)flock.Get());
	file.WritePtr((GameThing*)ReactionObject.Get());
	file.WritePtr((GameThing*)footpath);
	file.WriteIt(PromenadeState);
	file.WriteIt(SpecularColor);
	file.WriteIt(FlockRank);
	file.WritePtr((GameThing*)dance_group.Get());
	file.WriteIt(DanceIndex);
	uint32_t count = 0;
#if defined(BW1_NATIVE)
	LHLinkedNode<ReactionDoneWhen*>* node;
	for (node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
#else
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
#endif
		count++;
	file.WriteIt(count);
	for (node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
	{
		uint32_t type = (uint32_t)node->payload->ReactionType;
		file.WriteIt(type);
		file.WriteIt(node->payload->GameTurn);
	}
	return true;
}

// BW1W120 005ee960
bool32_t Living::Load(GameOSFile& file)
{
	if (!MobileWallHug::Load(file))
		return false;
	file.ReadPtr((GameThing**)&footpath);
	file.ReadPtr((GameThing**)&footpath_node);
	file.ReadIt(action);
	file.ReadPtr((GameThing**)&reaction);
	file.ReadIt(field_0x9c);
	file.ReadIt(BirthTurn);
	file.ReadIt(field_0xa8);
	file.ReadPtr((GameThing**)&data_path);
	file.ReadPtr((GameThing**)&data_for_script_remind);
	file.ReadIt(status);
	file.ReadPtr((GameThing**)&flock);
	file.ReadPtr((GameThing**)&ReactionObject);
	file.ReadPtr((GameThing**)&footpath);
	file.ReadIt(PromenadeState);
	file.ReadIt(SpecularColor);
	file.ReadIt(FlockRank);
	file.ReadPtr((GameThing**)&dance_group);
	file.ReadIt(DanceIndex);
	uint32_t count = 0;
	file.ReadIt(count);
	LHLinkedNode<ReactionDoneWhen*>* tail = NULL;
	for (uint32_t i = 0; i < count; i++)
	{
		ReactionDoneWhen* entry = NEW(2089) ReactionDoneWhen(REACTION_NONE, 0);
		uint32_t          type = 0;
		file.ReadIt(type);
		file.ReadIt(entry->GameTurn);
		entry->ReactionType = (REACTION)type;
		LHLinkedNode<ReactionDoneWhen*>* node = NEW(134) LHLinkedNode<ReactionDoneWhen*>(entry, NULL);
		if (tail == NULL)
			reaction_done_when.Head.Set(node);
		else
			tail->next.Set(node);
		tail = node;
	}
	return true;
}

// BW1W120 005ef040
DataPath::DataPath()
	: scripted_camera(NULL), TrackNo(0), EndPercentage(0.0f), Reverse(0), Frame(0.0f), FramesPerTurn(0.0f),
	  field_0x2c(0.0f)
{
}

void Living::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (transferred_damage)
	{
		if (!(Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
		{
			LHPoint angular_velocity(1.0f, 0.0f, 1.0f);
			LHPoint velocity(0.0f, 30.0f, 0.0f);
			InitialisePhysics(velocity, angular_velocity, NULL, true, NULL);
		}
		return;
	}
	float impact = physics_object->ImpactDamage / (physics_object->Physics.Mass * OBJECT_GRAVITY);
	if (impact > 2.0f)
	{
		float        damage = (impact - 2.0f) * 0.03f;
		EffectValues values(EFFECT_INFO_CRUSH, physics_object->GetGameObjectWhoHitMe(), physics_object->GetPlayer());
		values.numbers *= damage;
		if (IsEffectReceiver(&values))
			ApplyEffect(values, 0);
	}
}

bool32_t Living::StateInDance()
{
	if (dance_group.Get() != NULL)
	{
		PerformDance(dance_group->behaviour->Pos, VILLAGER_STATE_IN_DANCE, dance_group->Action.Kind);
		if (data_for_script_remind == NULL)
			data_for_script_remind = DataForScriptRemind::Create();
	}
	return true;
}

bool32_t Living::EnterDanceInScript(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
		return true;
	data_for_script_remind->OverrideState = 0;
	SetupMoveToPos(goal, destination);
	return LIVING_SET_STATE_REDIRECTED;
}

bool32_t Living::ExitDanceInScript(uint8_t state)
{
	if (IsScriptState(state))
		return true;
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	if (data_for_script_remind != NULL)
	{
		data_for_script_remind->OverrideState = VILLAGER_STATE_IN_DANCE;
		data_for_script_remind->KeepThatInMind(this);
	}
	RemoveFromDance(true);
	circle_hug_info.Reset(this);
	return ExitNoChangeState(state);
}

// BW1W120 005ecfe0 BW1M119 01388a00
bool32_t Living::RemoveFromFlock()
{
	if (flock.Get() == NULL)
	{
		return false;
	}
	bool was_member = flock->Members.IsThisInList(this);
	flock->RemoveLivingFromFlock(this, true);
	return was_member;
}

// BW1W120 005ec0a0 BW1M119 0138b460
void Living::ToBeDeleted(int delete_now)
{
	if (reaction.Get() != NULL)
	{
		StopReacting();
	}
	GGame::g_game->GameLists.LivingList.Remove(this);
	if (data_path != NULL)
	{
		data_path->ToBeDeleted(false);
		data_path = NULL;
	}
	if (data_for_script_remind != NULL)
	{
		data_for_script_remind->ToBeDeleted(false);
		data_for_script_remind = NULL;
	}
	if (IsDancing())
	{
		RemoveFromDance(true);
	}
	if (flock.Get() != NULL)
	{
		flock->RemoveLivingFromFlock(this, true);
		SetFlock(NULL);
	}
	Object::ToBeDeleted(delete_now);
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL;)
	{
		LHLinkedNode<ReactionDoneWhen*>* following = node->next.Get();
		delete node->payload;
		delete node;
		node = following;
	}
	reaction_done_when.Head.Set(NULL);
}

// BW1W120 005eca20 BW1M119 0138a1b0
float Living::CalculateDesireChangeByDistance(float distance, float max_distance)
{
	return GUtils::GetDistanceModifier(distance, max_distance);
}

bool32_t Living::MoveInFlock()
{
	MapCoords pos;
	pos.Clear();
	if (flock.Get() == NULL || PosWithinDomain(Pos, LIVING_DOMAIN_FULL_RADIUS_SCALE))
		return true;
	if (IAmFlockLeader())
	{
		pos = CalcRandomPos(*GetDomainCentrePos(), LIVING_RANDOM_POS_MIN_DISTANCE, (float)GetDomainRadius());
		SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
		return LIVING_SET_STATE_REDIRECTED;
	}
	float distance = GUtils::GetDistanceInMetres(flock->GetFlockPos(), &Pos);
	if ((float)GetFlockDistance() < distance)
	{
		pos = CalcRandomPos(*flock->GetFlockPos(), LIVING_RANDOM_POS_MIN_DISTANCE, (float)GetFlockDistance());
		bool32_t flockPosInDomain = PosWithinDomain(*flock->GetFlockPos(), LIVING_DOMAIN_FULL_RADIUS_SCALE);
		if (PosWithinDomain(pos, LIVING_DOMAIN_FULL_RADIUS_SCALE) || !flockPosInDomain)
		{
			SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
			return LIVING_SET_STATE_REDIRECTED;
		}
	}
	return false;
}

bool32_t Living::MoveOnFootpath()
{
	int result = MoveTo();
	if (result != MOVE_TO_STATES_REACHED_DESTINATION)
		return result;

	MapCoords next;
	next.Clear();
	FOOTPATH_POS position;
	bool32_t     backwards = (status & LIVING_STATUS_FOOTPATH_BACKWARDS) != 0;
	if (footpath_node == NULL)
	{
		position = footpath->GetNextPos(Pos, footpath_node, next, backwards, 0.03f);
	}
	else
	{
		footpath_node->followers.Remove(this);
		position = footpath->GetNextPos(footpath_node, next, backwards);
	}
	if (footpath_node != NULL && position != FOOTPATH_POS_END)
		footpath_node->followers.Add(this);

	if (position == FOOTPATH_POS_NEXT)
	{
		GFootpathNode* following = footpath_node;
		MapCoords      after;
		after.Clear();
		if (footpath->GetNextPos(following, after, backwards) == FOOTPATH_POS_NEXT)
		{
			next.SetWholeX(next.WholeX() + (int32_t)GAME_RAND(1753, 0x2000) - 0x1000);
			next.SetWholeZ(next.WholeZ() + (int32_t)GAME_RAND(1754, 0x2000) - 0x1000);
		}
		SetupMobileMoveToPos(next, MOVE_TO_STATES_STEP_THROUGH);
		return true;
	}

	GFootpath* nextFootpath = MobileWallHug::footpath;
	if (nextFootpath != NULL)
	{
		footpath = nextFootpath;
		GFootpathNode* first = nextFootpath->nodes.head;
		if (first != NULL)
		{
			GFootpathNode* last = first;
			while (last->next != NULL)
				last = last->next;
			backwards = first->coords.GetMetresDistanceSq(Pos) > last->coords.GetMetresDistanceSq(Pos);
			if (backwards)
				status |= LIVING_STATUS_FOOTPATH_BACKWARDS;
			else
				status &= ~LIVING_STATUS_FOOTPATH_BACKWARDS;
			footpath_node = backwards ? last : first;
			footpath->GetNextPos(footpath_node, next, backwards);
			footpath_node->followers.Add(this);
			SetupMobileMoveToPos(footpath_node->coords, MOVE_TO_STATES_STEP_THROUGH);
			MobileWallHug::footpath = NULL;
			return true;
		}
	}
	footpath_node = NULL;
	PopFromAgenda();
	return MOVE_TO_STATES_REACHED_DESTINATION;
}

int Living::SetupMoveOnFootpath(GFootpath* path, bool32_t backwards, uint8_t state, GFootpathNode* node)
{
	MobileWallHug::footpath = NULL;
	footpath = path;
	if (footpath_node != NULL)
		footpath_node->followers.Remove(this);
	if (backwards)
		status |= LIVING_STATUS_FOOTPATH_BACKWARDS;
	else
		status &= ~LIVING_STATUS_FOOTPATH_BACKWARDS;
	if (node == NULL)
		node = path->GetNearestPos(Pos, (status & LIVING_STATUS_FOOTPATH_BACKWARDS) != 0);
	footpath_node = node;
	if (footpath_node == NULL)
		return false;
	footpath_node->followers.Add(this);
	SetupMobileMoveToPos(footpath_node->coords, MOVE_TO_STATES_LINEAR);
	int result = SetCurrentAndDestinationState(VILLAGER_STATE_MOVE_ON_PATH, state);
	if (result == LIVING_SET_STATE_SUCCESS)
		SetAnim(1);
	return result;
}

int Living::SetupMoveAlongPath(SCRIPT_PATH path, uint8_t end_state, float start, float end, int reverse)
{
	if (data_path != NULL)
	{
		data_path->ToBeDeleted(false);
		data_path = NULL;
	}
	data_path = NEW(1866) DataPath;
	data_path->scripted_camera = ScriptedCamera::Create(path);
	data_path->TrackNo = path;
	data_path->EndPercentage = end;
	data_path->Reverse = reverse;
	float frames = (float)data_path->scripted_camera->PositionRunning->way->NumFrames;
	float length = data_path->scripted_camera->FocusRunning->way->Length;
	data_path->FramesPerTurn = frames / (length / ((float)speed / SpeedUnitsPerMetrePerSecond * SecondsPerGameTurn));
	data_path->field_0x2c = (float)speed;
	data_path->Frame = frames * start;
	int result = SetCurrentAndDestinationState(VILLAGER_STATE_MOVE_ALONG_PATH, end_state);
	if (result == LIVING_SET_STATE_SUCCESS)
	{
		SetAnim(1);
		return true;
	}
	return false;
}

bool32_t Living::MoveAlongPath()
{
	if (data_path == NULL)
		return true;
	if ((float)speed != data_path->field_0x2c)
	{
		data_path->field_0x2c = (float)speed;
		float metresPerTurn = (float)speed / SpeedUnitsPerMetrePerSecond * SecondsPerGameTurn;
		float ratio = 0.0f;
		if (metresPerTurn != 0.0f)
			ratio = data_path->scripted_camera->FocusRunning->way->Length / metresPerTurn;
		data_path->FramesPerTurn = 0.0f;
		if (ratio > DataPathMinRatio)
			data_path->FramesPerTurn = (float)data_path->scripted_camera->PositionRunning->way->NumFrames / ratio;
		SetAnim(1);
		data_path->field_0x2c = (float)speed;
	}

	LHPoint focus;
	GetDataPathFocus(data_path, &focus);

	if (GetWalkPathPercentage() < data_path->EndPercentage)
	{
		data_path->Frame += data_path->FramesPerTurn;
		float duration = (float)data_path->scripted_camera->GetDuration();
		if (duration < data_path->Frame)
			data_path->Frame = duration;

		LHPoint current;
		current.x = (float)coords.WholeX() * (10.0f / 65536.0f);
		current.z = (float)coords.WholeZ() * (10.0f / 65536.0f);
		current.y = coords.altitude;
		float dx = current.x - focus.x;
		float dz = current.z - focus.z;
		if (dx * dx + dz * dz > DataPathMinDistanceSquared)
			SetYAngle(LH3DMath::GetYAngle(&current, &focus));

		MapCoords target;
		target.SetWholeX((int32_t)(focus.x * DataPathMetresToMapUnits));
		target.SetWholeZ((int32_t)(focus.z * DataPathMetresToMapUnits));
		target.altitude = 0.0f;
		MoveMapObject(target);
		return true;
	}
	PopFromAgenda();
	return true;
}

uint32_t Living::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* data)
{
	WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
	if (totem == NULL)
		return GAME_RETURNS_NONE;
	float        sacrifice = GetSacrificeValue();
	WorshipSite* site = totem->Site.Get();
	sacrifice *= GetLife();
	site->ChantStore += sacrifice;
	site->TotalSacrificeValue += sacrifice;
	SetLife(0.0f);
	if (status != NULL)
	{
		LHPoint              pos = status->GetHandPos();
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_SACRIFICE_01;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	if (status == GGame::g_game->MyInterfaceStatus())
	{
		ValueSpinner* spinner = NEW(1357) ValueSpinner;
		char          text[12];
		sprintf(text, "%3.0f", sacrifice);
		LH3DColor colour(255, 0, 0);
		LHPoint   pos = GGame::g_game->MyInterface()->GetHandRenderCollidePos().GetLHPoint();
		spinner->Init(pos, CHAR2WCHAR(text), colour);
	}
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

bool32_t Living::EnterInScript(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
		return true;
	data_for_script_remind->OverrideState = 0;
	data_for_script_remind->RememberMe(this);
	if (data_path == NULL)
	{
		SetupMoveToPos(goal, destination);
		return LIVING_SET_STATE_REDIRECTED;
	}
	LHPoint focus;
	GetDataPathFocus(data_path, &focus);
	MapCoords target;
	target.SetWholeX((int32_t)(focus.x * DataPathMetresToMapUnits));
	target.SetWholeZ((int32_t)(focus.z * DataPathMetresToMapUnits));
	target.altitude = 0.0f;
	SetupMoveToPos(target, VILLAGER_STATE_SCRIPT_GO_AND_MOVE_ALONG_PATH);
	return LIVING_SET_STATE_REDIRECTED;
}

bool32_t Living::ExitInScript(uint8_t state)
{
	circle_hug_info.Reset(this);
	if (IsScriptState(state))
		return true;
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	if (data_for_script_remind != NULL)
	{
		data_for_script_remind->OverrideState = GetFinalState();
		data_for_script_remind->KeepThatInMind(this);
	}
	return ExitNoChangeState(state);
}
