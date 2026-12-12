// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/WorldRoom.h>

// BW1W120 00c2a7a8
bool32_t (*WorldRoom::ControlSetCallbacks[WORLD_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	WorldRoom::WorldButtonDisplayCitadelCheckedSet, //
	WorldRoom::WorldButtonDisplayCitadelUncheckedSet, //
	WorldRoom::WorldButtonDisplayCreatureCheckedSet, //
	WorldRoom::WorldButtonDisplayCreatureUncheckedSet, //
	WorldRoom::WorldButtonDisplayMagicActivityCheckedSet, //
	WorldRoom::WorldButtonDisplayMagicActivityUncheckedSet, //
	WorldRoom::WorldButtonDisplayInfluenceCheckedSet, //
	WorldRoom::WorldButtonDisplayInfluenceUncheckedSet, //
	WorldRoom::WorldButtonDisplayChallengesCheckedSet, //
	WorldRoom::WorldButtonDisplayChallengesUncheckedSet, //
	WorldRoom::WorldScrollSet, //
};

// BW1W120 00c2a7d4
bool32_t (*WorldRoom::ControlGetCallbacks[WORLD_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	WorldRoom::WorldButtonDisplayCitadelCheckedGet, //
	WorldRoom::WorldButtonDisplayCitadelUncheckedGet, //
	WorldRoom::WorldButtonDisplayCreatureCheckedGet, //
	WorldRoom::WorldButtonDisplayCreatureUncheckedGet, //
	WorldRoom::WorldButtonDisplayMagicActivityCheckedGet, //
	WorldRoom::WorldButtonDisplayMagicActivityUncheckedGet, //
	WorldRoom::WorldButtonDisplayInfluenceCheckedGet, //
	WorldRoom::WorldButtonDisplayInfluenceUncheckedGet, //
	WorldRoom::WorldButtonDisplayChallengesCheckedGet, //
	WorldRoom::WorldButtonDisplayChallengesUncheckedGet, //
	WorldRoom::WorldScrollGet, //
};

// BW1W120 00c2a800
ControlDescriptionData WorldRoom::Controls[WORLD_ROOM_CONTROL_COUNT] = {
	{"LH_CheckBox_DisplayCitadel_Checked"}, //
	{"LH_CheckBox_DisplayCitadel_Unchecked"}, //
	{"LH_CheckBox_DisplayCreature_Checked"}, //
	{"LH_CheckBox_DisplayCreature_Unchecked"}, //
	{"LH_CheckBox_DisplayMagicActivity_Checked"}, //
	{"LH_CheckBox_DisplayMagicActivity_Unchecked"}, //
	{"LH_CheckBox_DisplayInfluence_Checked"}, //
	{"LH_CheckBox_DisplayInfluence_Unchecked"}, //
	{"LH_CheckBox_DisplayChallenges_Checked"}, //
	{"LH_CheckBox_DisplayChallenges_Unchecked"}, //
	{"LH_Scroll_World"}, //
};
