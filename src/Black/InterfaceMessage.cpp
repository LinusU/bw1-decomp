#include "GameTimeConstants.h"
#include "InterfaceMessageBuffer.h"

#include "ColourConstants.h" /* For White */
#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/HelpProfile.h>
#include <Black/LeashStatus.h>
#include <Black/Camera.h>
#include <Black/Creature.h>
#include <Black/CameraModeNew3.h>
#include <Black/CreaturePhysical.h>
#include <Black/VirtualInfluence.h>
#include <Black/WorshipSpellIcon.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#define INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE 308
#define INTERFACE_RECORD_DEFAULT_PATH   "InterfaceRecord.hnd"
#define INTERFACE_RECORD_TRICON_FRAMES  20
#define INTERFACE_RECORD_OBJECT_RADIUS  3.0f
#define INTERFACE_RECORD_OBJECT_MAX_GAP 2.5f
#define INTERFACE_RECORD_NO_OBJECT_SUB  9999

// BW1W120 005db4b0 BW1M119 inlined
static bool IsApplyMessage(INTERFACE_MESSAGE_TYPES message);

namespace
{
// A message that has been processed asks for the interface action to run, unless it was just the cursor moving.
const bool    MESSAGE_RUNS_INTERFACE_ACTION[_INTERFACE_MESSAGE_TYPES_COUNT] = {false, true, true, true,
                                                                               true,  true, true, false};

const uint8_t INTERFACE_LOCK_MASK = 0xff;

const uint8_t INTERFACE_LOCK_LANDSCAPE = 0x1;

const uint8_t CLICK_FLAG_APPLY_BUTTON_DOWN = 0x1;

const uint8_t CLICK_FLAG_MOVE_BUTTON_DOWN = 0x2;

// Set together with Apply when the apply button was double clicked.
const uint8_t DOUBLE_APPLY_FLAG = 0x2;

// Buttons only count when nothing locks the interface, or only the landscape does.
bool InterfaceAcceptsButtons(const GInterfaceFlags& flags)
{
	uint8_t locks = flags.Flags & INTERFACE_LOCK_MASK;
	return locks == 0 || (locks & INTERFACE_LOCK_LANDSCAPE);
}
}

// Only the mouse movement carries a screen position; the others are the buttons.
static bool MessageHasHandler(INTERFACE_MESSAGE_TYPES message)
{
	return message < INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED;
}

static bool MessageCarriesPosition(INTERFACE_MESSAGE_TYPES message)
{
	return message == INTERFACE_MESSAGE_TYPES_0;
}

// How a recorded hand session is laid out on disk, field for field as the x86 game wrote it.
struct InterfaceRecordFrame
{
	uint32_t Message;
	float    HandPhysics[12];
	float    ScreenX;
	float    ScreenY;
	float    CameraPosition[3];
	float    CameraFocus[3];
	int32_t  ActiveTricons;
	float    TriconRotateAngle;
	uint32_t SpaceKeyChanged;
	uint32_t Turn;
	float    ObjectDistance;
	float    ObjectPos[3];
	uint32_t ObjectType;
	uint32_t ObjectSubType;
};

namespace
{
// BW1W120 00d18854
uint32_t PlayBackFramesRead;

// BW1W120 00d18858
uint32_t PlayBackFileSize;

// BW1W120 00d1885c
uint32_t LastRecordedSpaceKey;

// BW1W120 00d185a8
LHReleasedOSFile RecordFile;
}

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

// BW1W120 005d98e0 BW1M119 010a0c10
bool32_t GInterface::MessageSetSelect()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.Select = 1;
	}
	flags.ClickFlags |= CLICK_FLAG_MOVE_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9900 BW1M119 010a0d50
bool32_t GInterface::MessageSetSelectLockOff()
{
	flags.SelectLockOff = 1;
	flags.ClickFlags &= ~CLICK_FLAG_MOVE_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9910 BW1M119 01370ca0
bool32_t GInterface::MessageSetApply()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.Apply = 1;
	}
	flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9930 BW1M119 01370ad0
bool32_t GInterface::MessageSetDoubleApply()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.field_0x9_2 |= DOUBLE_APPLY_FLAG;
		flags.Apply = 1;
		flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	}
	flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9960 BW1M119 01370c30
