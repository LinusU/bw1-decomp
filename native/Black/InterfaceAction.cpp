// Native, non-matching implementations of the GInterface action functions that upstream has not decompiled yet.
#include <Black/CreatureMentalEditor.h>
#include <Black/DialogBoxBase.h>
#include <Black/FrontEnd.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/Arena.h>
#include <Black/Citadel.h>
#include <Black/Creature3D.h>
#include <Black/HelpSystem.h>
#include <Black/DisplayGesture.h>
#include <Black/PSysHandFX.h>
#include <Black/Script.h>
#include <Black/SpellSystemInfo.h>
#include <Black/WorshipSite.h>
#include <Black/WorshipSpellIcon.h>
#include <Black/Influence.h>
#include <Black/Interface.h>
#include <Black/InterfaceActionStateTable.h>
#include <Black/MagicInfo.h>
#include <Black/InterfaceStatus.h>
#include <Black/LeashStatus.h>
#include <Black/ControlHand.h>
#include <Black/Object.h>
#include <Black/OneOffSpellSeed.h>
#include <Black/Packet.h>
#include <Black/ParticleContainer.h>
#include <Black/PuzzleGame.h>
#include <Black/SoundTag.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedInfo.h>
#include <Black/Villager.h>
#include <Black/FishFarm.h>
#include <Black/GlobalGameLists.h>
#include <Black/Landscape.h>
#include <LHALL/Released/Headers/LH3DDivers.h>
#include <Black/GestureSystem.h>
#include <Black/GestureSystemPacketData.h>
#include <Black/HandPhysicsInfo.h>
#include <Black/HelpProfile.h>
#include <Black/Player.h>
#include <Black/Creature.h>
#include <Black/Audio.h>
#include <Black/CreatureAction.h>
#include <Black/CreatureMental.h>
#include <Black/Global.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <chlasm/LHSample.h>
#include <Black/PSysEditor.h>
#include <Black/alexmfc.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LH3DLib/development/Water.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Black/ControlHand.h>
#include <Black/HelpSystem.h>
#include <Black/Utils.h>

// Seconds after which the position and object last right clicked are forgotten.
static const float LAST_RCLICKED_FORGET_SECONDS = 15.0f;
static const float SECONDS_PER_MILLISECOND = 0.001f;

static float SecondsSinceTurn(uint32_t turn)
{
	return (GGame::g_game->data.GetGameTurn() - turn) * GGameInfo::Info.MillisecondsPerGameTurn *
	       SECONDS_PER_MILLISECOND;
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

// How many packet send times are kept to work out the latency of the packets that are answered.
static const uint32_t PACKET_SEND_TIME_COUNT_MASK = 0x1f;

// How much faster than the local leash the leash to the creature moves.
static const float INTERFACE_LEASH_FORCE_SCALE = 1.5f;
// The rest, taut and maximum lengths of the leash from the creature to the object it is led to.
static const float INTERFACE_LEASH_TO_OBJECT_REST_LENGTH = 5.0f;
static const float INTERFACE_LEASH_TO_OBJECT_TAUT_LENGTH = 2.0f;
static const float INTERFACE_LEASH_TO_OBJECT_MAX_LENGTH = 100.0f;

// Map units in half a cell, and the shift that turns a map unit into the cell it is in.
static const int CHECK_POS_HALF_CELL = 0x8000;
static const int CHECK_POS_CELL_SHIFT = 16;
// The furthest that an object can be from the hand and still be picked for an apply.
static const float CHECK_POS_MAX_DISTANCE = 5.0f;

extern uint32_t PacketSendTimes[];
extern bool32_t HandIsOverLand;
extern LHPoint  HandPosOnLand;
extern float    HandRadius;

static uint32_t InterfaceActionPacketSendIndex;

// Records when a packet went out, so that the latency can be measured when it comes back.
static uint32_t InterfaceActionStartPacketSequence()
{
	uint32_t sequence = InterfaceActionPacketSendIndex;
	PacketSendTimes[sequence] = GetTickCount();
	InterfaceActionPacketSendIndex = (InterfaceActionPacketSendIndex + 1) & PACKET_SEND_TIME_COUNT_MASK;
	return sequence;
}

// A creature that is being teleported ignores what the leash tells it to do.
static bool32_t IsCreatureBeingTeleported(Creature* creature)
{
	CreatureSubActionAgenda&   agenda = creature->mind->agenda.SubActionAgenda;
	CREATURE_SUB_STATE_ACTIONS action = CREATURE_SUB_STATE_ACTIONS_LAST;
	if (agenda.NumSubActions > 0)
	{
		action = agenda.SubActions[agenda.CurrentSubAction].Action;
	}
	return action == CREATURE_SUB_STATE_ACTIONS_TRANSPORTED_BY_TELEPORT;
}

// Only the gesture that the spell seed in the hand asks for can be cast with it.
static bool32_t IsGestureForSpellSeed(SpellSeed* seed, uint8_t gesture)
{
	uint32_t wanted = seed->GetSpellSeedInfo()->HandEffect;
	return wanted == 0 || wanted == gesture;
}

bool32_t GInterface::InterfaceActionFailed(Object* object, const MapCoords& coords)
{
	GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, coords, (unsigned long)SPOT_VISUAL_COMMAND_FAIL);
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLCASTFAILURE, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
	                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	return true;
}

