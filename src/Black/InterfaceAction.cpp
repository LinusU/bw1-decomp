#include "MapCellConstants.h"
#include "GestureConstants.h"
#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "InterfaceActionStateTable.h"
#include "InterfaceAction.h"

#include "ColourConstants.h" /* For White */

#include <float.h> /* For FLT_MAX */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SAMPLE_LOOP_FOREVER, LH_SAMPLE_PLAY_TYPE_ONCE */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>               /* For LHScreen::CriticalSection */
#include <chlasm/LHSample.h>                              /* For LH_SAMPLE_G_HANDGESTURE_02 */

#include "Camera.h"
#include "CameraModeNew3.h"
#include "ControlHand.h"
#include "Creature.h"
#include "Game.h"
#include "GestureSystem.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "SoundTag.h"
#include <Black/LeashStatus.h>
#include <Black/CreatureMentalEditor.h>
#include <Black/DialogBoxBase.h>
#include <Black/FrontEnd.h>
#include <Black/GameInfo.h>
#include <Black/PSysEditor.h>

extern uint32_t PacketSendTimes[];

namespace
{
// The hand and the camera only count as having moved when they have moved further than this.
const float INTERFACE_UPDATE_MOVE_THRESHOLD = 0.01f;

// A cell is this many fixed point units wide, and the cell is held in the top half of a coordinate.
const int      INTERFACE_UPDATE_CELL_SHIFT = 16;

const uint32_t PACKET_SEND_TIME_COUNT_MASK = 0x1f;

const int      INTERFACE_STATUS_COUNT_PER_PLAYER = MAX_PLAYER_INTERFACES;

// What was last sent to the other players, so that only changes are sent again.
// The original keeps these without a constructor to run, so they are raw storage here.
char      LastSentCollidePosStorage[sizeof(MapCoords)];
#define LastSentCollidePos (*(MapCoords*)LastSentCollidePosStorage)

LHPoint   LastSentHandPos;

LHPoint   LastSentCameraFocus;

char      LastSentCameraPosStorage[sizeof(LHPoint)];
#define LastSentCameraPos (*(LHPoint*)LastSentCameraPosStorage)

uint8_t   InterfaceUpdateCountdown;

uint32_t  PacketSendIndex;

bool CellDiffers(const MapCoords& a, const MapCoords& b)
{
	return (uint16_t)((uint32_t)a.x >> INTERFACE_UPDATE_CELL_SHIFT) !=
	           (uint16_t)((uint32_t)b.x >> INTERFACE_UPDATE_CELL_SHIFT) ||
	       (uint16_t)((uint32_t)a.z >> INTERFACE_UPDATE_CELL_SHIFT) !=
	           (uint16_t)((uint32_t)b.z >> INTERFACE_UPDATE_CELL_SHIFT);
}

bool PointMoved(const LHPoint& last, const LHPoint& current)
{
	return fabsf(last.x - current.x) > INTERFACE_UPDATE_MOVE_THRESHOLD ||
	       fabsf(last.y - current.y) > INTERFACE_UPDATE_MOVE_THRESHOLD ||
	       fabsf(last.z - current.z) > INTERFACE_UPDATE_MOVE_THRESHOLD;
}

// Magic that is being cast has to keep telling the other players where the hand is.
bool AnySpellNeedsContinualPackets(GInterfaceStatus* status)
{
	FOREACH_LH_LIST_HEAD(Spell, spell, GGame::g_game->GameLists.spells)
	{
		if (spell->NeedsContinualPackets(status))
		{
			return true;
		}
	}
	return false;
}

// Records when a packet went out, so that the latency can be measured when it comes back.
uint32_t StartPacketSequence()
{
	uint32_t sequence = PacketSendIndex;
	PacketSendTimes[sequence] = GetTickCount();
	PacketSendIndex = (PacketSendIndex + 1) & PACKET_SEND_TIME_COUNT_MASK;
	return sequence;
}
}

// Seconds after which the position and object last right clicked are forgotten.
static const float LAST_RCLICKED_FORGET_SECONDS = 15.0f;

static const float SECONDS_PER_MILLISECOND = 0.001f;

static float SecondsSinceTurn(uint32_t turn)
{
	return (GGame::g_game->data.GetGameTurn() - turn) * GGameInfo::Info.MillisecondsPerGameTurn *
	       SECONDS_PER_MILLISECOND;
}