bool32_t GInterface::MessageSetApplyLockOff()
{
	flags.ApplyLockOff = 1;
	flags.ClickFlags &= ~CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9970 BW1M119 0100f560
bool32_t GInterface::MessageSetScreenCursorXY(LHCoord* position)
{
	ScreenCursorChangeXY.x = position->x - ScreenCursorXY.x;
	ScreenCursorChangeXY.y = position->y - ScreenCursorXY.y;
	ScreenCursorXY = *position;
	if (ScreenCursorChangeXY.x != 0 || ScreenCursorChangeXY.y != 0)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_1);
	}
	return true;
}

// BW1W120 005d99c0 BW1M119 010a0cb0
bool32_t GInterface::MessageSetScrollZoomToPos()
{
	if (IsActive() && ActionState != INTERFACE_ACTION_STATE_GUI)
	{
		flags.DoubleClicked = 1;
	}
	return true;
}

// BW1W120 005d99e0 BW1M119 0109bda0
bool32_t GInterface::LocalMessageSetScreenCursorXY(LHCoord* position)
{
	LocalScreenCursorXY = *position;
	SendScreenCursorCollision(position);
	AddToRSystem(position);
	return true;
}

// The first byte of the flags says what is locking the interface, if anything.
// BW1W120 005d9a10 BW1M119 010987d0
void GInterface::PreMessageProcess()
{
	if (flags.Flags & INTERFACE_LOCK_MASK)
	{
		return;
	}
	flags.Flags = 0;
}

// BW1W120 005d9a20 BW1M119 01074d60
void GInterface::ProcessMessageBuffer()
{
	GInterfaceCollide saved_collide = Collide;
	bool32_t          processed = false;

	if (IsPlayBack(0))
	{
		NextPlayBack(false, &processed);
	}
	else
	{
		for (unsigned short index = 0; index < MessageBuffers.Count; index++)
		{
			PreMessageProcess();
			GInterfaceMessage* message = &MessageBuffers.Messages[index];
			MessageBuffers.RecordCheck(message);
			processed |= ProcessMessage(message);
		}
	}
	if (!processed)
	{
		InterfaceActionProcess();
	}
	MessageBuffers.Count = 0;
	if (flags.Flags & INTERFACE_LOCK_MASK)
	{
		saved_collide.SetObject(Collide.object, FLT_MAX);
	}
	Collide = saved_collide;
}

// Does what one message says, and runs the interface action when the message needs it to.
// BW1W120 005d9bc0 BW1M119 01096580
bool32_t GInterface::ProcessMessage(GInterfaceMessage* message)
{
	if (!(flags.Flags & INTERFACE_LOCK_MASK))
	{
		Collide = message->Collide;
	}

	switch (message->Message)
	{
	case INTERFACE_MESSAGE_TYPES_0:
		MessageSetScreenCursorXY(&message->Position);
		LocalMessageSetScreenCursorXY(&message->Position);
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
		MessageSetSelect();
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
		MessageSetSelectLockOff();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		MessageSetApply();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		MessageSetApplyLockOff();
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_DOUBLE_CLICK:
		MessageSetScrollZoomToPos();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_DOUBLE_CLICK:
		MessageSetDoubleApply();
		break;
	default:
		break;
	}

	if (!MESSAGE_RUNS_INTERFACE_ACTION[message->Message] && !flags.IsSelect())
	{
		return false;
	}
	InterfaceActionProcess();
	return true;
}

// BW1W120 005d9d80 BW1M119 010042e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message, LHCoord* position)
{
	if (MessageHasHandler(message))
	{
		if (!MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide, position);
	}
	return true;
}

// BW1W120 005d9dd0 BW1M119 0109e2e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message)
{
	if (MessageHasHandler(message))
	{
		if (MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide);
	}
	return true;
}

// BW1W120 005d9e80 BW1M119 01370430
void GInterfaceMessageBuffer::Init(unsigned short capacity)
{
	if (Messages == NULL)
	{
		Messages = NEW(INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE) GInterfaceMessage[capacity]();
		Capacity = capacity;
	}
	Count = 0;
}

// BW1W120 005d9f10 BW1M119 0109e1e0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	slot.Position = *position;
	return true;
}

// BW1W120 005d9fb0 BW1M119 0109e0a0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	return true;
}

