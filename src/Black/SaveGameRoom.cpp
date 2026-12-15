#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "SaveGameRoom.h"

#include <stdio.h>   /* For sprintf, swprintf */
#include <stdlib.h>  /* For atoi */
#include <string.h>  /* For memset, strcmp, strcpy, _stricmp, wcscpy, wcslen */
#include <time.h>    /* For localtime, time */
#include <windows.h> /* For GetDateFormat, GetTimeFormat */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For CHAR2WCHAR, struct GatheringText */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHDir.h>                   /* For struct LHDir */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For UNICODE_sprintf */

#include "ColourConstants.h"   /* For White */
#include "ControlHand.h"       /* For class CHand */
#include "Game.h"              /* For class GGame */
#include "GameLandConstants.h" /* For GAME_NUM_CAMPAIGN_LANDS */
#include "GameTimeConstants.h"
#include "HelpText.h"        /* For struct HelpTextData */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoomCamera.h" /* For struct InnerCamera, enum WORLD_ROOM_DOOR */
#include <Lionhead/LH3DLib/development/LH3DCT.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/HelpTextEnums.h>
#include <chlasm/LHSample.h>
#include "Alignment.h"
#include "Audio.h"
#include "ChallengeRoom.h"
#include "DialogBoxBase.h"
#include "DialogBoxSaveMessage.h"
#include "Global.h"
#include "InnerCamera.h"
#include "Player.h"
#include "PlayerProfile.h"
#include "WorldRoom.h"
#include "GameOSFile.h"
#include "PathCreator.h"
#include "alexmfc.h"

#define SAVE_GAME_ROOM_SCROLL_CAMERA_ROLL       (-30.0f)
#define SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT    "%s\\%d.sav"
#define SAVE_GAME_ROOM_INFO_FILE_FORMAT         "%s\\SaveGame.inf"
#define SAVE_GAME_ROOM_INFO_TEXT_BYTES          0x80
#define SAVE_GAME_ROOM_TUTORIAL_SCRIPT          "CitadelSaveGameRoomHelp"
#define SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE 2
#define SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE 8
#define SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS   2
#define SAVE_GAME_ROOM_LO_RES_PICTURE_ROWS      4
#define SAVE_GAME_ROOM_PICTURE_TEXTURE_FLAGS    (LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA)
#define SAVE_GAME_ROOM_PICTURE_RENDER_MODE      LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA
#define SAVE_GAME_ROOM_PICTURE_FILE_SIZE        256
#define SAVE_GAME_ROOM_HI_RES_PICTURE_HEIGHT    128
#define SAVE_GAME_ROOM_LO_RES_PICTURE_WIDTH     128
#define SAVE_GAME_ROOM_LO_RES_PICTURE_HEIGHT    64
#define SAVE_GAME_ROOM_PICTURE_CAMERA_ROLL      20.0f
#define SAVE_GAME_ROOM_NUM_SCROLL_SQUEAKS       (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define SAVE_GAME_ROOM_LOAD_HELP_SCRIPT         "CitadelSaveGameRoomLoadHelp"
#define SAVE_GAME_ROOM_SECONDS_PER_MINUTE       60
#define SAVE_GAME_ROOM_MINUTES_PER_HOUR         60
#define SAVE_GAME_ROOM_SECONDS_PER_HOUR         (SAVE_GAME_ROOM_SECONDS_PER_MINUTE * SAVE_GAME_ROOM_MINUTES_PER_HOUR)
#define SAVE_GAME_ROOM_TOOL_TIP_NAME_LENGTH     16
#define SAVE_GAME_ROOM_TOOL_TIP_ELLIPSIS_LENGTH 3
#define SAVE_GAME_ROOM_NAME_BUFFER_LENGTH       0x80
#define SAVE_GAME_ROOM_SCROLL_ARROW_ALIGN       (KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN)
#define SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT    "%s\\%i"
#define SAVE_GAME_ROOM_FIRST_LAND_SLOT          SAVE_GAME_ROOM_VORTEX_SLOT
#define SAVE_GAME_ROOM_LAST_LAND_SLOT           18
#define SAVE_GAME_ROOM_LAST_LAND_NUMBER         4
#define SAVE_GAME_ROOM_PATH_FORMAT              "%s\\%s"
#define SAVE_GAME_ROOM_TEMPORARY_PICTURE        "save_game_picture_temporary.raw"
#define SAVE_GAME_ROOM_LO_RES_PICTURE_FORMAT    "save_game_picture_lores_%i.raw"
#define SAVE_GAME_ROOM_HI_RES_PICTURE_FORMAT    "save_game_picture_hires_%i.raw"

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
	{"LH_BUTTON_SAVE00"},       //
	{"LH_BUTTON_SAVE01"},       //
	{"LH_BUTTON_SAVE02"},       //
	{"LH_BUTTON_SAVE03"},       //
	{"LH_BUTTON_SAVE04"},       //
	{"LH_BUTTON_SAVE05"},       //
	{"LH_BUTTON_SAVE06"},       //
	{"LH_BUTTON_SAVE07"},       //
	{"LH_BUTTON_SAVE08"},       //
	{"LH_BUTTON_SAVE09"},       //
	{"LH_BUTTON_SAVE10"},       //
	{"LH_BUTTON_SAVE11"},       //
	{"LH_BUTTON_SAVE12"},       //
	{"LH_BUTTON_SAVE13"},       //
	{"LH_BUTTON_SAVE14"},       //
	{"LH_BUTTON_SAVE15"},       //
	{"LH_BUTTON_SAVE16"},       //
	{"LH_BUTTON_SAVE17"},       //
	{"LH_BUTTON_SAVE18"},       //
	{"LH_BUTTON_SAVE19"},       //
	{"LH_BUTTON_SAVE20"},       //
	{"LH_BUTTON_LOAD00"},       //
	{"LH_BUTTON_LOAD01"},       //
	{"LH_BUTTON_LOAD02"},       //
	{"LH_BUTTON_LOAD03"},       //
	{"LH_BUTTON_LOAD04"},       //
	{"LH_BUTTON_LOAD05"},       //
	{"LH_BUTTON_LOAD06"},       //
	{"LH_BUTTON_LOAD07"},       //
	{"LH_BUTTON_LOAD08"},       //
	{"LH_BUTTON_LOAD09"},       //
	{"LH_BUTTON_LOAD10"},       //
	{"LH_BUTTON_LOAD11"},       //
	{"LH_BUTTON_LOAD12"},       //
	{"LH_BUTTON_LOAD13"},       //
	{"LH_BUTTON_LOAD14"},       //
	{"LH_BUTTON_LOAD15"},       //
	{"LH_BUTTON_LOAD16"},       //
	{"LH_BUTTON_LOAD17"},       //
	{"LH_BUTTON_LOAD18"},       //
	{"LH_BUTTON_LOAD19"},       //
	{"LH_BUTTON_LOAD20"},       //
	{"LH_BUTTON_DELETE00"},     //
	{"LH_BUTTON_DELETE01"},     //
	{"LH_BUTTON_DELETE02"},     //
	{"LH_BUTTON_DELETE03"},     //
	{"LH_BUTTON_DELETE04"},     //
	{"LH_BUTTON_DELETE05"},     //
	{"LH_BUTTON_DELETE06"},     //
	{"LH_BUTTON_DELETE07"},     //
	{"LH_BUTTON_DELETE08"},     //
	{"LH_BUTTON_DELETE09"},     //
	{"LH_BUTTON_DELETE10"},     //
	{"LH_BUTTON_DELETE11"},     //
	{"LH_BUTTON_DELETE12"},     //
	{"LH_BUTTON_DELETE13"},     //
	{"LH_BUTTON_DELETE14"},     //
	{"LH_BUTTON_DELETE15"},     //
	{"LH_BUTTON_DELETE16"},     //
	{"LH_BUTTON_DELETE17"},     //
	{"LH_BUTTON_DELETE18"},     //
	{"LH_BUTTON_DELETE19"},     //
	{"LH_BUTTON_DELETE20"},     //
	{"LH_Scroll_Savegame"},     //
};

