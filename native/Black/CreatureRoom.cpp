// Native implementation of the short parts of the creature room that upstream has not recovered.
#include <Black/CreatureRoom.h>

#include <Black/Game.h>
#include <Black/Temple.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

void CreatureRoom::Clear()
{
	ScrollToolTipSet = false;
	SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
	ScrollZoomedIn = false;
}

void CreatureRoom::Update()
{
	TempleRoom::Update();
	if (Temple::LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		Temple::LeaveCitadel = false;
		return;
	}
	UpdateBeltsAndMedals();
}

void CreatureRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	TempleRoom::UpdateMouse(coord, message);
}

void CreatureRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	TempleRoom::UpdateKeyboard(key, modifiers);
}

// Saving the screen shot as a JPEG is not native yet, so only the case of no screen shot waiting is.
// BW1W120 007899f0 BW1M119 01093ca0
void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		bw1_trap_missing_function("CreatureRoom::ProcessScreenShot saving a JPEG [BW1W120 007899f0]");
	}
}