// BW1W120 005da100 BW1M119 013725b0
GAME_RETURNS GInterface::ApplyChangesToHand(GAME_RETURNS ret, Object* object, const MapCoords* coords)
{
	if (ret == GAME_RETURNS_TO_BE_DELETED)
	{
		return GAME_RETURNS_NONE;
	}
	if (ret != GAME_RETURNS_RESOURCE_TAKEN && (ret == 1 || object == status->GetFirstObjectInCurrentHand()))
	{
		Reaction::SetActiveAllReactionsInitiatedByObject(object, true);
		if (ret == GAME_RETURNS_REMOVE_FROM_HAND)
		{
			if (RemoveFromCurrentHand() != object)
			{
				return GAME_RETURNS_NONE;
			}
		}
		else if (ret == GAME_RETURNS_PLACE_ON_MAP)
		{
			if (coords == NULL)
			{
				return GAME_RETURNS_NONE;
			}
			if (RemoveFromCurrentHand() == object)
			{
				object->Pos = *coords;
				object->InsertMapObject();
			}
			return ret;
		}
		else if (ret == GAME_RETURNS_REMOVE_FROM_HAND_UNCHECKED)
		{
			status->RemoveFromCurrentHand();
		}
	}
	return ret;
}

// BW1W120 005da1a0 BW1M119 013723c0
bool32_t GInterface::ApplyInterfaceObjectToHandObject(Object* target, GestureSystemPacketData* packet)
{
	InterfaceActionApplyRecievedPacket();
	if (target != NULL && target->IsInteractable() && status->HandHoldingSomething)
	{
		Object* hand_object = status->GetFirstObjectInCurrentHand();
		if (hand_object == NULL || !hand_object->IsInteractable())
		{
			return false;
		}
		if (hand_object->ValidToApplyThisToObject(status, target) == 1)
		{
			MapCoords    target_pos = target->Pos;
			GAME_RETURNS ret = (GAME_RETURNS)hand_object->ApplyThisToObject(status, target, packet);
			if (GGame::g_game->MyInterface() == this)
			{
				GGame::g_game->help_profile->Trigger(target->IsSacrificeAltar() ? HELP_EVENT_TYPE_7
				                                                                : HELP_EVENT_TYPE_6);
			}
			return ApplyChangesToHand(ret, hand_object, &target_pos);
		}
		return false;
	}
	InterfaceActionForceToNormal();
	return true;
}

// BW1W120 005da2d0 BW1M119 013721d0
bool32_t GInterface::GiveHandObjectToInterfaceObject(Object* target, int give_value)
{
	InterfaceActionApplyRecievedPacket();
	Object* hand_object = status->GetFirstObjectInCurrentHand();
	if (target == NULL || !target->IsInteractable() || hand_object == NULL || !hand_object->IsInteractable())
	{
		InterfaceActionForceToNormal();
		return true;
	}
	if (target->InterfaceValidToGiveObject(status, hand_object) != 1)
	{
		return true;
	}
	if (GGame::g_game->MyInterface() == this)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_5);
	}
	Creature* creature = dynamic_cast<Creature*>(target);
	if (creature != NULL && !(creature->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		if (GGame::g_game->MyInterface() == this)
		{
			hand.Get()->GiveToCreature(creature);
		}
		creature->GetCreature3D()->field_0x5794 = give_value;
		creature->TakeFromPlayersHand(status);
		return true;
	}
	GAME_RETURNS ret = target->InterfaceGiveObject(status, hand_object);
	return ApplyChangesToHand(ret, hand_object, NULL);
}

// BW1W120 005da400 BW1M119 01372050
bool32_t GInterface::ApplyCoordToHandObject(GestureSystemPacketData* packet)
{
	MapCoords coords(packet->Position);
	InterfaceActionApplyRecievedPacket();
	if (!status->HandHoldingSomething)
	{
		InterfaceActionForceToNormal();
		return false;
	}
	Object* hand_object = status->GetFirstObjectInCurrentHand();
	status->influence->Process();
	if (hand_object->IsAvailable() && hand_object->ValidToApplyThisToMapCoord(status, coords) == 1)
	{
		GAME_RETURNS ret = (GAME_RETURNS)hand_object->ApplyThisToMapCoord(status, coords, packet);
		return ApplyChangesToHand(ret, hand_object, &coords);
	}
	return false;
}