// clang-format off
InterfaceActionStateTableEntry InterfaceActionStateTableEntry::StateTable[INTERFACE_ACTION_STATE_LAST] = {
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateLandscape, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForSelectLocked, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateLockedSelect, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOff, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOffCompletion, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForPlaceInHand, 0, 0, false, true, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToPos, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToObject, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyRelease, &GInterface::InterfaceActionStateCleanApplyRelease, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForHandPluck, &GInterface::InterfaceActionStateCleanHandPluck, 0, false, true, true},
	{&GInterface::InterfaceActionStateInterfaceOff, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForGive, &GInterface::InterfaceActionStateCleanGive, 0, true, false, true},
	{&GInterface::InterfaceActionStateFighting, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateBubbleGrip, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyReleaseNoAction, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForStartLockedSelect, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForDelayOnLeashSupply, 0, 0, true, false, true},
	{&GInterface::InterfaceActionStateLeashInteract, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateFightApply, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
	{&GInterface::InterfaceActionStateFightSelect, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
};
// clang-format on

void GInterface::InterfaceActionValidateObjectsForStates()
{
	if (IsActive() && GGame::g_game->help_system->WideScreen && GGame::g_game->help_system->GetWideScreenControl() &&
	    !IsPlayBack(0))
	{
		SetActive(false);
	}
	if (!IsActive() && ActionState != INTERFACE_ACTION_STATE_INTERFACE_OFF)
	{
		InterfaceActionForceToNormal();
	}
	Object* object = Collide.object;
	if (object)
	{
		if (!dynamic_cast<Object*>(object))
		{
			InterfaceActionForceToNormal();
			return;
		}
		if (!object->IsInteractable() || (object->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			InterfaceActionForceToNormal();
		}
	}
	else if (InterfaceStateIsCollideObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held && held->IsInteractable())
		{
			return;
		}
	}
	if (InterfaceStateIsHandObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
}

bool32_t GInterface::InterfaceStateIsHandObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].HandObjectRelated;
}

bool32_t GInterface::InterfaceStateIsCollideObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].CollideObjectRelated;
}

void GInterface::InterfaceActionForceToNormal()
{
	if (InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)
	{
		(this->*InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)();
	}
	Collide.ClearObject();
	interface_collide.ClearObject();
	ResetActionState();
	if (status->IsSpaceInHands() && GGame::g_game && GetPlayer() == GGame::g_game->MyPlayer() && hand.Get() &&
	    hand.Get()->HeldObject)
	{
		hand.Get()->ThrowObject();
	}
	MessageBuffers.Count = 0;
	AppliedTurn = 0;
	ApplyRecievedPacketTurn = 0;
	flags.Flags = 0;
	flags.ClickFlags = 0;
}

void GInterface::InterfaceActionSelect()
{
	InterfaceActionSetLandscapeMovement();
}

bool32_t GInterface::InterfaceActionStateCleanHandPluck()
{
	StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
	return true;
}

bool32_t GInterface::InterfaceActionDrop()
{
	if (status->ObjectHeldInHand())
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (Collide.GetPos().InBounds() && object->ValidToRemoveFromHand(status, Collide.GetPos()))
		{
			GGame::g_game->SetPacket(PACKET_TYPE_DROP, Collide.GetPos());
			return true;
		}
	}
	return false;
}

bool32_t GInterface::InterfaceActionEndLockedSelect(Object* object)
{
	if (object == NULL)
	{
		return false;
	}
	object->NetworkUnfriendlyEndLockedSelect();
	GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	return true;
}

bool32_t GInterface::InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE state)
{
	StartUsingRSystem();
	flags.Locked = 1;
	SetActionState(state);
	SoundTag::Create(this, LH_SAMPLE_G_HANDGESTURE_02, false, LH_SAMPLE_PLAY_TYPE_ONCE, LH_SAMPLE_LOOP_FOREVER, false,
	                 true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return true;
}

void GInterface::StartUsingRSystem()
{
	GGame::g_game->gesture_system->Reset();
	AddToRSystem(&LocalScreenCursorXY);
}

void GInterface::StopUsingRSystem()
{
	GetSpellSeedInHand();
	EnterCriticalSection(&LHScreen::CriticalSection);
	SoundTag::Remove(this, LH_SAMPLE_G_HANDGESTURE_02, AUDIO_SFX_BANK_TYPE_IN_GAME);
	flags.RSystemInProgress = 0;
	flags.RSystemStopped = 1;
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

bool32_t GInterface::InterfaceActionStartApplyOnRelease()
{
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_APPLY_RELEASE);
	return true;
}

void GInterface::SetActionState(INTERFACE_ACTION_STATE state)
{
	if (state != ActionState)
	{
		ActionState = state;
	}
}

bool32_t GInterface::IsMyCreatureFighting()
{
	if (GGame::g_game->Initialised)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && creature->IsFighting())
		{
			return true;
		}
	}
	return false;
}