bool32_t GInterface::InterfaceActionApply()
{
	if (status->ObjectHeldInHand())
	{
		return InterfaceActionApplyObjectInHand();
	}
	Object* object = NULL;
	if (!Limits.NoEmptyHandApply || Collide.bubble)
	{
		if (Collide.bubble)
		{
			return InterfaceActionSetBubbleGrip();
		}
		if (Collide.leash)
		{
			return InterfaceActionStartLeashInteract();
		}
		object = Collide.object;
		if (!object)
		{
			object = InterfaceActionCheckPosForApplyObject(Collide.pos);
		}
		if (object && object->ValidForLockedSelectProcess(status) == 1 && !object->IsCannotBePickedUp() &&
		    !object->IsInHandInteract())
		{
			bool32_t selectable;
			if (object->IsCreature())
			{
				GPlayer* object_player = object->GetPlayer();
				selectable = object_player == GetPlayer() || (object_player && object_player->IsAllied(GetPlayer()));
			}
			else
			{
				selectable = InInfluence || !object->InterfaceMustBeInInfluenceForInteraction();
			}
			if (selectable)
			{
				return InterfaceActionStartLockedSelect(object);
			}
		}
	}
	if (!object)
	{
		object = Collide.object;
		if (!object)
		{
			object = InterfaceActionCheckPosForApplyObject(Collide.pos);
		}
	}
	if (!status->IsSpaceInHands())
	{
		return true;
	}
	if (Limits.OnlyInteractWithHighlights && (!object || !object->IsScriptHighlight()))
	{
		return true;
	}
	if (object)
	{
		GLeashStatus* leash_status = status->LeashStatus;
		if ((object->ValidForPlaceInHand(status) == 1 && !object->IsCannotBePickedUp()) ||
		    object->InterfaceValidToTap(status) || (leash_status->Activated && !leash_status->ObjectAttachedTo))
		{
			return InterfaceActionWaitHandPluck(object);
		}
	}
	return InterfaceActionApplyMapPos(Collide.pos);
}

bool32_t GInterface::InterfaceActionApplyObjectInHand()
{
	Creature* creature_to_give_to = hand.Get()->GetCreatureToGiveTo();
	Object*   held = status->GetFirstObjectInCurrentHand();
	Object*   target = creature_to_give_to;
	if (!target)
	{
		target = Collide.object;
	}
	if (target && target->ValidAsInterfaceTarget())
	{
		if (target->InterfaceValidToGiveObject(status, held) == 1 &&
		    !(target->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) &&
		    !(target->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT))
		{
			return InterfaceActionGiveHandObjectToObject(held, target);
		}
		if (InInfluence || !target->InterfaceMustBeInInfluenceForInteraction())
		{
			SpellSeed* seed = held->IsSpellSeed();
			if (held->ValidToApplyThisToObject(status, target) == 1)
			{
				if (held->ApplyOnlyAfterRecSystem() == 1)
				{
					OBJECT_TYPE type = held->info->type;
					if ((type != OBJECT_TYPE_MAGIC && type != OBJECT_TYPE_MAGIC_LIVING && !held->IsSpellSeed()) ||
					    !target->IsSpellSeedReturnPoint())
					{
						return InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE_USING_CONT_REC_SYSTEM);
					}
				}
				if (held->ValidForLockedApplyProcess(status) == 1)
				{
					flags.SetApplyLock();
					SetActionState(INTERFACE_ACTION_STATE_HAND_OBJECT_LOCKED_APPLY_TO_OBJECT);
				}
				return InterfaceActionHandObjectApplyToObject();
			}
			if (!seed)
			{
				if (held->ApplyOnlyAfterReleased() == 1)
				{
					return InterfaceActionStartApplyOnRelease();
				}
				return InterfaceActionFailed(held, target->Pos);
			}
		}
	}
	if (InInfluence)
	{
		if (held->ApplyOnlyAfterRecSystem() == 1)
		{
			if (Collide.pos.InBounds() && held->ValidToApplyThisToMapCoord(status, Collide.pos) == 1)
			{
				return InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE_USING_REC_SYSTEM);
			}
			return InterfaceActionFailed(held, Collide.pos);
		}
		if (held->ApplyOnlyAfterReleased() == 1)
		{
			return InterfaceActionStartApplyOnRelease();
		}
		InterfaceActionApplyHandObjectToMapCoord();
	}
	return true;
}

bool32_t GInterface::InterfaceActionWaitHandPluck(Object* object)
{
	field_0x450 = 0;
	field_0x454 = LH3DTech::g_current_time;
	field_0x458 = GGame::g_game->data.GetGameTurn();
	if (!(object->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) && object->ValidForPlaceInHand(status) == 1 &&
	    !object->IsCannotBePickedUp() && (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()))
	{
		Collide.SetObject(object, 0.0f);
		flags.Locked = 1;
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_HAND_PLUCK);
		if (!object->IsTuggable() && object->Game3dObject)
		{
			hand.Get()->Tugging = true;
			field_0x450 = 1;
		}
		else
		{
			hand.Get()->PickUpObject(object, true);
		}
		StartImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE, IMM_EFFECT_DONT_CHANGE);
		return true;
	}
	return InterfaceActionTappedObject(object);
}

bool32_t GInterface::InterfaceActionApplyHandObjectToMapCoord()
{
	Object* held = status->GetFirstObjectInCurrentHand();
	if (!held)
	{
		return false;
	}
	if (held->ValidToApplyThisToMapCoord(status, Collide.pos) == 1)
	{
		if (held->ValidForLockedApplyProcess(status) == 1)
		{
			flags.SetApplyLock();
			SetActionState(INTERFACE_ACTION_STATE_HAND_OBJECT_LOCKED_APPLY_TO_POS);
		}
		else
		{
			ResetActionState();
		}
		SpellGesturePacket.SetCastPosition(Collide.pos);
		return InterfaceActionHandObjectApplyToPos();
	}
	bool32_t result = InterfaceActionFailed(held, Collide.pos);
	ResetActionState();
	return result;
}

bool32_t GInterface::InterfaceActionBeginStartLockedSelect(Object* object)
{
	if (!object)
	{
		return false;
	}
	flags.SetApplyLock();
	object->NetworkUnfriendlyStartLockedSelect();
	GGame::g_game->SetPacket(PACKET_TYPE_START_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCKED);
	if (object->info->type == OBJECT_TYPE_CREATURE && object->GetPlayer() != GetPlayer() && object->GetPlayer())
	{
		uint32_t player_number = object->GetPlayer()->GetPlayerNumber() & 0xffff;
		(&field_0x37c)[player_number] = !(&field_0x37c)[player_number];
	}
	return true;
}