// Starts the fight of the creature that is fighting with the spot on the land, or shows that it cannot.
// BW1W120 005da4d0 BW1M119 01371ec0
bool32_t GInterface::SelectMapCoordToFight(const MapCoords& coords)
{
	Creature* fighter = GetFightingObject();
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() && fighter->ValidToSelectFightThisToMapCoord(status, coords) == 1)
	{
		return fighter->SelectFightThisToMapCoord(status, coords) == 1;
	}
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

// Fights with the spot on the land that was selected, or shows that it cannot.
// BW1W120 005da590 BW1M119 01371d30
bool32_t GInterface::ApplyMapCoordToFight(const MapCoords& coords)
{
	Creature* fighter = GetFightingObject();
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() && fighter->ValidToApplyFightThisToMapCoord(status, coords) == 1)
	{
		return fighter->ApplyFightThisToMapCoord(status, coords) == 1;
	}
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

// BW1W120 005da650 BW1M119 01371be0
bool32_t GInterface::TapInterfaceObject(Object* object)
{
	if (object != NULL && object->IsInteractable() && object->InterfaceValidToTap(status) == 1)
	{
		if (GGame::g_game->MyInterface() == this)
		{
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_8);
		}
		if (object->IsRock())
		{
			GetPlayer()->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_BREAK_ROCKS, object,
			                                               MAGIC_TYPE_NONE);
		}
		return object->InterfaceTap(status);
	}
	return false;
}

// BW1W120 005da6f0 BW1M119 01371930
void GInterface::PlaceObjectInMagicHand(Object* object)
{
	if (object != NULL && object->IsInteractable() && status->IsSpaceInHands() &&
	    !(object->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) &&
	    object->ValidForPlaceInHand(status) == 1 && !object->IsCannotBePickedUp() &&
	    !(object->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) &&
	    !(object->GameThing::Flags & GAME_THING_FLAG_PSYS_FLYING))
	{
		bool32_t placed = object->InterfaceSetInMagicHand(status);
		if (object->fire_effect.Get() != NULL)
		{
			object->fire_effect->StartedMoving(!object->IsVillager(NULL));
		}
		if (placed == 1)
		{
			FireFly::CheckForFireFly(object->Pos);
			if (status->AddToCurrentHandArray(object) != 1)
			{
				InterfaceActionForceToNormal();
				if (object->IsAvailable())
				{
					object->InsertMapObject();
				}
				return;
			}
			Reaction::CreateReaction(status, REACTION_REACT_TO_HAND_PICK_UP, GetPlayer(), true);
			if (GGame::g_game->MyInterface() == this)
			{
				if ((object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && object->life >= 0.0f)
				{
					GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_3);
				}
				else
				{
					GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_2);
				}
			}
		}
		else
		{
			InterfaceActionForceToNormal();
		}
	}
	else
	{
		InterfaceActionForceToNormal();
		return;
	}
	if (GGame::g_game->MyInterface() == this)
	{
		hand.Get()->SetHeldObject(status->GetFirstObjectInCurrentHand());
	}
}

// BW1W120 005da8a0 BW1M119 01371860
bool32_t GInterface::ApplyUnlockProcess(Object* object, unsigned long unlock_value)
{
	status->UnlockValue = unlock_value;
	if (object != NULL && object->IsInteractable())
	{
		return object->ApplyUnlockProcess(status);
	}
	InterfaceActionForceToNormal();
	return false;
}

// BW1W120 005da8f0 BW1M119 01371770
bool32_t GInterface::EmptyHand()
{
	if (status->HandHoldingSomething)
	{
		Object* hand_object = status->GetFirstObjectInCurrentHand();
		if (hand_object != NULL && hand_object->IsAvailable())
		{
			GAME_RETURNS ret = (GAME_RETURNS)hand_object->ThrowObjectFromHand(status, true);
			if (ret != GAME_RETURNS_RESOURCE_TAKEN)
			{
				return ApplyChangesToHand(ret, hand_object, NULL);
			}
		}
	}
	return true;
}

