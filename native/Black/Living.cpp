// Native, non-matching implementations of the Living functions that upstream has not decompiled yet.
#include <Black/Living.h>

#include <Black/Game3DObject.h>
#include <Black/LivingInfo.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Black/GroupBehaviour.h>
#include <Black/DataPath.h>
#include <Black/ScriptedCamera.h>
#include <Lionhead/LH3DLib/development/LH3DWay.h>

#include <Black/DanceGroup.h>
#include <Black/Flock.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/GameInfo.h>
#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/CreaturePlanSettings.h>
#include <Black/Footpath.h>
#include <Black/FootpathNode.h>
#include <Black/InterfaceStatus.h>
#include <Black/Landscape.h>
#include <Black/Rand.h>
#include <Black/SoundTag.h>
#include <Black/Reaction.h>
#include <Black/Utils.h>
#include <Black/Villager.h>
#include <Lionhead/LHLib/ver5.0/RPFollow.h>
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


// BW1W120 005ecc20
bool32_t Living::IsBeingUsedInTheDanceEditor()
{
	if (!IsDancing() || dance_group.Get() == NULL)
		return false;
	return dynamic_cast<DanceEditState*>(dance_group->behaviour) != NULL;
}

// BW1W120 005ee520
float Living::GetWalkPathPercentage()
{
	return data_path->Frame / (float)data_path->scripted_camera->PositionRunning->way->NumFrames;
}

// BW1W120 005ec4d0
bool32_t Living::BeingEaten()
{
	if (--TurnsUntilNextStateChange == 0)
	{
		TurnsUntilNextStateChange = 0x32;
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

// BW1W120 006e44a0
void Living::SetReactionDoneWhen(REACTION reaction)
{
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
	{
		if (node->payload->ReactionType == reaction)
		{
			node->payload->GameTurn = GGame::g_game->data.GameTurn;
			return;
		}
	}
	ReactionDoneWhen* entry = NEW(462) ReactionDoneWhen;
	entry->ReactionType = reaction;
	entry->GameTurn = GGame::g_game->data.GameTurn;

	uint32_t                      count = 0;
	LHLinkedNode<ReactionDoneWhen*>* last = NULL;
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
	{
		last = node;
		count++;
	}
	if (count >= 3)
	{
		LHLinkedNode<ReactionDoneWhen*>* oldest = reaction_done_when.Head.Get();
		reaction_done_when.Head.Set(oldest->next.Get());
		delete oldest->payload;
		delete oldest;
	}
	LHLinkedNode<ReactionDoneWhen*>* node = NEW(134) LHLinkedNode<ReactionDoneWhen*>(entry, NULL);
	if (count == 0)
		reaction_done_when.Head.Set(node);
	else
		last->next.Set(node);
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

// BW1W120 inlined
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

// BW1W120 inlined
float Living::CalculateDesireChangeByDistance(Object* object, float max_distance)
{
	return CalculateDesireChangeByDistance(object->Pos, max_distance);
}

// BW1W120 inlined
float Living::CalculateDesireChangeByDistance(const MapCoords& pos, float max_distance)
{
	return CalculateDesireChangeByDistance(GUtils::GetDistanceInMetres(Pos, pos), max_distance);
}

// BW1W120 005ec1e0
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

// BW1W120 005ee090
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
	centre.x = (float)Pos.x * (10.0f / 65536.0f);
	centre.z = (float)Pos.z * (10.0f / 65536.0f);
}

// BW1W120 005ec340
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
	for (LHLinkedNode<Creature*>* node = Creature::CreatureList.head.Get(); node != NULL; node = node->next.Get())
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
	for (LHLinkedNode<Creature*>* node = Creature::CreatureList.head.Get(); node != NULL; node = node->next.Get())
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
	file.WriteIt(field_0xc4);
	file.WriteIt(SpecularColor);
	file.WriteIt(field_0xd4);
	file.WritePtr((GameThing*)dance_group.Get());
	file.WriteIt(DanceIndex);
	uint32_t count = 0;
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
		count++;
	file.WriteIt(count);
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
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
	file.ReadIt(field_0xc4);
	file.ReadIt(SpecularColor);
	file.ReadIt(field_0xd4);
	file.ReadPtr((GameThing**)&dance_group);
	file.ReadIt(DanceIndex);
	uint32_t count = 0;
	file.ReadIt(count);
	LHLinkedNode<ReactionDoneWhen*>* tail = NULL;
	for (uint32_t i = 0; i < count; i++)
	{
		ReactionDoneWhen* entry = NEW(2089) ReactionDoneWhen;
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
DataPath::DataPath() : scripted_camera(NULL), TrackNo(0), EndPercentage(0.0f), Reverse(0), Frame(0.0f), FramesPerTurn(0.0f), field_0x2c(0.0f) {}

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

// BW1W120 005ef190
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
	zero.x = 0;
	zero.z = 0;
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