bool32_t GInterface::InterfaceActionStartLockedSelect(Object* object)
{
	if (flags.ApplyLock)
	{
		return false;
	}
	if (!object)
	{
		return false;
	}
	field_0x454 = LH3DTech::g_current_time;
	field_0x458 = GGame::g_game->data.GetGameTurn();
	if (!object->IsInHandInteract())
	{
		GLeashStatus* leash_status = status->LeashStatus;
		if (!object->InterfaceValidToTap(status) && (!leash_status->Activated || leash_status->ObjectAttachedTo) &&
		    leash_status->ObjectAttachedTo != object)
		{
			InterfaceActionBeginStartLockedSelect(object);
			return true;
		}
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_START_LOCKED_SELECT);
		flags.SetApplyLock();
	}
	return true;
}

bool32_t GInterface::InterfaceActionPlaceInHand(Object* object)
{
	if (object->ValidForPlaceInHand(status) != 1 || object->IsCannotBePickedUp() ||
	    (!InInfluence && object->InterfaceMustBeInInfluenceForInteraction()))
	{
		return false;
	}
	GGame::g_game->SetPacket(PACKET_TYPE_PLACE_OBJECT_IN_HAND, (unsigned long)object->GetIndexOffset());
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_PLACE_IN_HAND);
	flags.Flags = 0;
	flags.Locked = 1;
	if (object->IsTree() || object->IsForest())
	{
		if (!(object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
		{
			return true;
		}
	}
	SoundTag::Create(object->Pos, LH_SAMPLE_G_PICKUPOBJECT, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	if (object->IsVillager(NULL))
	{
		Villager*     villager = dynamic_cast<Villager*>(object);
		LH_SAMPLE     first;
		unsigned long count;
		if (villager->IsChild() && villager->IsAlive())
		{
			first = LH_SAMPLE_G_PICKUPCHILD_01;
			count = 7;
		}
		else if (villager->IsWoman() && villager->IsAlive())
		{
			first = LH_SAMPLE_G_PICKUPWOMAN_01;
			count = 7;
		}
		else if (villager->IsAlive())
		{
			first = LH_SAMPLE_G_PICKUPMAN_01;
			count = 7;
		}
		else
		{
			return true;
		}
		SoundTag::Create(object->Pos, SoundTag::GetRandomSample(first, count), false, LH_SAMPLE_PLAY_TYPE_RESTART, 0,
		                 false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	}
	return true;
}

bool32_t GInterface::InterfaceActionGiveHandObjectToObject(Object* held_object, Object* target)
{
	if (!AppliedTurn)
	{
		GGame::g_game->SetPacket(PACKET_TYPE_GIVE_HAND_OBJECT, (unsigned long)target->GetIndexOffset(),
		                         (unsigned long)hand.Get()->HandOrientation);
		InterfaceActionAppliedTurn();
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_GIVE);
		flags.WaitForGive = 1;
	}
	return true;
}

bool32_t GInterface::InterfaceActionHandObjectApplyToObject()
{
	Object* held = status->GetFirstObjectInCurrentHand();
	Object* target = Collide.object;
	if (!target || !status->ObjectHeldInHand() || !target->ValidAsInterfaceTarget() ||
	    held->ValidToApplyThisToObject(status, target) != 1)
	{
		return false;
	}
	if (!AppliedTurn)
	{
		SpellSeed* seed = held->IsSpellSeed();
		if (seed)
		{
			if (IsGestureForSpellSeed(seed, SpellGesturePacket.Gesture))
			{
				GGame::g_game->gesture_system->Reset();
				if (seed->IsInterfacePowerUpWhenInHand())
				{
					uint32_t power_up = GetPowerUpResult();
					if (power_up)
					{
						InitPowerUpSystem();
						SpellGesturePacket.Gesture = power_up;
						GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_23);
					}
				}
			}
			else if (!target->IsSpellSeedReturnPoint())
			{
				return InterfaceActionFailed(held, target->Pos);
			}
			GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS,
			                         GGame::g_game->MyInterface()->hand.Get()->HandPhysics);
		}
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_OBJECT_TO_HAND_OBJECT, (unsigned long)target->GetIndexOffset(),
		                         &SpellGesturePacket);
		InterfaceActionAppliedTurn();
	}
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_APPLY_RELEASE_NO_ACTION);
	return true;
}

bool32_t GInterface::InterfaceActionHandObjectApplyToPos()
{
	Object*   held = status->GetFirstObjectInCurrentHand();
	MapCoords pos = Collide.pos;
	if (AppliedTurn)
	{
		return true;
	}
	SpellSeed* seed = held->IsSpellSeed();
	if (seed)
	{
		if (SpellGestureReady)
		{
			SpellGesturePacket.Position = SpellGesturePos;
			SpellGesturePacket.Size = SpellGestureSize;
			SpellGesturePacket.Gesture = SpellGestureType;
			if (seed->GetSpellSeedInfo()->HandEffect)
			{
				pos = MapCoords(SpellGesturePos.x, SpellGesturePos.z);
			}
		}
		else
		{
			SpellGesturePacket.Gesture = 0;
		}
	}
	if (!pos.InBounds() || held->ValidToApplyThisToMapCoord(status, pos) != 1 || !InInfluence)
	{
		return InterfaceActionFailed(held, pos);
	}
	if (seed)
	{
		if (!IsGestureForSpellSeed(seed, SpellGesturePacket.Gesture))
		{
			return InterfaceActionFailed(held, pos);
		}
		GGame::g_game->gesture_system->Reset();
		SpellGestureReady = false;
		if (seed->IsInterfacePowerUpWhenInHand())
		{
			uint32_t power_up = GetPowerUpResult();
			if (power_up)
			{
				InitPowerUpSystem();
				SpellGesturePacket.Gesture = power_up;
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_23);
			}
		}
		HandPhysicsInfo physics = GGame::g_game->MyInterface()->hand.Get()->HandPhysics;
		GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, physics);
		GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_POSITION, pos, &physics.HandPos,
		                         (unsigned char)InterfaceActionStartPacketSequence());
	}
	SpellGesturePacket.SetCastPosition(pos);
	GGame::g_game->SetPacket(PACKET_TYPE_APPLY_COORD_TO_HAND_OBJECT, &SpellGesturePacket);
	InterfaceActionAppliedTurn();
	return true;
}