// BW1W120 005da950 BW1M119 01371640
bool32_t GInterface::StartLockedSelect(Object* object)
{
	if (object != NULL && object->IsInteractable() && !(object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		object->NetworkFriendlyStartLockedSelect(status);
		status->SetObjectInteract(object);
		object->Flags |= GAME_THING_WITH_POS_FLAG_INTERACTING;
		Creature* creature = dynamic_cast<Creature*>(object);
		if (creature != NULL)
		{
			LH3DCreature* creature3d = creature->GetCreature3D();
			memcpy(creature3d->SafeBuffer1, creature3d->SafeBuffer0, creature3d->NumBoneMatrices * sizeof(LHMatrix));
			creature->DestroySpell();
		}
		return true;
	}
	InterfaceActionForceToNormal();
	return false;
}

// BW1W120 005daa10 BW1M119 01371560
bool32_t GInterface::EndLockedSelect(Object* object)
{
	if (object == NULL || !object->IsInteractable())
	{
		InterfaceActionForceToNormal();
		if (object == NULL)
		{
			return false;
		}
	}
	object->NetworkFriendlyEndLockedSelect(status);
	status->SetObjectInteract(NULL);
	object->Flags &= ~GAME_THING_WITH_POS_FLAG_INTERACTING;
	return true;
}

// BW1W120 005daa70 BW1M119 01371480
bool32_t GInterface::InteractWithMapCoordObject(Object* object)
{
	if (object != NULL && object->IsInteractable() && object->InterfaceValidToInteractAsMapCoordsObject(status))
	{
		return object->InterfaceInteractAsMapCoordsObject(status);
	}
	InterfaceActionForceToNormal();
	return false;
}

// BW1W120 005daad0 BW1M119 013713a0
bool32_t GInterface::FightApplyToObject(Object* object, unsigned long action)
{
	if (object != NULL && object->IsInteractable())
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature != NULL)
		{
			creature->physical->Creature3d->AddToFightQueue(action, false);
			return true;
		}
	}
	return false;
}

// BW1W120 005dab20 BW1M119 01371310
bool32_t GInterface::EndFightToObject(unsigned long time)
{
	Creature* creature = GetPlayer()->GetCreature();
	if (creature != NULL)
	{
		creature->physical->Creature3d->ValidateFightEvent(time);
		return true;
	}
	return false;
}

// BW1W120 005dab50 BW1M119 01371230
bool32_t GInterface::FightSelectToObject(Object* object, unsigned long action)
{
	if (object != NULL && object->IsInteractable())
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature != NULL)
		{
			creature->physical->Creature3d->AddToFightQueue(action, true);
			return true;
		}
	}
	return false;
}

// BW1W120 005daba0 BW1M119 01371160
bool32_t GInterface::InterfaceRequestSpell(SPELL_SEED_TYPE type)
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpell(status, type) == 1)
	{
		return player->RequestSpell(status, type);
	}
	return false;
}

// BW1W120 005dabf0 BW1M119 013710b0
bool32_t GInterface::InterfaceRequestSpellPrevious()
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpellPrevious(status) == 1)
	{
		return player->RequestSpellPrevious(status);
	}
	return false;
}

// BW1W120 005dac30 BW1M119 01370fe0
bool32_t GInterface::RequestPowerUp(WorshipSpellIcon* icon, POWER_UP_TYPE type)
{
	if (icon != NULL && icon->ValidForRequestSpellPowerUp(status, type) == 1)
	{
		return icon->RequestSpellPowerUp(status, type);
	}
	return false;
}

// BW1W120 005dad60 BW1M119 013742f0
void GInterface::StartPlayBack(char* path, uint32_t task, bool32_t without_hand_modify)
{
	if (!without_hand_modify)
	{
		if (status->HandHoldingSomething)
		{
			InterfaceActionSetEmptyHandPacket();
		}
		GetPlayer()->CancelAllSpellsCharging(status);
		GLeashStatus* leash_status = status->LeashStatus;
		if (leash_status->Activated && leash_status->ObjectAttachedTo == NULL)
		{
			leash_status->SetOn(GetPlayer()->GetCreature(), false);
		}
	}
	if (IsSpecificPlayback)
	{
		EndPlayBack();
	}
	GGame::g_game->SetSpeed(1.0f);
	IsAnyPlayback = task;
	if (!GGame::g_game->help_system->WideScreen)
	{
		GGame::g_game->help_system->SetWideScreen(true, 0);
	}
	GGame::g_game->help_system->SetWideScreenTrasitionOff();
	GGame::g_game->MyInterface()->SetActive(true);

	LH_FILE_RESULT result = file.Open(path != NULL ? path : INTERFACE_RECORD_DEFAULT_PATH, LH_FILE_READ_ONLY);
	file.Seek(0, LH_SEEK_END, &PlayBackFileSize);
	file.Seek(0, LH_SEEK_BEGIN, NULL);
	PlayBackFramesRead = 0;
	if (result == LH_FILE_RESULT_OK)
	{
		PlayBackFirstTurn = NextPlayBack(true, NULL);
		PlayBackStartTime = GGame::g_game->RenderTime;
		IsSpecificPlayback = 1;
		SetTurnOffMouseMove(true);
	}
	else
	{
		IsSpecificPlayback = 0;
	}
}

