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
#include <Black/Object.h>
#include <Black/PSysGlobal.h>
#include <Black/Packet.h>

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// Bits of GInterfaceFlags::field_0x9_2 that name a queued action.
static const uint8_t DROP_FLAG = 0x1;
static const uint8_t DOUBLE_APPLY_FLAG = 0x2;

// Milliseconds of fight time that one game turn allows between the start of a fight action and its end.
static const uint32_t FIGHT_ACTION_MILLISECONDS_PER_TURN = 100;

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
	}
	return true;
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
