#include "CreatureRoomCamera.h"

#include "ColourConstants.h" /* For White */
#include "CreatureRoom.h"

// BW1W120 00c27838
bool32_t (*CreatureRoom::ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureSet, //
	CreatureRoom::CreatureScrollFightSet,    //
	CreatureRoom::CreatureScrollLikesSet,    //
	CreatureRoom::CreatureScrollMagicSet,    //
};

// BW1W120 00c27848
bool32_t (*CreatureRoom::ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureGet, //
	CreatureRoom::CreatureScrollFightGet,    //
	CreatureRoom::CreatureScrollLikesGet,    //
	CreatureRoom::CreatureScrollMagicGet,    //
};

// BW1W120 00c27858
ControlDescriptionData CreatureRoom::Controls[CREATURE_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_CREATURE"}, //
	{"LH_SCROLL_FIGHT"},    //
	{"LH_SCROLL_LIKES"},    //
	{"LH_SCROLL_MAGIC"},    //
};

void CreatureRoomCamera::Close()
{
	InnerCamera::Close();
}