// BW1W120 005daee0 BW1M119 01373800
uint32_t GInterface::NextPlayBack(bool32_t first, bool32_t* processed)
{
	uint32_t             turn = GGame::g_game->RenderTime;
	uint32_t             frame_turn = 0;
	bool32_t             any_processed = false;
	InterfaceRecordFrame frame;
	size_t               bytes_read = 0;

	memset(&frame, 0, sizeof(frame));
	file.Read(&frame, sizeof(frame), &bytes_read);
	PlayBackFramesRead += bytes_read;
	GGame::g_game->SetSpeed(1.0f);

	while (bytes_read == sizeof(frame))
	{
		uint32_t frame_index = PlayBackFramesRead / sizeof(frame);
		uint32_t frame_count = PlayBackFileSize / sizeof(frame);
		frame_turn = frame.Turn;

		if (!first && frame.Turn - PlayBackFirstTurn > turn - PlayBackStartTime)
		{
			file.Seek(-(long)sizeof(frame), LH_SEEK_CURRENT, NULL);
			PlayBackFramesRead -= sizeof(frame);
			break;
		}
		GScript* script = GGame::g_game->script;
		if (script->HandDemoWithPause && script->HandDemoTrigger)
		{
			PlayBackStartTime = PlayBackFirstTurn - frame.Turn + turn;
			file.Seek(-(long)sizeof(frame), LH_SEEK_CURRENT, NULL);
			PlayBackFramesRead -= sizeof(frame);
			break;
		}

		LHCoord coord(0, 0);
		if (frame.Message == INTERFACE_MESSAGE_TYPES_0)
		{
			LH3DWideScreen::GetScreenPos(frame.ScreenX, frame.ScreenY, &coord);
			LHSys::TheSystem.mouse.SetPosition(&coord);
		}
		else
		{
			memcpy(&GGame::g_game->MyPlayer()->GetRenderHand()->HandPhysics, frame.HandPhysics,
			       sizeof(frame.HandPhysics));
		}
		CameraModeNew3::ActiveTricons = frame.ActiveTricons;
		if (frame_index < INTERFACE_RECORD_TRICON_FRAMES || frame_count - frame_index < INTERFACE_RECORD_TRICON_FRAMES)
		{
			CameraModeNew3::ActiveTricons = 0;
		}
		LHPoint position(frame.CameraPosition[0], frame.CameraPosition[1], frame.CameraPosition[2]);
		LHPoint focus(frame.CameraFocus[0], frame.CameraFocus[1], frame.CameraFocus[2]);
		GGame::g_game->GetCamera()->SetPositionAndFocus(position, focus);
		LH3DTech::UpdateCamera(position, focus);
		if (frame.SpaceKeyChanged)
		{
			script->HandDemoTrigger = true;
		}

		GInterfaceCollide       collide = Collide;
		INTERFACE_MESSAGE_TYPES message_type = (INTERFACE_MESSAGE_TYPES)frame.Message;
		if (IsApplyMessage(message_type))
		{
			if (frame.ObjectType == 0)
			{
				collide.ClearObject();
			}
			else
			{
				MapCoords recorded_pos;
				memcpy(&recorded_pos, frame.ObjectPos, sizeof(frame.ObjectPos));
				SCRIPT_OBJECT_TYPE object_type = (SCRIPT_OBJECT_TYPE)frame.ObjectType;
				Object*            current = collide.object;
				if (current == NULL || current->GetScriptObjectType() != object_type ||
				    GScript::GetSubType(current) != frame.ObjectSubType ||
				    GUtils::GetDistanceInMetres(current->Pos, recorded_pos) >= INTERFACE_RECORD_OBJECT_MAX_GAP)
				{
					GameThingWithPos* found = (GameThingWithPos*)GScript::FindNearPos(
						recorded_pos, GScript::FindNearGeneralCheck, object_type, frame.ObjectSubType,
						INTERFACE_RECORD_OBJECT_RADIUS);
					if (found != NULL && found->IsObject())
					{
						collide.pos.SetToZero();
						collide.PosDistance = FLT_MAX;
						collide.ClearObject();
						collide.ClearBubble();
						collide.ClearLeash();
						collide.SetObject((Object*)found, frame.ObjectDistance);
					}
				}
			}
		}

		GInterfaceMessage message;
		message.Message = message_type;
		message.Collide = collide;
		message.Position = coord;
		any_processed |= ProcessMessage(&message);

		if (first)
		{
			if (processed != NULL)
			{
				*processed = any_processed;
			}
			return frame_turn;
		}
		bytes_read = 0;
		file.Read(&frame, sizeof(frame), &bytes_read);
		PlayBackFramesRead += bytes_read;
	}
	if (bytes_read != sizeof(frame))
	{
		EndPlayBack();
	}
	if (processed != NULL)
	{
		*processed = any_processed;
	}
	return frame_turn;
}