bool32_t GInterface::InterfaceActionTappedObject(Object* object)
{
	if (object)
	{
		GLeashStatus* leash_status = status->LeashStatus;
		if (!leash_status->Activated || leash_status->ObjectAttachedTo || !object->IsReward())
		{
			SetRClickedObject(object);
		}
	}
	GLeashStatus* leash_status = status->LeashStatus;
	if (leash_status->Activated && !leash_status->ObjectAttachedTo && object->ValidAsInterfaceTarget() == 1 &&
	    object->ValidAsInterfaceLeashTarget() && InterfaceActionApplyLeash(object) == 1)
	{
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return InterfaceActionActualTap(object);
}

bool32_t GInterface::InterfaceActionActualTap(Object* object)
{
	if (status->LeashStatus->ObjectAttachedTo != object)
	{
		if ((InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()) &&
		    object->InterfaceValidToTap(status) == 1 && !object->IsCannotBePickedUp())
		{
			GGame::g_game->SetPacket(PACKET_TYPE_TAP_OBJECT, (unsigned long)object->GetIndexOffset());
		}
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionApplyLeash(Object* object)
{
	if (!object)
	{
		return false;
	}
	Creature* creature = GetPlayer()->GetCreature();
	if (!creature || creature->GetInterfaceStatusLeashOn() != status || IsCreatureBeingTeleported(creature))
	{
		return false;
	}
	GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_OBJECT, (unsigned long)object->GetIndexOffset());
	return true;
}

bool32_t GInterface::InterfaceActionApplyMapPos(const MapCoords& coords)
{
	if (coords.x == 0 && coords.z == 0 && coords.altitude == 0.0f)
	{
		return true;
	}
	GLeashStatus* leash_status = status->LeashStatus;
	if (leash_status->Activated && !leash_status->ObjectAttachedTo)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && !IsCreatureBeingTeleported(creature))
		{
			GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_MAP_COORD, coords);
			flags.Flags = 0;
			return true;
		}
	}
	if (GGame::g_game->GameLists.puzzle_game.Get())
	{
		PuzzleGame::InterfaceClickForChess(coords);
	}
	PuzzleGame::AppliedMapPos = coords;
	return true;
}

