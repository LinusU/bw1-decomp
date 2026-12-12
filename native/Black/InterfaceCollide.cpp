// Native implementation of the interface collision results that upstream has not decompiled yet.
#include <Black/InterfaceCollide.h>

#include <Black/CameraModeNew3.h>
#include <Black/Creature.h>
#include <Black/Game.h>
#include <Black/Interface.h>
#include <Black/InterfaceActionState.h>
#include <Black/InterfaceStatus.h>
#include <Black/Object.h>
#include <Black/camerahelp.h>

// Remembers the object under the cursor, but only if the player can interact with it.
// BW1W120 005d5e40 BW1M119 inlined
void GInterfaceCollide::SetObject(Object* new_object, float distance)
{
	if (new_object != NULL && new_object->IsInteractable() == 1)
	{
		object = new_object;
		ObjectDistance = distance;
	}
	else
	{
		ClearObject();
	}
}

// Forgets the object under the cursor if the player can no longer interact with it.
// BW1W120 005d5df0 BW1M119 inlined
void GInterfaceCollide::ValidateObject()
{
	if (object != NULL)
	{
		if (object->IsInteractable())
		{
			return;
		}
		ClearObject();
	}
}

// Distance the camera may not cross while the hand is over something.
static const int HAND_NO_CROSS_DISTANCE = 250;

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// What the interface does about the hand for each action state.
struct HandStateTableEntry
{
	HAND_STATE (GInterface::*Calculate)();
	HAND_STATE State;
	bool       NoCross;
};

static const HandStateTableEntry HandStateTable[INTERFACE_ACTION_STATE_LAST] = {
	/* NORMAL */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* GUI */ {NULL, HAND_STATE_OVER_GAME_PANEL, true},
	/* LANDSCAPE */ {&GInterface::CalculateHandLandscapeState, HAND_STATE_NONE, false},
	/* WAIT_FOR_SELECT_LOCKED */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* LOCKED_SELECT */ {&GInterface::CalculateHandStateLockedSelect, HAND_STATE_NONE, false},
	/* WAIT_FOR_SELECT_LOCK_OFF */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* WAIT_FOR_SELECT_LOCK_OFF_COMPLETION */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* WAIT_FOR_PLACE_IN_HAND */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* USING_REC_SYSTEM */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* USING_CONT_REC_SYSTEM */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* HAND_OBJECT_LOCKED_APPLY_TO_POS */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* HAND_OBJECT_LOCKED_APPLY_TO_OBJECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_APPLY_RELEASE */ {NULL, HAND_STATE_IN_THROW, false},
	/* WAIT_FOR_HAND_PLUCK */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* INTERFACE_OFF */ {&GInterface::CalculateHandStateIntOff, HAND_STATE_NONE, false},
	/* WAIT_FOR_GIVE */ {NULL, HAND_STATE_WAIT_FOR_GIVE, true},
	/* FIGHTING */ {NULL, HAND_STATE_FIGHT, false},
	/* BUBBLE_GRIP */ {NULL, HAND_STATE_BUBBLE_GRIP, true},
	/* WAIT_FOR_APPLY_RELEASE_NO_ACTION */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_START_LOCKED_SELECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_DELAY_ON_LEASH_SUPPLY */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* LEASH_INTERACT */ {NULL, HAND_STATE_LEASH_INTERACT, true},
	/* FIGHT_APPLY */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* FIGHT_SELECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
};

// BW1W120 005d7e40 BW1M119 01077010
void GInterface::CalculateHandState()
{
	if (!IsActive())
	{
		HandState.hand_state = HAND_STATE_OFF;
		return;
	}
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		HandState.hand_state = HAND_STATE_INSIDE_CITADEL;
		return;
	}
	const HandStateTableEntry& entry = HandStateTable[ActionState];
	if (entry.Calculate == NULL)
	{
		HandState.hand_state = entry.State;
		if (entry.NoCross)
		{
			CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		}
		return;
	}
	HAND_STATE state = (this->*entry.Calculate)();
	HandState.hand_state = state != HAND_STATE_NONE ? state : CalculateHandStateNormal();
}

// BW1W120 005d7f20 BW1M119 01077820
HAND_STATE GInterface::CalculateHandStateNormal()
{
	Object* object = Collide.object;
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held == NULL)
		{
			return HAND_STATE_NORMAL;
		}
		return held->IsSpellSeed() ? HAND_STATE_HAS_MAGIC : HAND_STATE_OBJECT_IN_HAND;
	}
	if (Collide.leash != NULL)
	{
		CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		return HAND_STATE_OVER_LEASH;
	}
	if (object == NULL)
	{
		if (Collide.bubble != NULL)
		{
			CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
			return HAND_STATE_OVER_BUBBLE;
		}
		return HAND_STATE_NORMAL;
	}
	if (!object->IsInteractable())
	{
		return HAND_STATE_NORMAL;
	}
	if (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction())
	{
		CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		if (object->ValidForLockedSelectProcess(status) == 1)
		{
			if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
			{
				return HAND_STATE_NORMAL;
			}
			return HAND_STATE_CAN_SELECT_LOCK;
		}
		if (object->ValidForLockedApplyProcess(status) == 1)
		{
			if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Apply)
			{
				return HAND_STATE_APPLY_LOCK;
			}
			return HAND_STATE_CAN_APPLY_LOCK;
		}
		if (object->ValidForPlaceInHand(status) == 1 && !object->IsCannotBePickedUp())
		{
			return HAND_STATE_CAN_PICK_UP;
		}
	}
	return object->IsInteractable() ? HAND_STATE_OVER_OBJECT : HAND_STATE_NORMAL;
}

// BW1W120 005d8090 BW1M119 010a2800
HAND_STATE GInterface::CalculateHandLandscapeState()
{
	if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
	{
		if (flags.field_0x10_0 && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ZOOM))
		{
			return HAND_STATE_ZOOM_LANDSCAPE;
		}
		return HAND_STATE_GRIP_LANDSCAPE;
	}
	return HAND_STATE_NONE;
}

// BW1W120 005d80c0 BW1M119 inlined
HAND_STATE GInterface::CalculateHandStateLockedSelect()
{
	Object* object = Collide.object;
	if (object == NULL)
	{
		return HAND_STATE_NORMAL;
	}
	if (object->info->type == OBJECT_TYPE_CREATURE)
	{
		return object->CastCreature()->FightStarted ? HAND_STATE_SELECT_LOCK : HAND_STATE_CREATURE_INTERACTION;
	}
	return HAND_STATE_SELECT_LOCK;
}

// BW1W120 005d8100 BW1M119 0136d4a0
HAND_STATE GInterface::CalculateHandStateIntOff()
{
	if (InGameEditor())
	{
		return CalculateHandStateNormal();
	}
	return HAND_STATE_OFF;
}