// BW1W120 005db3f0 BW1M119 01373720
void GInterface::EndPlayBack()
{
	if (IsSpecificPlayback != 0)
	{
		if (GGame::g_game->help_system->HelpSystemOn)
		{
			GGame::g_game->MyInterface()->SetActive(false);
		}
		file.Close();
		PlayBackFileSize = 0;
		PlayBackFramesRead = 0;
		IsSpecificPlayback = 0;
		IsAnyPlayback = 0;
		SetTurnOffMouseMove(false);
		GGame::g_game->script->HandDemoWithPause = false;
	}
}

// BW1W120 005db4b0 BW1M119 inlined
static bool IsApplyMessage(INTERFACE_MESSAGE_TYPES message)
{
	return message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED ||
	       message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED ||
	       message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_DOUBLE_CLICK;
}

// BW1W120 005db4d0 BW1M119 01013c00
void GInterfaceMessageBuffer::RecordCheck(GInterfaceMessage* message)
{
	if (!IsRecording)
	{
		return;
	}
	EnterCriticalSection(&LHScreen::CriticalSection);

	uint8_t  space_key = LHSys::TheSystem.keyboard.KeyState[LHKEY_SPACE_BAT];
	uint32_t space_changed = 0;
	if (space_key != LastRecordedSpaceKey)
	{
		LastRecordedSpaceKey = space_key;
		space_changed = space_key;
	}

	InterfaceRecordFrame frame;
	memset(&frame, 0, sizeof(frame));
	frame.Message = message->Message;
	frame.Turn = GGame::g_game->RenderTime;
	LH3DWideScreen::GetPercentage(message->Position, &frame.ScreenX, &frame.ScreenY);
	LHPoint position = GGame::g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
	LHPoint focus = GGame::g_game->GetCamera()->CameraHeadingZoomer.GetCurrentValue();
	frame.CameraPosition[0] = position.x;
	frame.CameraPosition[1] = position.y;
	frame.CameraPosition[2] = position.z;
	frame.CameraFocus[0] = focus.x;
	frame.CameraFocus[1] = focus.y;
	frame.CameraFocus[2] = focus.z;
	frame.ActiveTricons = CameraModeNew3::ActiveTricons;
	frame.TriconRotateAngle = 0.0f;
	frame.SpaceKeyChanged = space_changed;
	memcpy(frame.HandPhysics, &GGame::g_game->MyPlayer()->GetRenderHand()->HandPhysics, sizeof(frame.HandPhysics));

	Object* object = message->Collide.object;
	if (object != NULL && IsApplyMessage(message->Message))
	{
		frame.ObjectDistance = message->Collide.ObjectDistance;
		memcpy(frame.ObjectPos, &object->Pos, sizeof(frame.ObjectPos));
		frame.ObjectType = object->GetScriptObjectType();
		frame.ObjectSubType = GScript::GetSubType(object);
	}
	else
	{
		frame.ObjectSubType = INTERFACE_RECORD_NO_OBJECT_SUB;
	}
	RecordFile.Write(&frame, sizeof(frame), NULL);
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

// BW1W120 005db710 BW1M119 01074d00
bool32_t GInterface::IsPlayBack(unsigned long task) const
{
	if (task != 0 && task != IsAnyPlayback)
	{
		return false;
	}
	return IsSpecificPlayback;
}