// BW1W120 00e05fc0
long SaveGameRoom::CurrentSlot;

// BW1W120 00e05fbc
bool32_t SaveGameRoom::CurrentSaveGameExists;

// BW1W120 00e05fc8
bool32_t SaveGameRoom::ButtonHighlighted;

// BW1W120 00e05fd0
bool32_t SaveGameRoom::ShowScrollText;

// BW1W120 00e05fd4
bool32_t SaveGameRoom::PictureHighlighted;

// BW1W120 00e01ef4
wchar_t SaveGameRoom::ScrollText[SAVE_GAME_ROOM_SCROLL_TEXT_LENGTH];

// BW1W120 00e05fb4
long SaveGameRoom::ScrollOffset;

// BW1W120 00e05fb8
unsigned long SaveGameRoom::ScrollNumLines;

void SaveGameRoom::Clear()
{
	SaveGames.head.Clear();
	memset(ScrollText, 0, sizeof(ScrollText));
	memset(SaveGameName, 0, sizeof(SaveGameName));
	memset(ToolTipSlotName, 0, sizeof(ToolTipSlotName));
	SaveGames.count = 0;
	ScrollTexture = NULL;
	ScrollMaterial = NULL;
	CurrentSaveGameExists = false;
	CurrentSaveGame = NULL;
	ButtonHighlighted = false;
	ScrollSubMesh = NULL;
	ShowScrollText = false;
	PictureHighlighted = false;
	ScrollOffset = 0;
	ScrollNumLines = 0;
	PictureTexture = NULL;
	PictureMaterial = NULL;
}

void SaveGameRoom::DestroyPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_PICTURE_TEXTURE_COUNT; i++)
	{
		if (PictureTextures[i] != NULL)
		{
			PictureTextures[i]->Release();
			PictureTextures[i] = NULL;
		}
		if (PictureMaterials[i] != NULL)
		{
			PictureMaterials[i]->texture = NULL;
			PictureMaterials[i] = NULL;
		}
	}
}

bool32_t SaveGameRoom::LoadGameInfo(char* path, TempleSaveGame* save_game, long slot)
{
	LHReleasedOSFile file;
	char             fileName[MAX_PATH];
	sprintf(fileName, SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT, path, static_cast<int>(slot));
	if (file.Open(fileName, LH_FILE_READ_WRITE))
	{
		return false;
	}
	file.Close();
	sprintf(fileName, SAVE_GAME_ROOM_INFO_FILE_FORMAT, path);
	if (file.Open(fileName, LH_FILE_READ_WRITE))
	{
		return false;
	}
	size_t   read;
	uint32_t savedSlot;
	wchar_t  dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH + 1];
	wchar_t  name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH + 1];
	memset(dateAndTime, 0, sizeof(dateAndTime));
	memset(name, 0, sizeof(name));
	file.Read(&savedSlot, sizeof(savedSlot), &read);
	save_game->Slot = savedSlot;
	file.Read(dateAndTime, SAVE_GAME_ROOM_INFO_TEXT_BYTES, &read);
	wcscpy(save_game->DateAndTime, dateAndTime);
	file.Read(name, SAVE_GAME_ROOM_INFO_TEXT_BYTES, &read);
	wcscpy(save_game->Name, name);
	file.Close();
	return true;
}

void SaveGameRoom::SaveGameScrollSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, SAVE_GAME_ROOM_SCROLL_CAMERA_ROLL, 0.0f, 0.0f);
	HiResPictureShown = false;
	if (GGame::g_game->temple->HelpSuppressed == 0)
	{
		Temple::StartTempleScript(SAVE_GAME_ROOM_TUTORIAL_SCRIPT);
	}
}

void SaveGameRoom::SaveGameDeleteButtonSet(CallbackData& data, unsigned long index)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		CurrentSlot = index;
		ComfirmForDeleteGame();
	}
}

// The wrappers the original gave each control: constant-index calls into the slot handlers.
#define SAVE_GAME_ROOM_SLOT_CALLBACKS(Slot) \
	static bool32_t PictureSet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGamePictureSet(data, Slot); \
		return true; \
	} \
	static bool32_t PictureGet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGamePictureGet(data, Slot); \
		return true; \
	} \
	static bool32_t SaveButtonSet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameSaveButtonSet(data, Slot); \
		return true; \
	} \
	static bool32_t SaveButtonGet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameSaveButtonGet(data, Slot); \
		return true; \
	} \
	static bool32_t LoadButtonSet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameLoadButtonSet(data, Slot); \
		return true; \
	} \
	static bool32_t LoadButtonGet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameLoadButtonGet(data, Slot); \
		return true; \
	} \
	static bool32_t DeleteButtonSet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameDeleteButtonSet(data, Slot); \
		return true; \
	} \
	static bool32_t DeleteButtonGet##Slot(CallbackData& data) \
	{ \
		SaveGameRoom::SaveGameDeleteButtonGet(data, Slot); \
		return true; \
	}

SAVE_GAME_ROOM_SLOT_CALLBACKS(0)
SAVE_GAME_ROOM_SLOT_CALLBACKS(1)
SAVE_GAME_ROOM_SLOT_CALLBACKS(2)
SAVE_GAME_ROOM_SLOT_CALLBACKS(3)
SAVE_GAME_ROOM_SLOT_CALLBACKS(4)
SAVE_GAME_ROOM_SLOT_CALLBACKS(5)
SAVE_GAME_ROOM_SLOT_CALLBACKS(6)
SAVE_GAME_ROOM_SLOT_CALLBACKS(7)
SAVE_GAME_ROOM_SLOT_CALLBACKS(8)
SAVE_GAME_ROOM_SLOT_CALLBACKS(9)
SAVE_GAME_ROOM_SLOT_CALLBACKS(10)
SAVE_GAME_ROOM_SLOT_CALLBACKS(11)
SAVE_GAME_ROOM_SLOT_CALLBACKS(12)
SAVE_GAME_ROOM_SLOT_CALLBACKS(13)
SAVE_GAME_ROOM_SLOT_CALLBACKS(14)
SAVE_GAME_ROOM_SLOT_CALLBACKS(15)
SAVE_GAME_ROOM_SLOT_CALLBACKS(16)
SAVE_GAME_ROOM_SLOT_CALLBACKS(17)
SAVE_GAME_ROOM_SLOT_CALLBACKS(18)
SAVE_GAME_ROOM_SLOT_CALLBACKS(19)
SAVE_GAME_ROOM_SLOT_CALLBACKS(20)

static bool32_t ScrollSet(CallbackData& data)
{
	SaveGameRoom::SaveGameScrollSet(data);
	return true;
}

static bool32_t ScrollGet(CallbackData& data)
{
	SaveGameRoom::SaveGameScrollGet(data);
	return true;
}

