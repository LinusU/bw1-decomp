// Native implementation of the short parts of the creature room that upstream has not recovered.
#include <Black/CreatureRoom.h>

#include <Black/Game.h>
#include <Black/Temple.h>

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