void GInterface::ResetActionState()
{
	if (GGame::g_game)
	{
		if (!IsActive())
		{
			SetActionState(INTERFACE_ACTION_STATE_INTERFACE_OFF);
			return;
		}
		if (GGame::g_game->GetCamera())
		{
			CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
			if (IsMyCreatureFighting() && mode && mode->HasFight)
			{
				if (!status->GetFirstObjectInCurrentHand())
				{
					SetActionState(INTERFACE_ACTION_STATE_FIGHTING);
					return;
				}
			}
		}
	}
	SetActionState(INTERFACE_ACTION_STATE_NORMAL);
}

Creature* GInterface::GetFightingObject()
{
	Creature* creature = GetPlayer()->GetCreature();
	return creature->IsFighting() ? creature : NULL;
}

void GInterface::InterfaceActionApplyRecievedPacket()
{
	ApplyRecievedPacketTurn = GGame::g_game->data.GetGameTurn();
}

void GInterface::InterfaceActionAppliedTurn()
{
	AppliedTurn = GGame::g_game->data.GetGameTurn();
}

bool32_t GInterface::InterfaceActionStateInterfaceOff()
{
	return true;
}

void GInterface::SetRClickedObject(Object* object)
{
	LastRClickedObject.Set(object);
	LastRClickedTurn = GGame::g_game->data.GetGameTurn();
}

SpellSeed* GInterface::GetSpellSeedInHand()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object)
	{
		return object->IsSpellSeed();
	}
	return NULL;
}

bool32_t GInterface::InterfaceActionSetBubbleGrip()
{
	SetActionState(INTERFACE_ACTION_STATE_BUBBLE_GRIP);
	flags.Locked = 1;
	return true;
}

// BW1W120 005d1120 BW1M119 01031930
void GInterface::InterfaceActionProcess()
{
	InterfaceActionValidateObjectsForStates();
	InterfaceActionProcessLastRClicked();
	InInfluence = Influence::CalculatePlayerInfluence(Collide.pos, GetPlayer(), 0, INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND,
	                                                  true) > 0.0f;

	if (InterfaceActionProcessFirstGUIFeatures() == HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		SetActionState(INTERFACE_ACTION_STATE_GUI);
		flags.Flags = 0;
		ProcessPowerUpSystem();
		CalculateHandState();
		return;
	}
	if (GGame::g_game->help_system->ProcessInterface(&ScreenCursorXY, flags.SelectLockOff, flags.ApplyLockOff) ==
	    HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		ResetActionState();
		flags.Flags = 0;
		ProcessPowerUpSystem();
		CalculateHandState();
		return;
	}

	if (InterfaceActionStateTableEntry::StateTable[ActionState].AllowsLandscapeMovement && flags.field_0x10_0 &&
	    flags.field_0x10_1)
	{
		InterfaceActionForceToNormal();
		flags.field_0x10_0 = 1;
		flags.field_0x10_1 = 1;
		InterfaceActionSetLandscapeMovement();
	}
	bool32_t (GInterface::*state)() = InterfaceActionStateTableEntry::StateTable[ActionState].State;
	if (state && !(this->*state)())
	{
		InterfaceActionForceToNormal();
	}
	ProcessPowerUpSystem();
	CalculateHandState();
}