#define SAVE_GAME_ROOM_CALLBACKS(Handler)                                                                              \
	Handler##0, Handler##1, Handler##2, Handler##3, Handler##4, Handler##5, Handler##6, Handler##7, Handler##8,       \
		Handler##9, Handler##10, Handler##11, Handler##12, Handler##13, Handler##14, Handler##15, Handler##16,           \
		Handler##17, Handler##18, Handler##19, Handler##20

// BW1W120 00c28968
bool32_t (*SaveGameRoom::ControlSetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	SAVE_GAME_ROOM_CALLBACKS(PictureSet),      //
	SAVE_GAME_ROOM_CALLBACKS(SaveButtonSet),   //
	SAVE_GAME_ROOM_CALLBACKS(LoadButtonSet),   //
	SAVE_GAME_ROOM_CALLBACKS(DeleteButtonSet), //
	ScrollSet,                                 //
};

// BW1W120 00c28abc
bool32_t (*SaveGameRoom::ControlGetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	SAVE_GAME_ROOM_CALLBACKS(PictureGet),      //
	SAVE_GAME_ROOM_CALLBACKS(SaveButtonGet),   //
	SAVE_GAME_ROOM_CALLBACKS(LoadButtonGet),   //
	SAVE_GAME_ROOM_CALLBACKS(DeleteButtonGet), //
	ScrollGet,                                 //
};

void SaveGameRoom::FindTextureFilenameTemporary(char* name)
{
	sprintf(name, SAVE_GAME_ROOM_TEMPORARY_PICTURE);
}

void SaveGameRoom::FindTextureFilenameTemporaryWithPath(char* path)
{
	char picturesPath[MAX_PATH];
	char fileName[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameTemporary(fileName);
	sprintf(path, SAVE_GAME_ROOM_PATH_FORMAT, picturesPath, fileName);
}

void SaveGameRoom::FindTextureFilenameLoRes(char* name, unsigned long index)
{
	sprintf(name, SAVE_GAME_ROOM_LO_RES_PICTURE_FORMAT, static_cast<int>(index));
}

void SaveGameRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long index)
{
	char picturesPath[MAX_PATH];
	char fileName[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameLoRes(fileName, index);
	sprintf(path, SAVE_GAME_ROOM_PATH_FORMAT, picturesPath, fileName);
}

void SaveGameRoom::FindTextureFilenameHiRes(char* name, unsigned long index)
{
	sprintf(name, SAVE_GAME_ROOM_HI_RES_PICTURE_FORMAT, static_cast<int>(index));
}

void SaveGameRoom::FindTextureFilenameHiResWithPath(char* path, unsigned long index)
{
	char picturesPath[MAX_PATH];
	char fileName[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameHiRes(fileName, index);
	sprintf(path, SAVE_GAME_ROOM_PATH_FORMAT, picturesPath, fileName);
}

static void CalculateLoResUV(unsigned long index, float& u0, float& v0, float& u1, float& v1)
{
	const uint32_t picture = index % SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE;
	u0 = (picture % SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS);
	v0 = (picture / SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(SAVE_GAME_ROOM_LO_RES_PICTURE_ROWS);
	u1 = u0 + 1.0f / SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS;
	v1 = v0 + 1.0f / SAVE_GAME_ROOM_LO_RES_PICTURE_ROWS;
}

static void CalculateHiResUV(unsigned long index, float& u0, float& v0, float& u1, float& v1)
{
	u0 = 0.0f;
	v0 =
		(index % SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE) / static_cast<float>(SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE);
	u1 = u0 + 1.0f;
	v1 = v0 + 1.0f / SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE;
}

void SaveGameRoom::FindPictureAndUVLoRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path)
{
	CalculateLoResUV(index, u0, v0, u1, v1);
	FindTextureFilenameLoResWithPath(path, index / SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE);
}

void SaveGameRoom::FindPictureAndUVHiRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path)
{
	CalculateHiResUV(index, u0, v0, u1, v1);
	FindTextureFilenameHiResWithPath(path, index / SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE);
}

LH3DMaterial* SaveGameRoom::FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1)
{
	if (index == HiResPictureIndex)
	{
		CalculateHiResUV(index, u0, v0, u1, v1);
		return HiResPictureMaterial;
	}
	CalculateLoResUV(index, u0, v0, u1, v1);
	return PictureMaterials[index / SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE];
}

void SaveGameRoom::InitPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_PICTURE_TEXTURE_COUNT; i++)
	{
		char path[MAX_PATH];
		FindTextureFilenameLoResWithPath(path, i);
		PictureTextures[i] = LH3DTexture::Create(path, SAVE_GAME_ROOM_PICTURE_TEXTURE_FLAGS, 0, NULL);
		PictureMaterials[i] = LH3DRender::CreateMaterial(SAVE_GAME_ROOM_PICTURE_RENDER_MODE, PictureTextures[i]);
	}
}

void SaveGameRoom::MakeHiResPicture(unsigned long index)
{
	DestroyHiResPicture();
	char path[MAX_PATH];
	FindTextureFilenameHiResWithPath(path, index / SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE);
	HiResPictureTexture = LH3DTexture::Create(path, SAVE_GAME_ROOM_PICTURE_TEXTURE_FLAGS, 0, NULL);
	HiResPictureMaterial = LH3DRender::CreateMaterial(SAVE_GAME_ROOM_PICTURE_RENDER_MODE, HiResPictureTexture);
}

bool32_t SaveGameRoom::SaveGameInfo(char* path, TempleSaveGame* save_game)
{
	LHReleasedOSFile file;
	char             fileName[MAX_PATH];
	sprintf(fileName, SAVE_GAME_ROOM_INFO_FILE_FORMAT, path);
	if (file.Open(fileName, LH_FILE_READ_WRITE))
	{
		return false;
	}
	size_t   written;
	uint32_t slotInLand = save_game->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND;
	file.Write(&slotInLand, sizeof(slotInLand), &written);
	wchar_t dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH + 1];
	wchar_t name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH + 1];
	memset(dateAndTime, 0, sizeof(dateAndTime));
	memset(name, 0, sizeof(name));
	wcscpy(dateAndTime, save_game->DateAndTime);
	file.Write(dateAndTime, SAVE_GAME_ROOM_INFO_TEXT_BYTES, &written);
	wcscpy(name, save_game->Name);
	file.Write(name, SAVE_GAME_ROOM_INFO_TEXT_BYTES, &written);
	file.Close();
	return true;
}

static LH3DCT* CreateBlankPictureFile()
{
	int lowRes = LH3DTexture::g_b_use_low_res;
	LH3DTexture::g_b_use_low_res = false;
	LH3DCT* picture = LH3DCT::Create(NULL, false);
	LH3DTexture::g_b_use_low_res = lowRes;
	return picture;
}

