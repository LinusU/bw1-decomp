// Native, non-matching implementations of the Living functions that upstream has not decompiled yet.
#include <Black/Living.h>

#include <Black/Game3DObject.h>
#include <Black/LivingInfo.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>

#include <Black/DanceGroup.h>
#include <Black/Flock.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/Rand.h>
#include <Black/Reaction.h>
#include <Black/Utils.h>
#include <Black/Villager.h>
#include <Black/WorshipTotem.h>

// BW1W120 005ecc70
LivingAction::LivingAction()
{
	states[0] = 0;
	states[1] = 0;
	states[2] = 0;
	field_0x3 = 0;
	TurnsSinceStateChange = 0;
}

// BW1W120 005ec000 (inlined)
MobileWallHug::MobileWallHug(const MapCoords& coords, const GMobileWallHugInfo* info) : Mobile(coords, info)
{
	SetToZero();
	SetSpeed(info->speed);
}

// BW1W120 005ec030 BW1M119 0138c1c0
void Living::SetToZero()
{
	StructureMovingOn = NULL;
	field_0xd4 = 0;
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
	field_0xc4 = 0;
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

// BW1W120 005ecc10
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

// BW1W120 005ee550
bool32_t Living::CanBeHealedByHealSpell()
{
	return !IsDead();
}

// BW1W120 005ecaa0
bool32_t Living::IsDeathState(uint32_t state) const
{
	return state >= VILLAGER_STATE_SET_DYING && state <= VILLAGER_STATE_DOWNED;
}

// BW1W120 005ecaf0
uint32_t Living::GetAge()
{
	return (GGame::g_game->data.GameTurn - BirthTurn) / GGameInfo::Info.TimeScale;
}

// BW1W120 005ed2c0
void Living::SetAge(uint32_t age)
{
	BirthTurn = GGame::g_game->data.GameTurn - age * GGameInfo::Info.TimeScale;
}

// BW1W120 005eca80
void Living::SetTopStateToFinal()
{
	SetTopState(action.states[LIVING_ACTION_INDEX_FINAL]);
}

// BW1W120 005eccb0
bool32_t Living::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	StorePreviousState();
	SetTopState(VILLAGER_STATE_IN_HAND);
	return true;
}

// BW1W120 005ed9a0
bool32_t Living::StateInScript()
{
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	return true;
}

// BW1W120 005eca60
Reaction* Living::GetReaction()
{
	return dynamic_cast<Reaction*>(reaction.Get());
}

// BW1W120 005ed590
uint32_t Living::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	return dynamic_cast<WorshipTotem*>(object) != NULL;
}

// BW1W120 005ec9b0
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

// BW1W120 005ec990
bool32_t Living::WaitForAnimation()
{
	if (IsReadyForNewAnimation(1))
	{
		SetTopStateToFinal();
		return false;
	}
	return true;
}

// BW1W120 005ec2a0
bool32_t Living::MoveToPos3D()
{
	int result = MoveTo3D();
	if (result == 0xa)
		SetTopStateToFinal();
	return result;
}

// BW1W120 005ec240
bool32_t Living::SimpleMoveTo()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		return false;
	int result = MobileWallHug::SimpleMoveTo();
	if (result == 0xa)
		SetTopStateToFinal();
	return result;
}

// BW1W120 005ec2c0
bool32_t Living::MoveToObject()
{
	int result = MoveToObjectPos();
	if (result == 0xa)
	{
		SetTopStateToFinal();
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

// BW1W120 005ec600
void Living::SpinAround()
{
	SetGameAngle((GameAngle + 0x80) & 0x7ff);
}

// BW1W120 005ec480
void Living::SetDowned()
{
	status |= 0x80;
	SetLife(0.05f);
	SetTopState(VILLAGER_STATE_DOWNED);
}

// BW1W120 005ec550
bool32_t Living::LookAtPos(const MapCoords& pos, unsigned long speed)
{
	int32_t step;
	switch (speed)
	{
	case LIVING_LOOK_AT_SPEED_SLOW: step = 0x40; break;
	case LIVING_LOOK_AT_SPEED_NORMAL: step = 0x80; break;
	case LIVING_LOOK_AT_SPEED_FAST: step = 0x100; break;
	default: step = (int32_t)speed; break;
	}
	int32_t angle = GUtils::GetAngleFromXZ(Pos, pos);
	int32_t diff = (angle - GameAngle) & 0x7ff;
	if (diff > 0x400)
		diff -= 0x800;
	if (diff < step && diff > -step)
	{
		SetGameAngle((uint16_t)angle);
		return true;
	}
	SetGameAngle((GameAngle + (diff > 0 ? step : -step)) & 0x7ff);
	return false;
}

// BW1W120 005ec520
bool32_t Living::LookAtObject(GameThingWithPos* object, unsigned long speed)
{
	if (object == NULL)
		return true;
	return LookAtPos(object->Pos, speed);
}

// BW1W120 005ecac0
void Living::PlayAnimThenSetState(unsigned char state, unsigned long flags)
{
	if (CallExitStateFunction(state))
		CallEntryStateFunction(VILLAGER_STATE_WAIT_FOR_ANIMATION, state);
}

// BW1W120 005ee5f0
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

// BW1W120 005ed500
bool32_t Living::ExitInHand(uint8_t state)
{
	return state == VILLAGER_STATE_FLYING || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

// BW1W120 005ed540
bool32_t Living::ExitInFlying(uint8_t state)
{
	return state == VILLAGER_STATE_IN_HAND || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

// BW1W120 005eccd0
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
	CreateSmokyStuff(-1, 1.0f, LH3DColor(0));
	ToBeDeleted(0);
	return 5;
}