Object* GInterface::InterfaceActionCheckPosForApplyObject(const MapCoords& coords)
{
	if (!HandIsOverLand)
	{
		return NULL;
	}
	MapCoords handPos(HandPosOnLand);
	if (handPos.x == 0 && handPos.z == 0 && handPos.altitude == 0.0f)
	{
		return NULL;
	}
	if (handPos.IsWater())
	{
		LHPoint   fishPos = Collide.pos.ConvertToLHPoint();
		FishRush* fish = FishRush::CollideWithFish(&fishPos);
		if (fish)
		{
			FOREACH_LH_LIST_HEAD(FishFarm, farm, GGame::g_game->GameLists.FishFarms)
			{
				if ((void*)farm->field_0x88 == (void*)fish)
				{
					Collide.SetObject(farm, FLT_MAX);
					return farm;
				}
			}
		}
	}
	int16_t firstX = (int16_t)((handPos.x - CHECK_POS_HALF_CELL) >> CHECK_POS_CELL_SHIFT);
	int16_t lastX = (int16_t)((handPos.x + CHECK_POS_HALF_CELL) >> CHECK_POS_CELL_SHIFT);
	int16_t firstZ = (int16_t)((handPos.z - CHECK_POS_HALF_CELL) >> CHECK_POS_CELL_SHIFT);
	int16_t lastZ = (int16_t)((handPos.z + CHECK_POS_HALF_CELL) >> CHECK_POS_CELL_SHIFT);
	Object* nearest = NULL;
	float   nearestDistance = CHECK_POS_MAX_DISTANCE;
	for (int cellX = firstX; cellX <= lastX; cellX++)
	{
		for (int cellZ = firstZ; cellZ <= lastZ; cellZ++)
		{
			MapCoords cellCoords;
			cellCoords.SetupMapXZ(cellX, cellZ);
			if (!cellCoords.InBounds())
			{
				continue;
			}
			for (MapCellIterator it = cellCoords.GetFirstIterator(); it.object != NULL;)
			{
				Object* object = it.object;
				if (!dynamic_cast<Fragment*>(object))
				{
					float distance = handPos.GetDistance(object->Pos);
					if (distance < nearestDistance)
					{
						nearestDistance = distance;
						nearest = object;
					}
				}
				it.object = object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
	}
	HandRadius = coords.GetDistance(handPos);
	if (nearest && nearestDistance <= HandRadius)
	{
		Collide.SetObject(nearest, FLT_MAX);
		return nearest;
	}
	return NULL;
}

bool32_t GInterface::InterfaceActionDoubleApply()
{
	Object* object = Collide.object;
	if (!object)
	{
		object = InterfaceActionCheckPosForApplyObject(Collide.pos);
	}
	if (object)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && creature->GetPlayer() == GetPlayer())
		{
			GInterfaceStatus* other = GetPlayer()->GetNextInterfaceStatus(NULL);
			while (other && !other->LeashStatus->ObjectAttachedTo)
			{
				other = GetPlayer()->GetNextInterfaceStatus(other);
			}
			if (other)
			{
				GameThingWithPos* attached = other->LeashStatus->ObjectAttachedTo;
				if (attached == object || object == creature)
				{
					GGame::g_game->SetPacket(PACKET_TYPE_LEASH_TO_OBJECT, 0UL);
				}
			}
			else if (object != creature && object->ValidAsInterfaceTarget() == 1 &&
			         creature->GetInterfaceStatusLeashOn() == status)
			{
				if (dynamic_cast<OneOffSpellSeed*>(object))
				{
					InterfaceActionActualTap(object);
				}
				else if (object->ValidAsInterfaceLeashTarget())
				{
					GGame::g_game->SetPacket(PACKET_TYPE_LEASH_TO_OBJECT, (unsigned long)object->GetIndexOffset());
				}
			}
		}
	}
	flags.Flags = 0;
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStartLeashInteract()
{
	CHand*            my_hand = GGame::g_game->MyInterface()->hand.Get();
	LHPoint           hand_pos = my_hand->position;
	LH3DCreature*     creature3d = GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D();
	GameThingWithPos* attached = status->LeashStatus->ObjectAttachedTo;
	if (attached)
	{
		Leash0x19c->Init(creature3d->GetBonePos(creature3d->HeadGrowBone), &hand_pos);
		Leash0x19c->Radius = LocalLeash->Radius;
		Leash0x19c->TextureV0 = LocalLeash->TextureV0;
		Leash0x19c->TextureV1 = LocalLeash->TextureV1;
		Leash0x19c->UnusedStyleFlag = LocalLeash->UnusedStyleFlag;
		Leash0x19c->TextureScale = LocalLeash->TextureScale;
		Leash0x19c->RestLength = LocalLeash->RestLength * INTERFACE_LEASH_FORCE_SCALE;
		Leash0x19c->TautLength = LocalLeash->TautLength * INTERFACE_LEASH_FORCE_SCALE;
		Leash0x19c->MaxLength = LocalLeash->MaxLength * INTERFACE_LEASH_FORCE_SCALE;

		LHPoint attached_pos = attached->Pos.ConvertToLHPoint();
		Leash0x1a0->Init(&attached_pos, &hand_pos);
		Leash0x1a0->Radius = LocalLeash->Radius;
		Leash0x1a0->TextureV0 = LocalLeash->TextureV0;
		Leash0x1a0->TextureV1 = LocalLeash->TextureV1;
		Leash0x1a0->UnusedStyleFlag = LocalLeash->UnusedStyleFlag;
		Leash0x1a0->TextureScale = LocalLeash->TextureScale;
		Leash0x1a0->RestLength = INTERFACE_LEASH_TO_OBJECT_REST_LENGTH;
		Leash0x1a0->TautLength = INTERFACE_LEASH_TO_OBJECT_TAUT_LENGTH;
		Leash0x1a0->MaxLength = INTERFACE_LEASH_TO_OBJECT_MAX_LENGTH;
		SetActionState(INTERFACE_ACTION_STATE_LEASH_INTERACT);
	}
	return true;
}

// The hand cannot be held further from the camera than this, so a click on land beyond it pulls the hand in.
#define INTERFACE_LANDSCAPE_REACH_LIMIT (CHAND_DEFAULT_MAX_DISTANCE_FROM_USER - 1.0f)
// How much nearer to the camera than the hand's reach the hand is put.
#define INTERFACE_LANDSCAPE_REACH_MARGIN 1.0f
// The nearest to the camera that the hand is pulled in to.
#define INTERFACE_LANDSCAPE_MIN_DISTANCE 10.0f
// How far the hand is moved along its direction each time it is pulled in.
#define INTERFACE_LANDSCAPE_PULL_IN_STEP 1.0f

// The splash and the ripple that the hand makes when it is put down on the water.
#define INTERFACE_WATER_SPLASH_ALTITUDE  0.2f
#define INTERFACE_WATER_SPLASH_GROWTH    7.0f
#define INTERFACE_WATER_SPLASH_FRAME     0x30
#define INTERFACE_WATER_SPLASH_ALPHA     0xb0000000
#define INTERFACE_HAND_IN_WATER_SAMPLES  10
#define INTERFACE_GRAB_LAND_SAMPLE_FIRST LH_SAMPLE_G_HANDGRABLAND_01
#define INTERFACE_GRAB_LAND_SAMPLE_COUNT 6

static int HandInWaterSampleIndex;

static void SplashHandInWater(const LHPoint& pos)
{
	LHPoint  splash(pos.x, INTERFACE_WATER_SPLASH_ALTITUDE, pos.z);
	uint32_t colour = (LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS] & 0xffffff) | INTERFACE_WATER_SPLASH_ALPHA;
	float    angle = Random(0.0f, TWO_PI);
	for (int i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		GWater::Circle& circle = GWater::g_circle[i];
		if (!circle.IsValid())
		{
			circle.SetValid(true);
			circle.Pos = splash;
			circle.Age = 0;
			circle.Growth = INTERFACE_WATER_SPLASH_GROWTH;
			circle.Size = 1.0f;
			circle.Aspect = 1.0f;
			circle.Frame = INTERFACE_WATER_SPLASH_FRAME;
			circle.Angle = angle;
			circle.Colour = colour;
			circle.AgeSpeed = 1.0f;
			GWater::g_count_activated_circle++;
			break;
		}
	}

	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = LH_SAMPLE_G_HANDINWATER_01 + HandInWaterSampleIndex;
	HandInWaterSampleIndex++;
	if (HandInWaterSampleIndex == INTERFACE_HAND_IN_WATER_SAMPLES)
	{
		HandInWaterSampleIndex = 0;
	}
	options.XPos = splash.x;
	options.Follow = false;
	options.Positional = true;
	options.YPos = splash.y;
	options.ZPos = splash.z;
	options.AttachedObject = NULL;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	GUtils::ScareFish(&splash);
}

