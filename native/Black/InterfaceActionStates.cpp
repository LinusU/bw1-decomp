// Native, non-matching implementations of the GInterface action states that upstream has not decompiled yet.
#include <Black/Camera.h>
#include <Black/CameraModeNew3.h>
#include <Black/ControlHand.h>
#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/GestureSystem.h>
#include <Black/Game3DObject.h>
#include <Black/HandPhysicsInfo.h>
#include <Black/Player.h>
#include <Black/Game.h>
#include <Black/HandStateHolding.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/LeashStatus.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Black/Object.h>
#include <Black/PSysGlobal.h>
#include <Black/Packet.h>
#include <Black/PhysicsObject.h>
#include <Lionhead/LH3DLib/development/PhysOb.h>

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// Bits of GInterfaceFlags::field_0x9_2 that name a queued action.
static const uint8_t DROP_FLAG = 0x1;
static const uint8_t DOUBLE_APPLY_FLAG = 0x2;

// Milliseconds of fight time that one game turn allows between the start of a fight action and its end.
static const uint32_t FIGHT_ACTION_MILLISECONDS_PER_TURN = 100;

// What the landscape state answers while the button that grabbed the land is still held.
static const bool32_t INTERFACE_LANDSCAPE_HELD_RESULT = 0x14;

// Game turns of the packet latency that the prediction of a throw is run ahead by, and the most that it is run.
#define INTERFACE_PREDICTION_LATENCY_PER_TURN 100
#define INTERFACE_PREDICTION_MAX_TURNS        5
// A thrown object that is faster than this is in the air, and does not settle onto the ground.
#define INTERFACE_THROW_MIN_SPEED_SQ 1.0f

extern uint32_t PacketLatency;

