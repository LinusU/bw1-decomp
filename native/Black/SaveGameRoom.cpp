// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/SaveGameRoom.h>

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DCT.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>

#include <Black/ChallengeRoom.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/HelpText.h>
#include <Black/PathCreator.h>
#include <Black/Temple.h>
#include <Black/alexmfc.h>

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
#define SAVE_GAME_ROOM_SLOT_DIRECTORY_FORMAT    "%s\\%i"
#define SAVE_GAME_ROOM_FIRST_LAND_SLOT          SAVE_GAME_ROOM_VORTEX_SLOT
#define SAVE_GAME_ROOM_LAST_LAND_SLOT           18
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
template <int Index> static bool32_t PictureSet(CallbackData& data)
{
	SaveGameRoom::SaveGamePictureSet(data, Index);
	return true;
}

template <int Index> static bool32_t PictureGet(CallbackData& data)
{
	SaveGameRoom::SaveGamePictureGet(data, Index);
	return true;
}

template <int Index> static bool32_t SaveButtonSet(CallbackData& data)
{
	SaveGameRoom::SaveGameSaveButtonSet(data, Index);
	return true;
}

template <int Index> static bool32_t SaveButtonGet(CallbackData& data)
{
	SaveGameRoom::SaveGameSaveButtonGet(data, Index);
	return true;
}

template <int Index> static bool32_t LoadButtonSet(CallbackData& data)
{
	SaveGameRoom::SaveGameLoadButtonSet(data, Index);
	return true;
}

template <int Index> static bool32_t LoadButtonGet(CallbackData& data)
{
	SaveGameRoom::SaveGameLoadButtonGet(data, Index);
	return true;
}

template <int Index> static bool32_t DeleteButtonSet(CallbackData& data)
{
	SaveGameRoom::SaveGameDeleteButtonSet(data, Index);
	return true;
}

template <int Index> static bool32_t DeleteButtonGet(CallbackData& data)
{
	SaveGameRoom::SaveGameDeleteButtonGet(data, Index);
	return true;
}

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
	Handler<0>, Handler<1>, Handler<2>, Handler<3>, Handler<4>, Handler<5>, Handler<6>, Handler<7>, Handler<8>,        \
		Handler<9>, Handler<10>, Handler<11>, Handler<12>, Handler<13>, Handler<14>, Handler<15>, Handler<16>,         \
		Handler<17>, Handler<18>, Handler<19>, Handler<20>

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

void SaveGameRoom::FindPictureAndUVLoRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path)
{
	const uint32_t picture = index % SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE;
	u0 = (picture % SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS);
	v0 = (picture / SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(SAVE_GAME_ROOM_LO_RES_PICTURE_ROWS);
	u1 = u0 + 1.0f / SAVE_GAME_ROOM_LO_RES_PICTURE_COLUMNS;
	v1 = v0 + 1.0f / SAVE_GAME_ROOM_LO_RES_PICTURE_ROWS;
	FindTextureFilenameLoResWithPath(path, index / SAVE_GAME_ROOM_LO_RES_PICTURES_PER_FILE);
}

void SaveGameRoom::FindPictureAndUVHiRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path)
{
	u0 = 0.0f;
	v0 =
		(index % SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE) / static_cast<float>(SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE);
	u1 = u0 + 1.0f;
	v1 = v0 + 1.0f / SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE;
	FindTextureFilenameHiResWithPath(path, index / SAVE_GAME_ROOM_HI_RES_PICTURES_PER_FILE);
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