bool32_t GInterface::InterfaceActionSetLandscapeMovement()
{
	GGame::g_game->GetCamera();
	LHPoint cameraPos = *LH3DTech::GetCameraPosition();
	LHPoint handPos = Collide.pos.ConvertToLHPoint();
	float   distance = cameraPos.GetDistance(handPos);
	LHCoord mouse = LHSys::GetMouse().Pos();
	float   hitX;
	float   hitZ;

	if (GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < INTERFACE_LANDSCAPE_REACH_LIMIT &&
	    GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < distance &&
	    LH3DIsland::RayCastFrom2DPoint(mouse, &hitX, &hitZ, true, 0.0f))
	{
		float reach =
			GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() - INTERFACE_LANDSCAPE_REACH_MARGIN;
		LHPoint position = GGame::g_game->MyInterface()->hand.Get()->position;
		LHPoint offset(position.x - cameraPos.x, LH3DIsland::GetAltitude(position) - cameraPos.y,
		               position.z - cameraPos.z);
		float   directionX = offset.x;
		float   directionZ = offset.z;
		if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f)
		{
			float scale = 1.0f / sqrt(offset.y * offset.y + offset.z * offset.z + offset.x * offset.x);
			directionX = scale * offset.x;
			directionZ = offset.z * scale;
		}
		float length = sqrt(offset.y * offset.y + offset.z * offset.z + offset.x * offset.x);
		while (length > INTERFACE_LANDSCAPE_MIN_DISTANCE)
		{
			float         x = directionX * length + cameraPos.x;
			float         z = directionZ * length + cameraPos.z;
			LH3DMapCoords coords(x, z);
			float         y = LH3DIsland::GetAltitude(coords);
			LHPoint       candidate(x - cameraPos.x, y - cameraPos.y, z - cameraPos.z);
			if (sqrt(candidate.z * candidate.z + candidate.y * candidate.y + candidate.x * candidate.x) <= reach)
			{
				offset = candidate;
				break;
			}
			length -= INTERFACE_LANDSCAPE_PULL_IN_STEP;
		}

		LHPoint world(cameraPos.x + offset.x, cameraPos.y + offset.y, cameraPos.z + offset.z);
		int     screenX;
		int     screenY;
		if (LH3DTech::ProjectPoint(&world, &screenX, &screenY) == LH3D_PROJECT_ON_SCREEN)
		{
			LHCoord screen;
			screen.x = screenX;
			screen.y = screenY;
			LHSys::GetMouse().SetPosition(&screen);
			GGame::g_game->MyInterface()->hand.Get()->SetPos(world);
			GGame::g_game->MyInterface()->hand.Get()->BlendToNewPosition();
			Collide.pos = MapCoords(world);
			Collide.PosDistance = FLT_MAX;
			handPos = Collide.pos.ConvertToLHPoint();
			distance = cameraPos.GetDistance(handPos);
		}
	}

	if (GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < INTERFACE_LANDSCAPE_REACH_LIMIT &&
	    GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < distance &&
	    LH3DIsland::RayCastFrom2DPoint(mouse, &hitX, &hitZ, true, 0.0f))
	{
		return true;
	}

	flags.LandscapeLocked = 1;
	CameraMoved = false;
	SetActionState(INTERFACE_ACTION_STATE_LANDSCAPE);
	bool32_t onWater = false;
	if (Collide.pos.InBounds() && Collide.pos.IsLand() == 1)
	{
		if (!GGame::g_game->help_system->IsInScriptWideScreen())
		{
			GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, Collide.pos,
			                         (unsigned long)SPOT_VISUAL_GRIP_LANDSCAPE);
			SoundTag::Create(
				Collide.pos,
				SoundTag::GetRandomSample(INTERFACE_GRAB_LAND_SAMPLE_FIRST, INTERFACE_GRAB_LAND_SAMPLE_COUNT), false,
				LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
	}
	else
	{
		onWater = true;
	}
	if (onWater && !GGame::g_game->Paused && !GGame::g_game->MyInterface()->hand.Get()->DynamicShadow->Hidden)
	{
		SplashHandInWater(handPos);
	}
	return true;
}

// The most intersections the fight interface records for a creature at once.
#define INTERFACE_MAX_FIGHT_INTERSECTIONS 12

// What the interface looks for in a gesture, as shown to the player.
enum INTERFACE_GESTURE_ORDER
{
	INTERFACE_GESTURE_ORDER_NONE = 0,
	INTERFACE_GESTURE_ORDER_SPECIAL_MOVE = 1,
	INTERFACE_GESTURE_ORDER_LEASH_TYPE = 3,
	INTERFACE_GESTURE_ORDER_NEXT_SPELL_GESTURE = 11,
	INTERFACE_GESTURE_ORDER_CANCEL_POWER_UP = 13,
	INTERFACE_GESTURE_ORDER_POWER_UP = 14,
	INTERFACE_GESTURE_ORDER_FIGHT_SPELL = 11,
};

// Seconds the gesture for the hidden script has to be drawn in, and the land and gesture that start it.
#define INTERFACE_HIDDEN_SCRIPT_LAND    1
#define INTERFACE_HIDDEN_SCRIPT_GESTURE GESTURE_TYPE_SQUARE_WAVE
#define INTERFACE_HIDDEN_SCRIPT_NAME    "HiddenScript"

// The hand effects are declared as the opaque HandFX; PHandFX is the class that implements them.
static void RemoveHandEffectFromHand(CHand* hand)
{
	reinterpret_cast<PHandFX*>(hand->HandFx)->DoRemoveFromHandVisual();
}

bool32_t GInterface::InitSpellSelectionSystem(long gesture)
{
	memset(GestureWanted, 0, sizeof(GestureWanted));
	for (long spell = 0; spell < GINTERFACE_SPELL_COUNT; spell++)
	{
		SpellRequestable[spell] = false;
		for (long step = 0; step < GINTERFACE_SPELL_GESTURE_COUNT; step++)
		{
			SpellGestures[spell].Gestures[step] = GESTURE_TYPE_NONE;
		}
	}
	bool32_t found = false;
	Citadel* citadel = GGame::g_game->MyPlayer()->citadel.Get();
	if (citadel != NULL)
	{
		for (unsigned long i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				for (WorshipSpellIcon* icon = site->IconList.head; icon != NULL; icon = icon->next)
				{
					const GSpellSeedInfo* info = icon->seed_info.Get();
					SPELL_SEED_TYPE       type = icon->GetSpellSeedType();
					if (info->Gesture != GESTURE_TYPE_NONE && info->Gesture == gesture &&
					    icon->ValidForRequestSpell(status, POWER_UP_TYPE_NONE, true) == 1)
					{
						SpellGestures[type].Gestures[0] = info->Gesture;
						SpellGestures[type].Gestures[1] = info->SecondGesture;
						SpellGestures[type].Gestures[2] = info->ThirdGesture;
						SpellRequestable[type] = true;
						GestureWanted[info->SecondGesture] = true;
						found = true;
					}
				}
			}
		}
	}
	field_0x360 = 1;
	field_0x364 = found;
	SpellGestureSelectionTime = 0.0f;
	field_0x36c = gesture;
	SpellSelectionGesture = 0;
	if (found)
	{
		field_0x371 = false;
	}
	return found;
}