void SaveGameRoom::CopyTemporarySavePictureToProperSavePicture(unsigned long index)
{
	char     temporaryPath[MAX_PATH];
	char     hiResPath[MAX_PATH];
	char     loResPath[MAX_PATH];
	float    hiResU0, hiResV0, hiResU1, hiResV1;
	float    loResU0, loResV0, loResU1, loResV1;
	bool32_t temporaryExists = false;
	FindTextureFilenameTemporaryWithPath(temporaryPath);
	FindPictureAndUVHiRes(index, hiResU0, hiResV0, hiResU1, hiResV1, hiResPath);
	FindPictureAndUVLoRes(index, loResU0, loResV0, loResU1, loResV1, loResPath);
	if (LHOSFile::Exists(temporaryPath) == LH_FILE_RESULT_OK)
	{
		temporaryExists = true;
	}
	LH3DCT* temporary;
	if (IsRawFile(temporaryPath) || !temporaryExists)
	{
		temporary = CreateBlankPictureFile();
	}
	else
	{
		temporary = LH3DCT::CreateFromDisk(temporaryPath);
	}
	if (temporary == NULL)
	{
		return;
	}
	LH3DCT* loRes = LH3DCT::CreateFromDisk(loResPath);
	if (loRes == NULL)
	{
		loRes = CreateBlankPictureFile();
	}
	LH3DCT* hiRes = LH3DCT::CreateFromDisk(hiResPath);
	if (hiRes == NULL)
	{
		hiRes = CreateBlankPictureFile();
	}
	if (loRes != NULL && hiRes != NULL)
	{
		RECT hiResDestination = {0, static_cast<LONG>(hiResV0 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE),
		                         SAVE_GAME_ROOM_PICTURE_FILE_SIZE,
		                         static_cast<LONG>(hiResV1 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE)};
		RECT loResDestination = {static_cast<LONG>(loResU0 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE),
		                         static_cast<LONG>(loResV0 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE),
		                         static_cast<LONG>(loResU1 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE),
		                         static_cast<LONG>(loResV1 * SAVE_GAME_ROOM_PICTURE_FILE_SIZE)};
		RECT hiResSource = {0, 0, SAVE_GAME_ROOM_PICTURE_FILE_SIZE, SAVE_GAME_ROOM_HI_RES_PICTURE_HEIGHT};
		RECT loResSource = {0, SAVE_GAME_ROOM_HI_RES_PICTURE_HEIGHT, SAVE_GAME_ROOM_LO_RES_PICTURE_WIDTH,
		                    SAVE_GAME_ROOM_HI_RES_PICTURE_HEIGHT + SAVE_GAME_ROOM_LO_RES_PICTURE_HEIGHT};
		hiRes->Surface->Blt(&hiResDestination, temporary->Surface, &hiResSource, DDBLT_WAIT, NULL);
		hiRes->SaveOnDisk(hiResPath);
		loRes->Surface->Blt(&loResDestination, temporary->Surface, &loResSource, DDBLT_WAIT, NULL);
		loRes->SaveOnDisk(loResPath);
	}
	temporary->Release();
	if (hiRes != NULL)
	{
		hiRes->Release();
	}
	if (loRes != NULL)
	{
		loRes->Release();
	}
}

void SaveGameRoom::InstantSaveGame(long slot)
{
	ScriptedScreenShot::Shot shot;
	shot.FullScreen = NULL;
	shot.Thumbnail = CITADEL_ENTRY_SCREEN_SHOT_THUMBNAIL;
	shot.Half = 0;
	FindTextureFilenameTemporaryWithPath(shot.PictureTexture);
	FindTextureFilenameTemporaryWithPath(shot.ThumbnailTexture);
	ScriptedScreenShot::Request(&shot, false, NULL, NULL);
	CurrentSlot = slot;
	double  landNumber = GGame::g_game->LandNumber;
	wchar_t slotName[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[slot]), landNumber);
	wcscpy(SaveGameName, slotName);
	char savePath[MAX_PATH];
	char path[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, savePath, static_cast<int>(slot));
	PathCreator::CreateDir(path);
	if (slot >= SAVE_GAME_ROOM_FIRST_LAND_SLOT && slot <= SAVE_GAME_ROOM_LAST_LAND_SLOT)
	{
		char landPath[MAX_PATH];
		sprintf(landPath, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, path, static_cast<int>(GGame::g_game->LandNumber));
		strcpy(path, landPath);
		PathCreator::CreateDir(path);
		CurrentSaveGame = NEW(2794) TempleSaveGame(slot + GGame::g_game->LandNumber * SAVE_GAME_ROOM_SLOTS_PER_LAND);
	}
	else
	{
		CurrentSaveGame = NEW(2798) TempleSaveGame(slot);
	}
	wcscpy(CurrentSaveGame->Name, SaveGameName);
	char currentGamePath[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(currentGamePath, path);
	CopyTemporarySavePictureToProperSavePicture(slot);
	DestroyPictureTextures();
	InitPictureTextures();
	if (HiResPictureIndex == slot)
	{
		MakeHiResPicture(slot);
	}
	CurrentSaveGame->UpdateDateAndTime();
	SaveGameInfo(path, CurrentSaveGame);
	char saveFile[MAX_PATH];
	sprintf(saveFile, SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT, path, static_cast<int>(slot));
	GameOSFile::SaveAllGame(saveFile);
	delete CurrentSaveGame;
	CurrentSaveGame = NULL;
}

static InnerCamera* GetActiveCamera()
{
	return GGame::g_game->temple->ActiveRoom->camera;
}

static InnerCamera* GetSaveGameCamera()
{
	return GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME]->camera;
}

static bool IsSaveGamePictureZoomedIn()
{
	return GetSaveGameCamera()->ZoomProgress == 1.0f && PictureRoomBase::HiResPictureShown;
}

static void SetToolTip(unsigned long text, KEYALIGN align)
{
	TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
	TempleRoom::ToolTipText = text;
	TempleRoom::ToolTipAlign = align;
}

// The save game of a slot of the room, which is the slot of its picture and buttons without the land it was saved in.
static TempleSaveGame* FindSaveGameInSlot(unsigned long slot)
{
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGameRoom::SaveGames.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot)
		{
			return node->payload;
		}
	}
	return NULL;
}

static void ShowSaveMessage()
{
	GGame::g_game->dialog_box_save_message->Show();
}

static void ConfirmWith(void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int), unsigned long help_text)
{
	GGame::RequestorBox->Callback = callback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(help_text), MSGBOXSTYLE_YES_NO, 0);
}

static void PlayScrollSound(long previous_offset, bool32_t& sound_played)
{
	if (SaveGameRoom::ScrollOffset == previous_offset)
	{
		sound_played = false;
		return;
	}
	if (sound_played)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(
		NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % SAVE_GAME_ROOM_NUM_SCROLL_SQUEAKS,
		LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	sound_played = true;
}

// The tooltip that names the slot of the highlighted picture, cut short with an ellipsis when it does not fit.
static void SetSlotNameToolTip(const TempleSaveGame* save_game)
{
	TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
	if (save_game != NULL)
	{
		wchar_t name[SAVE_GAME_ROOM_NAME_BUFFER_LENGTH];
		wcscpy(name, save_game->Name);
		if (wcslen(name) != 0)
		{
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN_TO_SLOT;
			TempleRoom::ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			wcsncpy(SaveGameRoom::ToolTipSlotName, name, SAVE_GAME_ROOM_TOOL_TIP_NAME_LENGTH);
			if (wcslen(name) >= SAVE_GAME_ROOM_TOOL_TIP_NAME_LENGTH)
			{
				for (uint32_t i = 1; i <= SAVE_GAME_ROOM_TOOL_TIP_ELLIPSIS_LENGTH; i++)
				{
					SaveGameRoom::ToolTipSlotName[SAVE_GAME_ROOM_TOOL_TIP_NAME_LENGTH - i] = L'.';
				}
			}
			return;
		}
	}
	TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
	TempleRoom::ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
}

// A button that acts on the save game of its slot is there while the picture of that slot is shown in full.
static void GetSaveGameButton(CallbackData& data, unsigned long index, unsigned long tool_tip_text)
{
	data.Material = NULL;
	data.Visible = false;
	if (FindSaveGameInSlot(index) != NULL && IsSaveGamePictureZoomedIn())
	{
		data.Visible = true;
	}
	if (data.Highlighted)
	{
		SaveGameRoom::ButtonHighlighted = true;
		SetToolTip(tool_tip_text, KEYALIGN_ANCHOR_LEFT);
	}
}

// The directory of the save game that a slot holds in the land that is being played.
static void FindLandPath(char* path, long land)
{
	char slotPath[MAX_PATH];
	strcpy(slotPath, path);
	sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, slotPath, static_cast<int>(land));
}