// Tells the other players about the hand and the camera when they have moved, then updates the status of everybody
// interacting.
// BW1W120 005d2250 BW1M119 010768d0
void GInterface::UpdateInterfaceCollide()
{
	Collide.ValidateObject();

	LHPoint hand_pos = hand.Get()->position;
	LHPoint camera_focus = LH3DTech::g_camera.foc;
	LHPoint camera_pos = LH3DTech::g_camera.pos;

	bool needs_continual_packets = AnySpellNeedsContinualPackets(status);
	if (InterfaceUpdateCountdown != 0 && !needs_continual_packets)
	{
		InterfaceUpdateCountdown--;
	}
	else
	{
		bool hand_moved = CellDiffers(LastSentCollidePos, Collide.pos) || PointMoved(LastSentHandPos, hand_pos);
		bool camera_moved = PointMoved(LastSentCameraFocus, camera_focus) || PointMoved(LastSentCameraPos, camera_pos);
		if (hand_moved && camera_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_STATUS, Collide.pos, &hand_pos, &camera_focus, &camera_pos,
			                         StartPacketSequence());
			LastSentCollidePos = Collide.pos;
			LastSentHandPos = hand_pos;
			LastSentCameraFocus = camera_focus;
			LastSentCameraPos = camera_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
		else if (hand_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_POSITION, Collide.pos, &hand_pos, StartPacketSequence());
			LastSentCollidePos = Collide.pos;
			LastSentHandPos = hand_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
		else if (camera_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_CAMERA, &camera_pos, &camera_focus, StartPacketSequence());
			LastSentCameraFocus = camera_focus;
			LastSentCameraPos = camera_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
	}

	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		for (unsigned long index = 0; index < INTERFACE_STATUS_COUNT_PER_PLAYER; index++)
		{
			GInterface* interface_to_update = player->GetRealInterface(index);
			if (interface_to_update != NULL)
			{
				player->GetRealInterface(index)->status->Process();
			}
		}
	}
	if (AppliedTurn <= ApplyRecievedPacketTurn)
	{
		AppliedTurn = 0;
		ApplyRecievedPacketTurn = 0;
	}
}

// BW1W120 005d2a70 BW1M119 01028300
int GInterface::InterfaceActionProcessFirstGUIFeatures()
{
	if (CreatureMentalEditor::Instance)
	{
		int result = CreatureMentalEditor::Instance->ProcessHand(Collide.pos, flags.SelectLockOff, flags.ApplyLockOff);
		if (result == HELP_INTERFACE_RESULT_RESET)
		{
			return result;
		}
	}
	else
	{
		int result = PSysEditorInterface::ProcessHand(Collide.pos, flags.SelectLockOff, flags.ApplyLockOff);
		if (result == HELP_INTERFACE_RESULT_RESET)
		{
			return result;
		}
	}

	SetupBox::Showing = false;
	if (SetupBox::GetCurrentActiveBox())
	{
		bool wants_mouse = true;
		if (DialogBoxBase::LastShown != NULL && DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
		{
			wants_mouse = DialogBoxBase::LastShown->WantsMouseControl();
		}
		if (wants_mouse)
		{
			SetupThing::MouseCaptured =
				(LHSys::TheSystem.mouse.Buttons &
				 (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)) != 0;
			if (!FrontEnd::CursorOn)
			{
				FrontEnd::SetCursorOn();
			}
			SetupBox::Showing = true;
			return HELP_INTERFACE_RESULT_RESET;
		}
		if (FrontEnd::CursorOn)
		{
			FrontEnd::SetCursorOff();
		}
	}

	if (FrontEnd::CursorOn)
	{
		GInterface* my_interface = GGame::g_game->Initialised ? GGame::g_game->MyInterface() : NULL;
		CHand*      my_hand = my_interface ? my_interface->hand.Get() : NULL;
		if (!my_hand || my_hand->HandOff || my_hand->CursorOn != 1)
		{
			FrontEnd::SetCursorOff();
			LHSys::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, 0);
		}
	}
	SetupBox::Showing = false;
	return HELP_INTERFACE_RESULT_CONTINUE;
}

// BW1W120 005d3700 BW1M119 inlined
bool32_t GInterface::InterfaceActionProcessLastRClicked()
{
	if (flags.ApplyLockOff && ActionState == INTERFACE_ACTION_STATE_NORMAL && !status->GetFirstObjectInCurrentHand() &&
	    !GGame::g_game->Paused)
	{
		Object* object = Collide.object;
		if (object)
		{
			GLeashStatus* leash = status->LeashStatus;
			if (!leash->Activated || leash->ObjectAttachedTo || !object->IsReward())
			{
				SetRClickedObject(object);
				return true;
			}
		}
		LastRClickedObject.Clear();
		LastRClickedPos = Collide.pos;
		field_0x478 = GGame::g_game->data.GetGameTurn();
		return true;
	}
	if (SecondsSinceTurn(field_0x478) > LAST_RCLICKED_FORGET_SECONDS)
	{
		LastRClickedPos = MapCoords();
	}
	if (SecondsSinceTurn(LastRClickedTurn) > LAST_RCLICKED_FORGET_SECONDS)
	{
		LastRClickedObject.Clear();
	}
	return true;
}
