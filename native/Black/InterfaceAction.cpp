// Native, non-matching implementations of the GInterface action functions that upstream has not decompiled yet.
#include <Black/CreatureMentalEditor.h>
#include <Black/FrontEnd.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/HelpSystem.h>
#include <Black/Influence.h>
#include <Black/Interface.h>
#include <Black/InterfaceActionStateTable.h>
#include <Black/InterfaceStatus.h>
#include <Black/LeashStatus.h>
#include <Black/ControlHand.h>
#include <Black/Object.h>
#include <Black/PSysEditor.h>
#include <Black/alexmfc.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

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

	if (SetupBox::GetCurrentActiveBox())
	{
		BW1_UNIMPLEMENTED("GInterface::InterfaceActionProcessFirstGUIFeatures while a setup box is active");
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