static void FindSaveGamePath(char* path, long slot)
{
	char savePath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, savePath, static_cast<int>(slot));
}

// Saves the game that is being played into one of the slots that hold the game of the land next to this one.
static void SaveGameIntoSlot(long slot)
{
	SaveGameRoom::CurrentSlot = slot;
	wcscpy(SaveGameRoom::SaveGameName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SaveGameRoom::SlotNames[slot]));
	SaveGameRoom::CurrentSaveGameExists = false;
	SaveGameRoom::SaveGame();
}

uint32_t SaveGameRoom::SlotNames[SAVE_GAME_ROOM_SLOT_COUNT] = {
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	HELP_TEXT_TOOLTIP_157, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_158, //
	HELP_TEXT_TOOLTIP_155, //
	HELP_TEXT_TOOLTIP_160, //
};

TempleSaveGame::TempleSaveGame(long slot)
{
	Slot = slot;
	UpdateDateAndTime();
	memset(Name, 0, sizeof(Name));
}

TempleSaveGame::~TempleSaveGame() {}

void TempleSaveGame::UpdateDateAndTime()
{
	memset(DateAndTime, 0, sizeof(DateAndTime));
	time_t now;
	time(&now);
	localtime(&now);
	wchar_t dateText[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = L"";
	wchar_t timeText[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = L"";
	char    buffer[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = "";
	int     dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, 0);
	if (!dateLength)
	{
		dateLength = GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, NULL, NULL, buffer, 0);
		if (dateLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
		{
			dateLength = GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, NULL, NULL, buffer, dateLength + 1);
			wcscpy(dateText, CHAR2WCHAR(buffer));
		}
	}
	else if (dateLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
	{
		dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, dateLength + 1);
	}
	int timeLength = GetTimeFormatW(LOCALE_USER_DEFAULT, 0, NULL, NULL, timeText, 0);
	if (!timeLength)
	{
		timeLength = GetTimeFormatA(LOCALE_USER_DEFAULT, 0, NULL, NULL, buffer, 0);
		if (timeLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
		{
			timeLength = GetTimeFormatA(LOCALE_USER_DEFAULT, 0, NULL, NULL, buffer, timeLength + 1);
			wcscpy(timeText, CHAR2WCHAR(buffer));
		}
	}
	else if (timeLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
	{
		timeLength = GetTimeFormatW(LOCALE_USER_DEFAULT, 0, NULL, NULL, timeText, timeLength + 1);
	}
	if (dateLength + timeLength < TEMPLE_SAVE_GAME_MAX_DATE_AND_TIME_LENGTH)
	{
		swprintf(DateAndTime, L"%s %s", timeText, dateText);
	}
	else
	{
		wcscpy(DateAndTime, L"");
	}
}

SaveGameRoom::SaveGameRoom() : PictureRoomBase("SaveGame Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\savegamelo.l3d"
	                                                          : "Data\\Citadel\\engine\\savegame.l3d",
	               SAVE_GAME_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-87.0f, 0.0f, -87.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamelo.l3d"
	                                                      : "data\\citadel\\engine\\savegame.l3d";
	LightsName = "data\\citadel\\engine\\savegame.glw";
	CameraName = "data\\citadel\\engine\\savegame.cam";
	DomeMeshName = "data\\citadel\\engine\\savegamedome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamefloorlo.l3d"
	                                                           : "data\\citadel\\engine\\savegamefloor.l3d";
	ExtraMeshName = NULL;
	RoomType = TEMPLE_ROOM_SAVE_GAME;
	strcpy(HelpScriptName, "CitadelSaveGameRoomHelp");
}

void SaveGameRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	PictureRoomBase::CloseEngine();
	SaveGames.DeleteAll();
	DestroyPictureTextures();
	ScrollTexture->Release();
	ScrollTexture = NULL;
	ScrollMaterial->texture = NULL;
	ScrollMaterial = NULL;
	PictureTexture->Release();
	PictureTexture = NULL;
	PictureMaterial->texture = NULL;
	PictureMaterial = NULL;
}

void SaveGameRoom::InitEngine()
{
	LHReleasedOSFile file;
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	char  searchPath[MAX_PATH];
	char  savePath[MAX_PATH];
	LHDir dir;
	char  path[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(searchPath, "%s\\*.*", savePath);
	LH_FILE_RESULT result = file.DirFindFirst(searchPath, &dir, FILE_ATTRIBUTE_DIRECTORY);
	CurrentSaveGameExists = false;
	CurrentSaveGame = NULL;
	while (result == LH_FILE_RESULT_OK)
	{
		if (strcmp(dir.name, ".") && strcmp(dir.name, ".."))
		{
			sprintf(path, "%s\\%s", savePath, dir.name);
			TempleSaveGame* saveGame = NEW(288) TempleSaveGame(0);
			if (!strcmp(dir.name, "15") || !strcmp(dir.name, "16") || !strcmp(dir.name, "17"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber);
			}
			if (GGame::g_game->LandNumber > 1 && !strcmp(dir.name, "14"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber - 1);
			}
			if (GGame::g_game->LandNumber < GAME_NUM_CAMPAIGN_LANDS - 1 && GGame::g_game->LandNumber > 0 &&
			    !strcmp(dir.name, "18"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber + 1);
			}
			if (!LoadGameInfo(path, saveGame, atoi(dir.name)))
			{
				delete saveGame;
			}
			else
			{
				SaveGames.AddToEnd(saveGame);
			}
		}
		result = file.DirFindNext(&dir);
	}
	file.DirFindEnd(&dir);
	ScrollTexture = LH3DTexture::Create("Data\\Textures\\ChallengeScroll.raw",
	                                    LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	ScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollTexture);
	PictureTexture = LH3DTexture::Create("Data\\Textures\\PictureTexture.raw",
	                                     LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	PictureMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, PictureTexture);
	PictureMaterial->AlphaReference = SAVE_GAME_ROOM_PICTURE_ALPHA_REFERENCE;
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_Scroll_Savegame", submeshNames->Names[submeshIndex].Name))
		{
			ScrollSubMesh = &submeshNames->Names[submeshIndex];
			break;
		}
	}
	MakeScrollText(false);
}

void SaveGameRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	ButtonHighlighted = false;
	PictureHighlighted = false;
#ifdef VERSION_BW1W130
	CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_DEFAULT;
#endif
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_SAVE_GAME && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
#ifdef VERSION_BW1W130
		CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_INTERACT;
#endif
	}
}