bool32_t GInterface::DoPowerUpSystem(LookingForArray& looking_for)
{
	if (!GGame::g_game->InGameTurn)
	{
		SpellGestureSelectionTime += LH3DTech::g_game_time_inc * SECONDS_PER_MILLISECOND;
	}
	if (SpellGestureSelectionTime > GSpellSystemInfo::GetInfo()->SpellSelectionTimeout)
	{
		field_0x364 = false;
	}
	looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = INTERFACE_GESTURE_ORDER_NONE;
	if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
	{
		RemoveHandEffectFromHand(hand.Get());
		FinishGesture(false);
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_21);
		field_0x364 = false;
		SpellGesturePacket.Gesture = 0;
		return true;
	}

	for (long gesture = 0; gesture < GESTURE_TYPE_LAST; gesture++)
	{
		if (gesture != GESTURE_TYPE_NONE && GestureWanted[gesture])
		{
			looking_for.Entries[gesture].Order = INTERFACE_GESTURE_ORDER_NEXT_SPELL_GESTURE;
		}
	}
	bool32_t wanted = false;
	long     recognised = GESTURE_TYPE_NONE;
	for (long gesture = 0; gesture < GESTURE_TYPE_LAST; gesture++)
	{
		if (gesture != GESTURE_TYPE_NONE && GestureWanted[gesture])
		{
			wanted = true;
			if (IsGestureRecognised(gesture))
			{
				recognised = gesture;
				break;
			}
		}
	}
	if (recognised != GESTURE_TYPE_NONE)
	{
		bool32_t advanced = false;
		for (long spell = 0; spell < GINTERFACE_SPELL_COUNT; spell++)
		{
			if (!SpellRequestable[spell])
			{
				continue;
			}
			if (SpellGestures[spell].Gestures[field_0x360] == recognised &&
			    GGame::g_game->MyPlayer()->ValidForRequestSpell(status, (SPELL_SEED_TYPE)spell) == 1)
			{
				if (!advanced)
				{
					advanced = true;
					FinishGesture(true);
					GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_16);
					SpellGesturePacket.Gesture = 0;
					SpellGestureSelectionTime = 0.0f;
				}
				SpellRequestable[spell] = true;
				if (field_0x360 + 1 == GINTERFACE_SPELL_GESTURE_COUNT ||
				    SpellGestures[spell].Gestures[field_0x360 + 1] == GESTURE_TYPE_NONE)
				{
					field_0x364 = false;
					GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_17);
					GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_SPELL, spell, 0L);
					return true;
				}
			}
			else
			{
				SpellRequestable[spell] = false;
			}
		}
		field_0x360++;
		memset(GestureWanted, 0, sizeof(GestureWanted));
		bool32_t remaining = false;
		for (long spell = 0; spell < GINTERFACE_SPELL_COUNT; spell++)
		{
			if (SpellRequestable[spell])
			{
				if (GGame::g_game->MyPlayer()->ValidForRequestSpell(status, (SPELL_SEED_TYPE)spell) == 1)
				{
					GestureWanted[SpellGestures[spell].Gestures[field_0x360]] = true;
					remaining = true;
				}
				else
				{
					SpellRequestable[spell] = false;
				}
			}
		}
		if (!remaining)
		{
			field_0x364 = false;
		}
	}
	else if (!wanted)
	{
		field_0x364 = false;
		return false;
	}
	for (long spell = 0; spell < GINTERFACE_SPELL_COUNT; spell++)
	{
		if (SpellRequestable[spell])
		{
			looking_for.Entries[SpellGestures[spell].Gestures[field_0x360]].SpellSeed = spell;
		}
	}
	return false;
}

bool32_t GInterface::DoSpellSelectionSystem(LookingForArray& looking_for)
{
	SpellSeed* seed = GetSpellSeedInHand();
	long       type = seed->GetSpellSeedInfo() - GSpellSeedInfo::Infos;
	if (SpellSelectionGesture != GESTURE_TYPE_NONE)
	{
		looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = INTERFACE_GESTURE_ORDER_CANCEL_POWER_UP;
		looking_for.Entries[GESTURE_TYPE_SCRIBBLE].PowerUp = POWER_UP_TYPE_NONE;
		looking_for.Entries[GESTURE_TYPE_SCRIBBLE].SpellSeed = type;
		if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
		{
			RemoveHandEffectFromHand(hand.Get());
			FinishGesture(false);
			SpellGesturePacket.Gesture = 0;
			InitPowerUpSystem();
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_20);
			GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_POWER_UP, (unsigned long)seed->Icon.Get()->GetIndexOffset(),
			                         (unsigned long)POWER_UP_TYPE_NONE);
			return true;
		}
	}
	else
	{
		looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = INTERFACE_GESTURE_ORDER_NONE;
		if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
		{
			RemoveHandEffectFromHand(hand.Get());
			FinishGesture(false);
			SpellGesturePacket.Gesture = 0;
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_22);
			InterfaceActionSetEmptyHandPacket();
			return true;
		}
	}
	for (long power_up = 0; power_up < POWER_UP_TYPE_LAST; power_up++)
	{
		uint32_t gesture = PowerUpGestures[power_up];
		if (gesture != GESTURE_TYPE_NONE && gesture != SpellSelectionGesture)
		{
			looking_for.Entries[gesture].Order = INTERFACE_GESTURE_ORDER_POWER_UP + power_up;
			looking_for.Entries[gesture].PowerUp = power_up;
			looking_for.Entries[gesture].SpellSeed = type;
			if (IsGestureRecognised(gesture) && seed->Icon.Get() != NULL)
			{
				FinishGesture(true);
				InitPowerUpSystem();
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_18);
				SpellSelectionGesture = gesture;
				GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_POWER_UP,
				                         (unsigned long)seed->Icon.Get()->GetIndexOffset(), (unsigned long)power_up);
				SpellGesturePacket.Gesture = gesture;
				return true;
			}
		}
	}
	return false;
}

