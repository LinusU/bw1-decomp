// Native definitions of the credits room's control tables, whose storage the original linked into this unit.
#include <Black/CreditsRoom.h>

// BW1W120 00c280c8
bool32_t (*CreditsRoom::ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsSet,     //
	CreditsScrollNavigationSet,  //
	CreditsScrollCreatureSet,    //
	CreditsScrollVillageLifeSet, //
	CreditsScrollMiraclesSet,    //
	CreditsScrollMiscalaneusSet, //
	CreditsScrollTextHistorySet, //
};

// BW1W120 00c280e4
bool32_t (*CreditsRoom::ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsGet,     //
	CreditsScrollNavigationGet,  //
	CreditsScrollCreatureGet,    //
	CreditsScrollVillageLifeGet, //
	CreditsScrollMiraclesGet,    //
	CreditsScrollMiscalaneusGet, //
	CreditsScrollTextHistoryGet, //
};

// BW1W120 00c28100
ControlDescriptionData CreditsRoom::Controls[CREDITS_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_LIB01"}, //
	{"LH_SCROLL_LIB02"}, //
	{"LH_SCROLL_LIB03"}, //
	{"LH_SCROLL_LIB04"}, //
	{"LH_SCROLL_LIB05"}, //
	{"LH_SCROLL_LIB06"}, //
	{"LH_SCROLL_LIB07"}, //
};