void SaveGameRoom::Draw()
{
	PictureRoomBase::Draw();
	if (camera->ZoomProgress != 0.0f && HiResPictureShown)
	{
		LH3DColor yellow;
		LH3DColor black;
		yellow.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0xff, 0xff, 0x00);
		black.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0x00, 0x00, 0x00);
		wchar_t text[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
		memset(text, 0, sizeof(text));
		TempleSaveGame* saveGame = NULL;
		uint32_t        textWidth;
		uint32_t        y;
		for (uint32_t i = 0; i < SaveGames.count; i++)
		{
			TempleSaveGame* current = SaveGames.GetAtPosition(i);
			if (current->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == HiResPictureIndex)
			{
				saveGame = current;
			}
		}
		if (saveGame != NULL)
		{
			wchar_t dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			wchar_t name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			memset(dateAndTime, 0, sizeof(dateAndTime));
			memset(name, 0, sizeof(name));
			memset(text, 0, sizeof(text));
			wcscpy(dateAndTime, saveGame->DateAndTime);
			wcscpy(name, saveGame->Name);
			swprintf(text, L"%s", dateAndTime);
			textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
			uint32_t x = (LHSys::GetScreen().Width() - textWidth) / 2;
			ScrollFont->DrawTextRaw(text, wcslen(text), x, SAVE_GAME_ROOM_TEXT_TOP, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &black, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			ScrollFont->DrawTextRaw(text, wcslen(text), x + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                        SAVE_GAME_ROOM_TEXT_TOP + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &yellow, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			swprintf(text, L"%s", name);
			textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
			y = GetScrollTextSize() + SAVE_GAME_ROOM_TEXT_TOP;
			ScrollFont->DrawTextA(text, LHSys::GetScreen().Width() / 4, 0.0f, y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      LHSys::GetScreen().Width() / 4 * 3, LHSys::GetScreen().Height(),
			                      LHSys::GetScreen().Height(), y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(), &black, true, true, false);
			ScrollFont->DrawTextA(text, LHSys::GetScreen().Width() / 4, 0.0f, y, LHSys::GetScreen().Width() / 4 * 3,
			                      LHSys::GetScreen().Height(), LHSys::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z,
			                      GetScrollTextSize(), &yellow, true, true, false);
		}
#ifdef VERSION_BW1WCI
		else if (HiResPictureIndex >= SAVE_GAME_ROOM_VORTEX_SLOT)
#else
		else if (HiResPictureIndex > SAVE_GAME_ROOM_LAST_NORMAL_SLOT)
#endif
		{
			wchar_t slotName[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			float   landNumber = GGame::g_game->LandNumber;
			UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[HiResPictureIndex]),
			                landNumber);
			textWidth = ScrollFont->GetStringWidth(slotName, wcslen(slotName), GetScrollTextSize());
			y = GetScrollTextSize() + SAVE_GAME_ROOM_TEXT_TOP;
			ScrollFont->DrawTextA(slotName, LHSys::GetScreen().Width() / 4, 0.0f, y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      LHSys::GetScreen().Width() / 4 * 3, LHSys::GetScreen().Height(),
			                      LHSys::GetScreen().Height(), y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(), &black, true, true, false);
			ScrollFont->DrawTextA(slotName, LHSys::GetScreen().Width() / 4, 0.0f, y, LHSys::GetScreen().Width() / 4 * 3,
			                      LHSys::GetScreen().Height(), LHSys::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z,
			                      GetScrollTextSize(), &yellow, true, true, false);
		}
	}
	SaveGameRoom* room = static_cast<SaveGameRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME));
	if (!ShowScrollText)
	{
		if (room->camera->ZoomProgress > SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			ShowScrollText = true;
		}
		return;
	}
	MakeScrollText(true);
	if (room->camera->ZoomProgress <= SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
	{
		ShowScrollText = false;
		MakeScrollText(false);
	}
}

// BW1W120 007908f0 BW1M119 014dae80
void SaveGameRoom::Update()
{
	PictureRoomBase::Update();
}

// BW1W120 00790900 BW1M119 014dae00
void SaveGameRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
}

// BW1W120 00790920 BW1M119 014dada0
void SaveGameRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	PictureRoomBase::UpdateKeyboard(key, modifiers);
}

// BW1W120 00790b30 BW1M119 014daa00
void SaveGameRoom::SaveGamePictureSet(CallbackData& data, unsigned long index)
{
	if (SetupBox::GetCurrentActiveBox() != NULL)
	{
		return;
	}
	if (GetActiveCamera()->ZoomProgress == 1.0f && HiResPictureShown)
	{
		if (HasPictureIndexGotAChallenge(index))
		{
			SaveGameLoadButtonSet(data, index);
		}
		else if (index <= SAVE_GAME_ROOM_LAST_NORMAL_SLOT && !GGame::g_game->GameOverStarted)
		{
			SaveGameSaveButtonSet(data, index);
		}
		return;
	}
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, 0.0f, 0.0f, SAVE_GAME_ROOM_PICTURE_CAMERA_ROLL);
	HiResPictureIndex = index;
	HiResPictureShown = true;
	MakeHiResPicture(index);
}

// BW1W120 00790c00 BW1M119 014da500
void SaveGameRoom::SaveGamePictureGet(CallbackData& data, unsigned long index)
{
	data.Visible = SUB_MESH_DRAW_TYPE_UV_REMAP;
	data.Material = PictureMaterial;
	if (GGame::g_game->MyPlayer()->GetAlignmentValue() < 0.0f)
	{
		data.V0 = 0.0f;
		data.U0 = 0.0f;
		data.U1 = 0.5f;
		data.V1 = 1.0f;
	}
	else
	{
		data.U0 = 0.5f;
		data.V0 = 0.0f;
		data.V1 = 1.0f;
		data.U1 = 1.0f;
	}
	TempleSaveGame* saveGame = NULL;
	if (GGame::g_game->temple->rooms[TEMPLE_ROOM_SAVE_GAME] == GGame::g_game->temple->ActiveRoom)
	{
		saveGame = FindSaveGameInSlot(index);
		if (saveGame != NULL)
		{
			data.Material = FindPictureAndUV(index, data.U0, data.V0, data.U1, data.V1);
			data.Visible = SUB_MESH_DRAW_TYPE_UV_REMAP;
		}
	}
	if (data.Visible == SUB_MESH_DRAW_TYPE_HIDDEN)
	{
		return;
	}
	InnerCamera* camera = GetActiveCamera();
	if (data.Highlighted && (camera->ZoomProgress == 0.0f || (camera->ZoomProgress == 1.0f && !HiResPictureShown)))
	{
		SetSlotNameToolTip(saveGame);
		PictureHighlighted = true;
		return;
	}
	if (data.Highlighted && camera->ZoomProgress == 1.0f && HiResPictureIndex == index && !ButtonHighlighted)
	{
		if (HasPictureIndexGotAChallenge(index))
		{
			SetToolTip(HELP_TEXT_TOOLTIP_43, KEYALIGN_ANCHOR_LEFT);
		}
		else if (index <= SAVE_GAME_ROOM_LAST_NORMAL_SLOT && !GGame::g_game->GameOverStarted)
		{
			SetToolTip(HELP_TEXT_TOOLTIP_42, KEYALIGN_ANCHOR_LEFT);
		}
	}
	else if (camera->ZoomProgress == 1.0f && HiResPictureIndex == index && !data.Highlighted && !ButtonHighlighted &&
	         HiResPictureShown)
	{
		SetToolTip(HELP_TEXT_TOOLTIP_ZOOM_OUT, KEYALIGN_ANCHOR_LEFT);
	}
}