// BW1W120 005d5190 BW1M119 010268f0
bool32_t GInterface::InterfaceActionStateNormal()
{
	ResetActionState();
	if (flags.Flags)
	{
		if (flags.SelectLockOff || flags.ApplyLockOff)
		{
			flags.Flags = 0;
			return true;
		}
		if (!GGame::g_game->Paused)
		{
			if (flags.RSystemInProgress)
			{
				return true;
			}
			if (flags.field_0x9_2 & DOUBLE_APPLY_FLAG)
			{
				InterfaceActionDoubleApply();
				return true;
			}
			if (flags.Select)
			{
				InterfaceActionSelect();
				return true;
			}
			if (flags.Apply)
			{
				InterfaceActionApply();
				return true;
			}
			if (flags.field_0x9_2 & DROP_FLAG)
			{
				InterfaceActionDrop();
				return true;
			}
		}
		else if (!(flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
		{
			InterfaceActionSetLandscapeMovement();
		}
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLockedSelect()
{
	if (flags.ApplyLockOff)
	{
		Object* object = Collide.object;
		if (!object)
		{
			InterfaceActionForceToNormal();
			return true;
		}
		flags.Flags = 0;
		flags.Locked = 1;
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		return InterfaceActionStateWaitForSelectLockOff();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedSelect()
{
	Object* object = Collide.object;
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		object->NetworkUnfriendlyEndLockedSelect();
		GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	}
	PSysGlobal::StopMultiPickup(status);
	return true;
}

bool32_t GInterface::InterfaceActionStateUsingRecSystem()
{
	if (!flags.SelectLockOff && !flags.ApplyLockOff)
	{
		return true;
	}
	flags.Flags = 0;
	StopUsingRSystem();
	bool32_t result;
	if (ActionState == INTERFACE_ACTION_STATE_USING_REC_SYSTEM)
	{
		result = InterfaceActionHandObjectApplyToPos();
	}
	else if (ActionState == INTERFACE_ACTION_STATE_USING_CONT_REC_SYSTEM)
	{
		result = InterfaceActionHandObjectApplyToObject();
	}
	else
	{
		result = InterfaceActionStateNormal();
	}
	ResetActionState();
	return result;
}

bool32_t GInterface::InterfaceActionStateCleanRSystem()
{
	flags.Flags = 0;
	StopUsingRSystem();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLocked()
{
	Object* object = Collide.object;
	if (!object)
	{
		return false;
	}
	if (object->IsInHandInteract())
	{
		SetActionState(INTERFACE_ACTION_STATE_LOCKED_SELECT);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForGive()
{
	if (!flags.WaitForGive)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanGive()
{
	flags.ClearWaitForGive();
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOff()
{
	Object* object = Collide.object;
	if (!object)
	{
		return false;
	}
	if (object->IsInHandInteract() && object->IsReadyForNetworkUnfriendlyEndLockedSelect() == 1)
	{
		InterfaceActionEndLockedSelect(object);
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF_COMPLETION);
		return true;
	}
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF);
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOffCompletion()
{
	Object* object = Collide.object;
	if (!object)
	{
		return false;
	}
	if (!object->IsInHandInteract())
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLandscape()
{
	if (flags.SelectLockOff)
	{
		flags.SelectLockOff = 0;
		flags.Select = 0;
	}
	if (flags.ApplyLockOff)
	{
		flags.ApplyLockOff = 0;
		flags.Apply = 0;
	}
	if (!flags.Select && !flags.Apply)
	{
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return INTERFACE_LANDSCAPE_HELD_RESULT;
}

bool32_t GInterface::InterfaceActionStateWaitForPlaceInHand()
{
	Object* object = Collide.object;
	if (!object)
	{
		return false;
	}
	if (object->IsInMagicHand())
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanApplyRelease()
{
	CHand* hand = this->hand.Get();
	if (hand && hand->CurrentState == HAND_STATES_HOLDING)
	{
		hand->HandStates.named.holding->InThrow = false;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyReleaseNoAction()
{
	if (flags.ApplyLockOff)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyRelease()
{
	if (!flags.ApplyLockOff)
	{
		return true;
	}
	MapCoords coords = Collide.pos;
	Object*   held = status->GetFirstObjectInCurrentHand();
	if (coords.InBounds() && held && held->ValidToApplyThisToMapCoord(status, coords) &&
	    ActionState != INTERFACE_ACTION_STATE_NORMAL)
	{
		CHand*           hand = GGame::g_game->MyInterface()->hand.Get();
		HandPhysicsInfo& handPhysics = hand->HandPhysics;
		Object*          thrown = GGame::g_game->MyInterface()->hand.Get()->HeldObject;
		if (thrown)
		{
			if (PhysicsObject::PredictionActive)
			{
				PhysicsObject::PredictionPhysOb.DeInitialise();
			}
			PhysicsObject::PredictionActive = true;
			PhysicsObject::PredictionObject = thrown;
			PhysicsObject::PredictionPhysOb.Initialise(thrown->Game3dObject, thrown->GetScale());
			thrown->SetUpPhysOb(&PhysicsObject::PredictionPhysOb);
			PhysOb& prediction = PhysicsObject::PredictionPhysOb;
			prediction.AngularVelocity = prediction.InertiaTensor * handPhysics.ThrowAngularVelocity;
			prediction.Velocity = handPhysics.ThrowVelocity;
			float speedSq = prediction.Velocity.DotProduct(prediction.Velocity);
			if (speedSq > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
			{
				prediction.Velocity.SetSize(PhysOb::MaximumVelocity);
			}
			bool32_t inAir = speedSq > INTERFACE_THROW_MIN_SPEED_SQ;
			prediction.AdjustToGroundLevel(true, !thrown->IsAnyKindOfTree() && !inAir);
			long turns = PacketLatency / INTERFACE_PREDICTION_LATENCY_PER_TURN;
			PhysicsObject::UpdateFakeObject(min(turns, INTERFACE_PREDICTION_MAX_TURNS));

			HandPhysicsInfo predicted;
			LHMatrix        matrix;
			prediction.FillPositionMatrixGameFriendly(matrix);
			predicted.ThrowVelocity = prediction.Velocity;
			predicted.ThrowAngularVelocity = prediction.AngularVelocity;
			predicted.HandPos = matrix.GetPos();
			prediction.Matrix.GetYXZ(&predicted.HandAngles.y, &predicted.HandAngles.x, &predicted.HandAngles.z);
			GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, predicted);
		}
	}
	else
	{
		CHand* hand = this->hand.Get();
		if (hand && hand->CurrentState == HAND_STATES_HOLDING)
		{
			hand->HandStates.named.holding->InThrow = false;
		}
	}
	return InterfaceActionApplyHandObjectToMapCoord();
}

bool32_t GInterface::InterfaceActionStateBubbleGrip()
{
	if (flags.ApplyLockOff)
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightSelect()
{
	if (flags.SelectLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightApply()
{
	if (flags.ApplyLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedApply()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - flags.field_0xc));
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToObject()
{
	if (flags.ApplyLockOff)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (!object)
		{
			return false;
		}
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - flags.field_0xc));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return InterfaceActionHandObjectApplyToObject();
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToPos()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (!object)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GetGameTurn() - flags.field_0xc));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	SpellGesturePacket.SetCastPosition(Collide.pos);
	if (Collide.pos.InBounds() && object->ValidToApplyThisToMapCoord(status, Collide.pos) == 1)
	{
		return InterfaceActionHandObjectApplyToPos();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFighting()
{
	Object*         object = Collide.object;
	CameraModeNew3* mode = NULL;
	if (GGame::g_game->GetCamera())
	{
		mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	}
	if (IsMyCreatureFighting() && mode && mode->HasFight)
	{
		if (flags.Select)
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, PACKET_TYPE_FIGHT_SELECT_TO_OBJECT, 0);
			}
			return InterfaceActionSelectInterfacePosToFight(Collide.pos);
		}
		if (flags.Apply)
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, PACKET_TYPE_FIGHT_APPLY_TO_OBJECT, 1);
			}
			return InterfaceActionApplyInterfacePosToFight(Collide.pos);
		}
	}
	else
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionEndFightAction()
{
	uint32_t elapsed = GGame::g_game->RenderTime - field_0x454;
	uint32_t limit = (GGame::g_game->data.GetGameTurn() - field_0x458 + 1) * FIGHT_ACTION_MILLISECONDS_PER_TURN;
	if ((int)elapsed >= (int)limit)
	{
		elapsed = limit;
	}
	GGame::g_game->SetPacket(PACKET_TYPE_END_FIGHT_TO_OBJECT, (long)elapsed, 0L);
	GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D()->ValidateLastFightIntersection(elapsed);
	ResetActionState();
	flags.Flags = 0;
	return true;
}

bool32_t GInterface::InterfaceActionSetEmptyHandPacket()
{
	HandPhysicsInfo info;
	Object*         held = hand.Get()->HeldObject;
	if (held && held->Game3dObject)
	{
		info.HandPos = held->Game3dObject->matrix.GetPos();
		held->Game3dObject->matrix.GetYXZ(&info.HandAngles.y, &info.HandAngles.x, &info.HandAngles.z);
	}
	else
	{
		info = status->HandPhysics;
	}
	info.ThrowVelocity.SetNull();
	info.ThrowAngularVelocity.SetNull();
	GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, info);
	GGame::g_game->SetPacket(PACKET_TYPE_EMPTY_HAND);
	return true;
}

// Milliseconds after which a click held on an object counts as a hold rather than a tap.
static const uint32_t HOLD_DELAY_MILLISECONDS = 225;
// The part of GInterfaceFlags::Flags that holds the states of the interface, rather than its buttons.
static const uint32_t INTERFACE_STATE_FLAGS_MASK = 0xff;
static const uint8_t  CLICK_FLAG_APPLY_BUTTON = 0x1;
static const float    LEASH_LENGTH_RADIUS_SCALE = 2.0f;

static uint32_t InterfaceActionElapsedThisTurn(uint32_t start_time, uint32_t start_turn)
{
	uint32_t elapsed = LH3DTech::g_current_time - start_time;
	uint32_t limit = (GGame::g_game->data.GetGameTurn() + 1 - start_turn) * FIGHT_ACTION_MILLISECONDS_PER_TURN;
	if (elapsed >= limit)
	{
		elapsed = limit;
	}
	return elapsed;
}

bool32_t GInterface::InterfaceActionStateWaitForStartLockedSelect()
{
	uint32_t elapsed = InterfaceActionElapsedThisTurn(field_0x454, field_0x458);
	Object*  object = Collide.object;
	if (!object)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		InterfaceActionTappedObject(object);
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
		return true;
	}
	if (elapsed > HOLD_DELAY_MILLISECONDS)
	{
		InterfaceActionBeginStartLockedSelect(object);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForDelayOnLeashSupply()
{
	uint32_t elapsed = InterfaceActionElapsedThisTurn(field_0x454, field_0x458);
	if (elapsed > HOLD_DELAY_MILLISECONDS)
	{
		if (!(flags.Flags & INTERFACE_STATE_FLAGS_MASK) || flags.LandscapeLocked)
		{
			flags.Apply = 1;
		}
		flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON;
		if (status->ObjectHeldInHand())
		{
			return InterfaceActionApplyObjectInHand();
		}
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	if (flags.ApplyLockOff)
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForHandPluck()
{
	uint32_t elapsed = InterfaceActionElapsedThisTurn(field_0x454, field_0x458);
	Object*  object = Collide.object;
	if (!object)
	{
		return false;
	}
	CHand*   my_hand = hand.Get();
	bool32_t tugging = (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && !object->IsInHandInteract();
	if (field_0x450 && elapsed >= HOLD_DELAY_MILLISECONDS && !my_hand->HeldObject)
	{
		my_hand->Tugging = false;
	}
	if (tugging ? elapsed < HOLD_DELAY_MILLISECONDS : !my_hand->HasPluckedObject())
	{
		if (flags.ApplyLockOff)
		{
			StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
			if (my_hand->HeldObject)
			{
				my_hand->ThrowObject();
			}
			if (elapsed <= HOLD_DELAY_MILLISECONDS)
			{
				InterfaceActionTappedObject(object);
			}
			ResetActionState();
			flags.Flags = 0;
		}
		return true;
	}
	if (InterfaceActionPlaceInHand(object) == 1)
	{
		StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
		if (!object->IsLiving())
		{
			StartImmersion(IMMERSION_EFFECT_TYPE_UPROOT, IMM_EFFECT_DONT_CHANGE);
		}
		return true;
	}
	flags.Flags = 0;
	ResetActionState();
	my_hand->ThrowObject();
	StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
	return true;
}

bool32_t GInterface::InterfaceActionStateLeashInteract()
{
	GameThingWithPos* attached = status->LeashStatus->ObjectAttachedTo;
	if (!attached)
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
		return true;
	}
	if (flags.ApplyLockOff)
	{
		LHPoint hand_pos = hand.Get()->position;
		LHPoint attached_pos = attached->Pos.ConvertToLHPoint();
		float   dx = hand_pos.x - attached_pos.x;
		float   dy = hand_pos.y - attached_pos.y;
		float   dz = hand_pos.z - attached_pos.z;
		float   length = sqrtf(dx * dx + dy * dy + dz * dz);
		float   min_length = attached->Get2DRadius() * LEASH_LENGTH_RADIUS_SCALE;
		if (length <= min_length)
		{
			length = min_length;
		}
		GGame::g_game->SetPacket(PACKET_TYPE_SET_LEASH_LENGTH, length);
		if (Collide.pos.x || Collide.pos.z || Collide.pos.altitude != 0.0f)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_MAP_COORD, Collide.pos);
		}
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}