bool32_t GInterface::DoLeashSelectionSystem(LookingForArray& looking_for)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL)
	{
		field_0x371 = false;
		return true;
	}
	if (!GGame::g_game->InGameTurn)
	{
		field_0x374 += LH3DTech::g_game_time_inc * SECONDS_PER_MILLISECOND;
	}
	if (field_0x374 > GSpellSystemInfo::GetInfo()->LeashSelectionTimeout)
	{
		field_0x371 = false;
	}
	if (creature->GetInterfaceStatusLeashOn() != status)
	{
		return false;
	}
	looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = INTERFACE_GESTURE_ORDER_NONE;
	if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
	{
		RemoveHandEffectFromHand(hand.Get());
		FinishGesture(false);
		field_0x371 = false;
		SpellGesturePacket.Gesture = 0;
		return true;
	}
	if (GGame::g_game->LandNumber == INTERFACE_HIDDEN_SCRIPT_LAND && !GGame::g_game->IsMultiplayerGame() &&
	    !GGame::g_game->SkirmishGame && IsGestureRecognised(INTERFACE_HIDDEN_SCRIPT_GESTURE))
	{
		GGame::g_game->gesture_system->Reset();
		GGame::g_game->script->StartScript(INTERFACE_HIDDEN_SCRIPT_NAME);
	}
	for (long leash = LEASH_TYPE_EVIL; leash <= LEASH_TYPE_LAST; leash++)
	{
		uint32_t gesture = GSpellSystemInfo::GetInfo()->LeashTypeGestures[leash];
		if (status->LeashStatus->LeashType != leash && creature->LeashEnabled[leash] && gesture != GESTURE_TYPE_NONE)
		{
			looking_for.Entries[gesture].Order = INTERFACE_GESTURE_ORDER_LEASH_TYPE + leash;
			looking_for.Entries[gesture].Leash = leash;
			if (IsGestureRecognised(gesture))
			{
				FinishGesture(true);
				SpellGesturePacket.Gesture = 0;
				GGame::g_game->SetPacket(PACKET_TYPE_TEMPLE_LEASH, (unsigned short)leash, (unsigned short)0);
				field_0x371 = false;
				return true;
			}
		}
	}
	return false;
}

// Sends the fight command to the map coord, and shows the fighter the arena position when it is the player's own.
static bool32_t FightToMapCoord(GInterface* self, const MapCoords& coords, bool apply)
{
	Creature* fighter = self->GetFightingObject();
	GArena*   arena = dynamic_cast<GArena*>(static_cast<Object*>(fighter));
	if (arena != NULL && arena->LinkedThing != NULL &&
	    reinterpret_cast<GInterfaceStatus*>(arena->LinkedThing) != GGame::g_game->MyInterfaceStatus())
	{
		return true;
	}
	if (self->ApplyRecievedPacketTurn != 0)
	{
		return true;
	}
	if (fighter == NULL)
	{
		return true;
	}
	if (!coords.InBounds())
	{
		return self->InterfaceActionFailed(fighter, coords);
	}
	uint32_t valid = apply ? fighter->ValidToApplyFightThisToMapCoord(self->status, coords)
	                       : fighter->ValidToSelectFightThisToMapCoord(self->status, coords);
	if (!valid)
	{
		return self->InterfaceActionFailed(fighter, coords);
	}
	Creature* creature = dynamic_cast<Creature*>(static_cast<Object*>(fighter));
	if (creature == NULL)
	{
		return true;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	LHPoint       point = coords.ConvertToLHPoint();
	LHPoint       centreToPoint(point.x - creature3d->ArenaCentre.x, 0.0f, point.z - creature3d->ArenaCentre.z);
	if (sqrt(centreToPoint.x * centreToPoint.x + centreToPoint.z * centreToPoint.z) >= creature3d->ArenaRadius ||
	    creature3d->field_0x4b30 >= INTERFACE_MAX_FIGHT_INTERSECTIONS)
	{
		return true;
	}
	float   dx = point.x - creature3d->position.x;
	float   dy = point.y - creature3d->position.y;
	float   dz = point.z - creature3d->position.z;
	float   angle = -creature3d->Heading;
	LHPoint relative(cos(angle) * dx - sin(angle) * dz, dy, cos(angle) * dz + sin(angle) * dx);
	if (creature == GGame::g_game->MyPlayer()->GetCreature())
	{
		creature3d->AddFightIntersection(point, relative);
	}
	GGame::g_game->SetPacket(apply ? PACKET_TYPE_APPLY_MAP_COORD_TO_FIGHT : PACKET_TYPE_SELECT_MAP_COORD_TO_FIGHT,
	                         coords);
	self->InterfaceActionAppliedTurn();
	SoundTag::Create(coords, LH_SAMPLE_G_ACKNOWLEDGECOMMAND, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return true;
}

bool32_t GInterface::InterfaceActionSelectInterfacePosToFight(const MapCoords& coords)
{
	return FightToMapCoord(this, coords, false);
}

bool32_t GInterface::InterfaceActionApplyInterfacePosToFight(const MapCoords& coords)
{
	return FightToMapCoord(this, coords, true);
}

// BW1W120 005cee30 BW1M119 inlined
void GInterface::StartPowerUpSystem()
{
	InitPowerUpSystem();
	flags.ApplyLock = true;
	StartUsingRSystem();
	SpellSeed* seed = status->GetSpellSeedInMagicHand();
	if (seed != NULL)
	{
		SpellSelectionGesture = seed->GetMagicInfo()->GestureType;
	}
}