// BW1W120 00790f80 BW1M119 014da3a0
void SaveGameRoom::SaveGameSaveButtonSet(CallbackData& data, unsigned long index)
{
	if (SetupBox::GetCurrentActiveBox() != NULL)
	{
		return;
	}
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	CurrentSlot = index;
	CurrentSaveGameExists = false;
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGames.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == index)
		{
			CurrentSaveGameExists = true;
			ComfirmForSaveGame();
			CurrentSaveGame = node->payload;
		}
	}
	if (!CurrentSaveGameExists)
	{
		ShowSaveMessage();
	}
}

// BW1W120 00791050 BW1M119 014da270
void SaveGameRoom::SaveGameSaveButtonGet(CallbackData& data, unsigned long index)
{
	if (GGame::g_game->GameOverStarted || index > SAVE_GAME_ROOM_LAST_NORMAL_SLOT)
	{
		data.Visible = false;
		return;
	}
	data.Visible = CurrentRoom == TEMPLE_ROOM_COUNT && IsSaveGamePictureZoomedIn();
	if (data.Highlighted)
	{
		ButtonHighlighted = true;
		SetToolTip(HELP_TEXT_TOOLTIP_42, KEYALIGN_ANCHOR_LEFT);
	}
}

// BW1W120 00791100 BW1M119 014da160
void SaveGameRoom::SaveGameLoadButtonSet(CallbackData& data, unsigned long index)
{
	if (SetupBox::GetCurrentActiveBox() != NULL)
	{
		return;
	}
	CurrentSlot = index;
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGames.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == index)
		{
			ComfirmForLoadGame();
		}
	}
}

// BW1W120 00791190 BW1M119 014da000
void SaveGameRoom::SaveGameLoadButtonGet(CallbackData& data, unsigned long index)
{
	GetSaveGameButton(data, index, HELP_TEXT_TOOLTIP_43);
}

// BW1W120 00791280 BW1M119 014d9df0
void SaveGameRoom::SaveGameDeleteButtonGet(CallbackData& data, unsigned long index)
{
	GetSaveGameButton(data, index, HELP_TEXT_TOOLTIP_44);
}

// BW1W120 00791f90 BW1M119 014d4ff0
void SaveGameRoom::SaveGameScrollGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = ScrollOffset;
		ScrollOffset -= data.ScrollAmount;
		ScrollOffset = FindProperTextOffset(ScrollNumLines, ScrollOffset);
		if (!ShowScrollText)
		{
			MakeScrollText(false);
		}
		PlayScrollSound(previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = ScrollMaterial;
	InnerCamera* camera = GetSaveGameCamera();
	if (data.Highlighted)
	{
		if (camera->ZoomProgress == 1.0f && !HiResPictureShown)
		{
			SetToolTip(HELP_TEXT_TOOLTIP_SCROLL, static_cast<KEYALIGN>(SAVE_GAME_ROOM_SCROLL_ARROW_ALIGN));
		}
		else if (camera->ZoomProgress == 0.0f)
		{
			SetToolTip(HELP_TEXT_TOOLTIP_114, KEYALIGN_ANCHOR_LEFT);
		}
	}
	else if (camera->State == INNER_CAMERA_STATE_FOCUSED && camera->ZoomProgress == 1.0f && !HiResPictureShown &&
	         !PictureHighlighted)
	{
		SetToolTip(HELP_TEXT_TOOLTIP_ZOOM_OUT, KEYALIGN_ANCHOR_LEFT);
	}
}

// BW1W120 00792110 BW1M119 014d4d30
void SaveGameRoom::MakeScrollText(bool32_t use_scroll_submesh)
{
	ClearText(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_SAVEGAME_TITLE, 0);
	AddNewLine(ScrollText);
	time_t now;
	time(&now);
	uint32_t seconds = static_cast<uint32_t>(PlayerProfile::Profile.timestarted - GGame::g_game->GameStartTime + now);
	wchar_t  text[SAVE_GAME_ROOM_NAME_BUFFER_LENGTH * 2];
	UNICODE_sprintf(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_136),
	                seconds / SAVE_GAME_ROOM_SECONDS_PER_HOUR,
	                seconds / SAVE_GAME_ROOM_SECONDS_PER_MINUTE % SAVE_GAME_ROOM_MINUTES_PER_HOUR,
	                seconds % SAVE_GAME_ROOM_SECONDS_PER_MINUTE);
	AddRawText(ScrollText, text);
	UNICODE_sprintf(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_119),
	                PlayerProfile::Profile.numberofsaves);
	AddRawText(ScrollText, text);
	UNICODE_sprintf(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_84),
	                PlayerProfile::Profile.numberofloads);
	AddRawText(ScrollText, text);
	AddNewLine(ScrollText);
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
		wchar_t         dateAndTime[SAVE_GAME_ROOM_NAME_BUFFER_LENGTH];
		wchar_t         name[SAVE_GAME_ROOM_NAME_BUFFER_LENGTH];
		wcscpy(dateAndTime, saveGame->DateAndTime);
		wcscpy(name, saveGame->Name);
		AddRawText(ScrollText, dateAndTime);
		if (wcslen(name) == 0)
		{
			AddText(ScrollText, HELP_TEXT_NONAME_SAVED_GAME_01, 0);
		}
		else
		{
			AddRawText(ScrollText, name);
		}
		AddNewLine(ScrollText);
	}
	EndText(ScrollText);
	ScrollNumLines = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset,
	                                        use_scroll_submesh ? ScrollSubMesh : NULL);
	LH3DTexture* texture = ScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

// The save game files themselves are only written on request, so all that is needed here is the directory.
// BW1W120 007923a0 BW1M119 014d4ca0
bool32_t SaveGameRoom::CreateSaveGameFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

// BW1W120 00792b70 BW1M119 014d4150
void SaveGameRoom::ComfirmForLoadGame()
{
	ConfirmWith(LoadGameCallback, HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_LOADREQUEST);
}

// BW1W120 00792bd0 BW1M119 014d40b0
void SaveGameRoom::ComfirmForSaveGame()
{
	ConfirmWith(SaveGameCallback, HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEREQUEST);
}

// BW1W120 00792c30 BW1M119 014d4010
void SaveGameRoom::ComfirmForDeleteGame()
{
	ConfirmWith(DeleteGameCallback, HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_DELETEREQUEST);
}

