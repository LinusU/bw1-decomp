// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/SaveGameRoom.h>

// SaveGameRoom::ControlSetCallbacks and SaveGameRoom::ControlGetCallbacks are not defined: their entries are
// 170 anonymous wrappers (BW1W120 00791360 and following) around undecompiled slot handlers.

// BW1W120 00e05ef4
wchar_t SaveGameRoom::ToolTipSlotName[18];
// BW1W120 00e05f28
wchar_t SaveGameRoom::SaveGameName[0x40];
// BW1W120 00e05f18
LHLinkedList<TempleSaveGame*> SaveGameRoom::SaveGames;
// BW1W120 00e05fac
LH3DTexture* SaveGameRoom::ScrollTexture;
// BW1W120 00e05fb0
LH3DMaterial* SaveGameRoom::ScrollMaterial;
// BW1W120 00e05fc4
TempleSaveGame* SaveGameRoom::CurrentSaveGame;
// BW1W120 00e05fcc
SubmeshName* SaveGameRoom::ScrollSubMesh;
// BW1W120 00e05fd8
LH3DTexture* SaveGameRoom::PictureTexture;
// BW1W120 00e05fdc
LH3DMaterial* SaveGameRoom::PictureMaterial;

// BW1W120 00c28c10
ControlDescriptionData SaveGameRoom::Controls[SAVE_GAME_ROOM_CONTROL_COUNT] = {
	{"LH_PICTURE_savegame_01"}, //
	{"LH_PICTURE_SAVEGAME_02"}, //
	{"LH_PICTURE_SAVEGAME_03"}, //
	{"LH_PICTURE_SAVEGAME_04"}, //
	{"LH_PICTURE_SAVEGAME_05"}, //
	{"LH_PICTURE_SAVEGAME_06"}, //
	{"LH_PICTURE_SAVEGAME_07"}, //
	{"LH_PICTURE_SAVEGAME_08"}, //
	{"LH_PICTURE_SAVEGAME_09"}, //
	{"LH_PICTURE_SAVEGAME_10"}, //
	{"LH_PICTURE_SAVEGAME_11"}, //
	{"LH_PICTURE_SAVEGAME_12"}, //
	{"LH_PICTURE_SAVEGAME_13"}, //
	{"LH_PICTURE_SAVEGAME_14"}, //
	{"LH_PICTURE_SAVEGAME_15"}, //
	{"LH_PICTURE_SAVEGAME_16"}, //
	{"LH_PICTURE_SAVEGAME_17"}, //
	{"LH_PICTURE_SAVEGAME_18"}, //
	{"LH_PICTURE_SAVEGAME_19"}, //
	{"LH_PICTURE_SAVEGAME_20"}, //
	{"LH_PICTURE_SAVEGAME_21"}, //
	{"LH_BUTTON_SAVE00"}, //
	{"LH_BUTTON_SAVE01"}, //
	{"LH_BUTTON_SAVE02"}, //
	{"LH_BUTTON_SAVE03"}, //
	{"LH_BUTTON_SAVE04"}, //
	{"LH_BUTTON_SAVE05"}, //
	{"LH_BUTTON_SAVE06"}, //
	{"LH_BUTTON_SAVE07"}, //
	{"LH_BUTTON_SAVE08"}, //
	{"LH_BUTTON_SAVE09"}, //
	{"LH_BUTTON_SAVE10"}, //
	{"LH_BUTTON_SAVE11"}, //
	{"LH_BUTTON_SAVE12"}, //
	{"LH_BUTTON_SAVE13"}, //
	{"LH_BUTTON_SAVE14"}, //
	{"LH_BUTTON_SAVE15"}, //
	{"LH_BUTTON_SAVE16"}, //
	{"LH_BUTTON_SAVE17"}, //
	{"LH_BUTTON_SAVE18"}, //
	{"LH_BUTTON_SAVE19"}, //
	{"LH_BUTTON_SAVE20"}, //
	{"LH_BUTTON_LOAD00"}, //
	{"LH_BUTTON_LOAD01"}, //
	{"LH_BUTTON_LOAD02"}, //
	{"LH_BUTTON_LOAD03"}, //
	{"LH_BUTTON_LOAD04"}, //
	{"LH_BUTTON_LOAD05"}, //
	{"LH_BUTTON_LOAD06"}, //
	{"LH_BUTTON_LOAD07"}, //
	{"LH_BUTTON_LOAD08"}, //
	{"LH_BUTTON_LOAD09"}, //
	{"LH_BUTTON_LOAD10"}, //
	{"LH_BUTTON_LOAD11"}, //
	{"LH_BUTTON_LOAD12"}, //
	{"LH_BUTTON_LOAD13"}, //
	{"LH_BUTTON_LOAD14"}, //
	{"LH_BUTTON_LOAD15"}, //
	{"LH_BUTTON_LOAD16"}, //
	{"LH_BUTTON_LOAD17"}, //
	{"LH_BUTTON_LOAD18"}, //
	{"LH_BUTTON_LOAD19"}, //
	{"LH_BUTTON_LOAD20"}, //
	{"LH_BUTTON_DELETE00"}, //
	{"LH_BUTTON_DELETE01"}, //
	{"LH_BUTTON_DELETE02"}, //
	{"LH_BUTTON_DELETE03"}, //
	{"LH_BUTTON_DELETE04"}, //
	{"LH_BUTTON_DELETE05"}, //
	{"LH_BUTTON_DELETE06"}, //
	{"LH_BUTTON_DELETE07"}, //
	{"LH_BUTTON_DELETE08"}, //
	{"LH_BUTTON_DELETE09"}, //
	{"LH_BUTTON_DELETE10"}, //
	{"LH_BUTTON_DELETE11"}, //
	{"LH_BUTTON_DELETE12"}, //
	{"LH_BUTTON_DELETE13"}, //
	{"LH_BUTTON_DELETE14"}, //
	{"LH_BUTTON_DELETE15"}, //
	{"LH_BUTTON_DELETE16"}, //
	{"LH_BUTTON_DELETE17"}, //
	{"LH_BUTTON_DELETE18"}, //
	{"LH_BUTTON_DELETE19"}, //
	{"LH_BUTTON_DELETE20"}, //
	{"LH_Scroll_Savegame"}, //
};