// BW1W120 00792ca0 BW1M119 014d3b80
void SaveGameRoom::SaveGame()
{
	bool32_t created = false;
	char     path[MAX_PATH];
	FindSaveGamePath(path, CurrentSlot);
	if (CurrentSaveGameExists == true)
	{
		if (CurrentSlot >= SAVE_GAME_ROOM_FIRST_LAND_SLOT && CurrentSlot <= SAVE_GAME_ROOM_LAST_LAND_SLOT)
		{
			FindLandPath(path, GGame::g_game->LandNumber);
		}
		PathCreator::CheckPathExists(path);
	}
	else
	{
		PathCreator::CreateDir(path);
		if (CurrentSlot >= SAVE_GAME_ROOM_FIRST_LAND_SLOT && CurrentSlot <= SAVE_GAME_ROOM_LAST_LAND_SLOT)
		{
			FindLandPath(path, GGame::g_game->LandNumber);
			PathCreator::CreateDir(path);
		}
		CurrentSaveGame = NEW(2695) TempleSaveGame(CurrentSlot);
		if (CurrentSaveGame != NULL)
		{
			SaveGames.AddToEnd(CurrentSaveGame);
			created = true;
		}
	}
	wcscpy(CurrentSaveGame->Name, SaveGameName);
	char currentGamePath[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(currentGamePath, path);
	CopyTemporarySavePictureToProperSavePicture(CurrentSlot);
	DestroyPictureTextures();
	InitPictureTextures();
	if (HiResPictureIndex == CurrentSlot)
	{
		MakeHiResPicture(CurrentSlot);
	}
	CurrentSaveGame->UpdateDateAndTime();
	SaveGameInfo(path, CurrentSaveGame);
	char saveFile[MAX_PATH];
	sprintf(saveFile, SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT, path, static_cast<int>(CurrentSlot));
	GameOSFile::SaveAllGame(saveFile);
	if (!GameOSFile::WriteEnabled)
	{
		SaveGames.Remove(CurrentSaveGame);
		delete CurrentSaveGame;
		CurrentSaveGame = NULL;
		return;
	}
	PlayerProfile::Profile.numberofsaves++;
	MakeScrollText(false);
	if (created && GGame::g_game->temple->HelpSuppressed == 0)
	{
		Temple::StartTempleScript(SAVE_GAME_ROOM_LOAD_HELP_SCRIPT);
	}
}

// BW1W120 00793230 BW1M119 014d3710
void SaveGameRoom::LoadGame()
{
	char path[MAX_PATH];
	FindSaveGamePath(path, CurrentSlot);
	if (CurrentSlot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && CurrentSlot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
	{
		FindLandPath(path, GGame::g_game->LandNumber);
	}
	if (CurrentSlot == SAVE_GAME_ROOM_VORTEX_SLOT)
	{
		FindLandPath(path, GGame::g_game->LandNumber - 1);
	}
	else if (CurrentSlot == SAVE_GAME_ROOM_LAST_LAND_SLOT)
	{
		FindLandPath(path, GGame::g_game->LandNumber + 1);
	}
	PathCreator::CheckPathExists(path);
	char currentGamePath[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(path, currentGamePath);
	PlayerProfile::Profile.numberofloads++;
	MakeScrollText(false);
	sprintf(GGame::LoadGameFilename, SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT, path, static_cast<int>(CurrentSlot));
	GGame::g_game->GameMode = GAME_MODE_LOAD_GAME;
}

// BW1W120 00793380 BW1M119 014d3580
void SaveGameRoom::InstantLoadGame(long slot)
{
	CurrentSlot = slot;
	char savePath[MAX_PATH];
	char path[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, savePath, static_cast<int>(slot));
	char slotPath[MAX_PATH];
	strcpy(slotPath, path);
	if (slot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && slot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
	{
		sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, slotPath, static_cast<int>(GGame::g_game->LandNumber));
	}
	if (slot == SAVE_GAME_ROOM_VORTEX_SLOT)
	{
		sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, slotPath, static_cast<int>(GGame::g_game->LandNumber) - 1);
	}
	else if (slot == SAVE_GAME_ROOM_LAST_LAND_SLOT)
	{
		sprintf(path, SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT, slotPath, static_cast<int>(GGame::g_game->LandNumber) + 1);
	}
	PathCreator::CheckPathExists(path);
	char currentGamePath[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(path, currentGamePath);
	sprintf(GGame::LoadGameFilename, SAVE_GAME_ROOM_SAVE_GAME_FILE_FORMAT, path, static_cast<int>(CurrentSlot));
	if (LHOSFile::Exists(GGame::LoadGameFilename) == LH_FILE_RESULT_OK)
	{
		GGame::g_game->GameMode = GAME_MODE_LOAD_GAME;
	}
}

// BW1W120 007934c0 BW1M119 014d3210
void SaveGameRoom::DeleteGame()
{
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
		long            slot = saveGame->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND;
		if (slot != CurrentSlot)
		{
			continue;
		}
		char path[MAX_PATH];
		FindSaveGamePath(path, slot);
		if (slot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && slot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
		{
			FindLandPath(path, GGame::g_game->LandNumber);
		}
		if (slot == SAVE_GAME_ROOM_VORTEX_SLOT)
		{
			if (GGame::g_game->LandNumber > 1)
			{
				FindLandPath(path, GGame::g_game->LandNumber - 1);
			}
		}
		else if (slot == SAVE_GAME_ROOM_LAST_LAND_SLOT)
		{
			if (GGame::g_game->LandNumber <= SAVE_GAME_ROOM_LAST_LAND_NUMBER && GGame::g_game->LandNumber > 0)
			{
				FindLandPath(path, GGame::g_game->LandNumber + 1);
			}
		}
		PathCreator::DeleteDir(path);
		SaveGames.Remove(saveGame);
		delete saveGame;
	}
	MakeScrollText(false);
}

// BW1W120 00793680 BW1M119 014d3150
void __stdcall SaveGameRoom::SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message != SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		return;
	}
	if (data1 == SETUP_MESSAGE_BOX_ID_YES)
	{
		DialogBoxBase::RestoreSetupBox();
		ShowSaveMessage();
	}
	else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
	{
		DialogBoxBase::RestoreSetupBox();
	}
}

// BW1W120 007936b0 BW1M119 014d3000
void __stdcall SaveGameRoom::LoadGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message != SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		return;
	}
	if (data1 == SETUP_MESSAGE_BOX_ID_YES)
	{
		DialogBoxBase::RestoreSetupBox();
		if (CurrentSlot == SAVE_GAME_ROOM_VORTEX_SLOT)
		{
			SaveGameIntoSlot(SAVE_GAME_ROOM_LAST_LAND_SLOT);
			CurrentSlot = SAVE_GAME_ROOM_VORTEX_SLOT;
		}
		else if (CurrentSlot == SAVE_GAME_ROOM_LAST_LAND_SLOT)
		{
			SaveGameIntoSlot(SAVE_GAME_ROOM_VORTEX_SLOT);
			CurrentSlot = SAVE_GAME_ROOM_LAST_LAND_SLOT;
		}
		LoadGame();
	}
	else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
	{
		DialogBoxBase::RestoreSetupBox();
	}
}

// BW1W120 007937b0 BW1M119 014d2f60
void __stdcall SaveGameRoom::DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message != SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		return;
	}
	if (data1 == SETUP_MESSAGE_BOX_ID_YES)
	{
		DialogBoxBase::RestoreSetupBox();
		DeleteGame();
	}
	else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
	{
		DialogBoxBase::RestoreSetupBox();
	}
}

// BW1W120 007937e0 BW1M119 014d2ec0
bool32_t SaveGameRoom::IsAvailable()
{
	if (CurrentRoom == TEMPLE_ROOM_SAVE_GAME)
	{
		return true;
	}
	return !GGame::g_game->IsMultiplayerGame() && WorldRoom::RoomsAvailable;
}

// BW1W120 007938e0 BW1M119 014d2a50
void SaveGameRoom::OnEnterRoom()
{
	TempleRoom::OnEnterRoom();
	DestroyPictureTextures();
	InitPictureTextures();
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	HiResPictureShown = false;
}

// BW1W120 00793910 BW1M119 014d2950
bool32_t SaveGameRoom::HasPictureIndexGotAChallenge(unsigned long index)
{
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGames.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Slot == index)
		{
			return true;
		}
	}
	return false;
}
