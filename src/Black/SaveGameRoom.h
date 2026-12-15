#ifndef BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H
#define BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <re_common.h>                          /* For bool32_t */

#include "PictureRoom.h" /* For struct PictureRoomBase */

// Forward Declares

struct SetupBox;
struct SetupControl;
struct SubmeshName;

enum SAVE_GAME_ROOM_SLOT
{
	SAVE_GAME_ROOM_LAST_NORMAL_SLOT = 13,
	SAVE_GAME_ROOM_VORTEX_SLOT = 14,
	SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT = 15,
	SAVE_GAME_ROOM_LAST_CIRCLE_SLOT = 17,
	SAVE_GAME_ROOM_INSTANT_SAVE_SLOT = 19,
	SAVE_GAME_ROOM_AUTO_SAVE_SLOT = 20,
	SAVE_GAME_ROOM_SLOT_COUNT = 21,
};

#define SAVE_GAME_ROOM_SLOTS_PER_LAND 100

#define SAVE_GAME_ROOM_CIRCLE_SLOT_COUNT (SAVE_GAME_ROOM_LAST_CIRCLE_SLOT - SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1)

#define SAVE_GAME_ROOM_CONTROL_COUNT 85

#define SAVE_GAME_ROOM_SCROLL_TEXT_LENGTH 0x2000

#define SAVE_GAME_ROOM_PICTURE_ALPHA_REFERENCE 0xfa

#define SAVE_GAME_ROOM_TEXT_TOP           10
#define SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET 2
#define SAVE_GAME_ROOM_TEXT_Z             10.0f
#define SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM   4096.0f

#define SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD 0.5

#define TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH       0x40
#define TEMPLE_SAVE_GAME_MAX_DATE_AND_TIME_LENGTH 62

class TempleSaveGame
{
public:
	wchar_t  Name[0x80];
	uint32_t Slot;
	wchar_t  DateAndTime[0x80];

	// Constructors

	// BW1W120 0078f730 BW1M119 inlined
	TempleSaveGame(long slot);
	// BW1W120 0078f760 BW1M119 014dc290
	~TempleSaveGame();

	// Non-virtual methods

	// BW1W120 0078f770 BW1M119 014dbf60
	void UpdateDateAndTime();
};

static_assert(sizeof(TempleSaveGame) == 0x204, "Data type is of wrong size");

class SaveGameRoom : public PictureRoomBase
{
public:
	// BW1W120 00e05fc0
	static long CurrentSlot;
	// BW1W120 00e05fc4
	static TempleSaveGame* CurrentSaveGame;
	// BW1W120 00e05fcc
	static SubmeshName* ScrollSubMesh;
	// BW1W120 00e05ef4
	static wchar_t ToolTipSlotName[];
	// BW1W120 00e05f28
	static wchar_t SaveGameName[0x40];

	// BW1W120 00e05f18
	static LHLinkedList<TempleSaveGame*> SaveGames;
	// BW1W120 00e05fac
	static LH3DTexture* ScrollTexture;
	// BW1W120 00e05fb0
	static LH3DMaterial* ScrollMaterial;
	// BW1W120 00e05fbc
	static bool32_t CurrentSaveGameExists;
	// BW1W120 00e05fc8
	static bool32_t ButtonHighlighted;
	// BW1W120 00e05fd0
	static bool32_t ShowScrollText;
	// BW1W120 00e05fd4
	static bool32_t PictureHighlighted;
	// BW1W120 00e01ef4
	static wchar_t ScrollText[SAVE_GAME_ROOM_SCROLL_TEXT_LENGTH];
	// BW1W120 00e05fd8
	static LH3DTexture* PictureTexture;
	// BW1W120 00e05fdc
	static LH3DMaterial* PictureMaterial;
	// BW1W120 00e05fb4
	static long ScrollOffset;
	// BW1W120 00e05fb8
	static unsigned long ScrollNumLines;

	// BW1W120 00c2864c
	static uint32_t SlotNames[SAVE_GAME_ROOM_SLOT_COUNT];
	// BW1W120 00c28968
	static bool32_t (*ControlSetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28abc
	static bool32_t (*ControlGetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28c10
	static ControlDescriptionData Controls[SAVE_GAME_ROOM_CONTROL_COUNT];

	// Static methods

	// BW1W120 00792fb0 BW1M119 014d38b0
	static void InstantSaveGame(long slot);
	// BW1W120 00793380 BW1M119 014d3580
	static void InstantLoadGame(long slot);
	// BW1W120 00792ca0 BW1M119 014d3b80
	static void SaveGame();

	// BW1W120 00792110 BW1M119 014d4d30
	static void MakeScrollText(bool32_t use_scroll_submesh);
	// BW1W120 007923a0 BW1M119 014d4ca0
	static bool32_t CreateSaveGameFiles(char* path);
	// BW1W120 007928d0 BW1M119 014d4550
	static void DestroyPictureTextures();
	// BW1W120 00792a20 BW1M119 014d41f0
	static bool32_t LoadGameInfo(char* path, TempleSaveGame* save_game, long slot);
	// BW1W120 00790ae0 BW1M119 014dab40
	static void FindTextureFilenameTemporaryWithPath(char* path);
	// BW1W120 007923d0 BW1M119 014d4970
	static void CopyTemporarySavePictureToProperSavePicture(unsigned long index);
	// BW1W120 00792910 BW1M119 014d43c0
	static bool32_t SaveGameInfo(char* path, TempleSaveGame* save_game);
	// BW1W120 007926b0 BW1M119 014d47e0
	static void MakeHiResPicture(unsigned long index);
	// BW1W120 00792850 BW1M119 014d4620
	static void InitPictureTextures();
	// BW1W120 00792700 BW1M119 014d46f0
	static void FindPictureAndUVLoRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 00792650 BW1M119 014d4890
	static void FindPictureAndUVHiRes(unsigned long index, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 007909a0 BW1M119 inlined
	static void FindTextureFilenameTemporary(char* name);
	// BW1W120 00790a80 BW1M119 014dac00
	static void FindTextureFilenameLoResWithPath(char* path, unsigned long index);
	// BW1W120 00790980 BW1M119 inlined
	static void FindTextureFilenameLoRes(char* name, unsigned long index);
	// BW1W120 007909c0 BW1M119 014dacd0
	static void FindTextureFilenameHiResWithPath(char* path, unsigned long index);
	// BW1W120 00790940 BW1M119 inlined
	static void FindTextureFilenameHiRes(char* name, unsigned long index);

	// BW1W120 00790b30 BW1M119 014daa00
	static void SaveGamePictureSet(CallbackData& data, unsigned long index);
	// BW1W120 00790c00 BW1M119 014da500
	static void SaveGamePictureGet(CallbackData& data, unsigned long index);
	// BW1W120 00790f80 BW1M119 014da3a0
	static void SaveGameSaveButtonSet(CallbackData& data, unsigned long index);
	// BW1W120 00791050 BW1M119 014da270
	static void SaveGameSaveButtonGet(CallbackData& data, unsigned long index);
	// BW1W120 00791100 BW1M119 014da160
	static void SaveGameLoadButtonSet(CallbackData& data, unsigned long index);
	// BW1W120 00791190 BW1M119 014da000
	static void SaveGameLoadButtonGet(CallbackData& data, unsigned long index);
	// BW1W120 00791260 BW1M119 014d9f60
	static void SaveGameDeleteButtonSet(CallbackData& data, unsigned long index);
	// BW1W120 00791280 BW1M119 014d9df0
	static void SaveGameDeleteButtonGet(CallbackData& data, unsigned long index);
	// BW1W120 00791f30 BW1M119 014d5260
	static void SaveGameScrollSet(CallbackData& data);
	// BW1W120 00791f90 BW1M119 014d4ff0
	static void SaveGameScrollGet(CallbackData& data);
	// BW1W120 00792c30 BW1M119 014d4010
	static void ComfirmForDeleteGame();
	// BW1W120 00792b70 BW1M119 014d4150
	static void ComfirmForLoadGame();
	// BW1W120 00792bd0 BW1M119 014d40b0
	static void ComfirmForSaveGame();
	// BW1W120 00793230 BW1M119 014d3710
	static void LoadGame();
	// BW1W120 007934c0 BW1M119 014d3210
	static void DeleteGame();
	// BW1W120 00793910 BW1M119 014d2950
	static bool32_t HasPictureIndexGotAChallenge(unsigned long index);
	// BW1W120 00792780 BW1M119 inlined
	static LH3DMaterial* FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1);
	// BW1W120 00793680 BW1M119 014d3150
	static void __stdcall SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007936b0 BW1M119 014d3000
	static void __stdcall LoadGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007937b0 BW1M119 014d2f60
	static void __stdcall DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);

	// Override methods

	// BW1W120 007937e0 BW1M119 014d2ec0
	virtual bool32_t IsAvailable();
	// BW1W120 007938e0 BW1M119 014d2a50
	virtual void OnEnterRoom();
	// BW1W120 007908f0 BW1M119 014dae80
	virtual void Update();
	// BW1W120 00790900 BW1M119 014dae00
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00790920 BW1M119 014dada0
	virtual void UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0078fb00 BW1M119 014dbc00
	virtual void CloseEngine();
	// BW1W120 0078fd10 BW1M119 014db770
	virtual void InitEngine();
	// BW1W120 007901e0 BW1M119 014db6d0
	virtual void PreToolTipProcess();
	// BW1W120 00790240 BW1M119 014daed0
	virtual void Draw();

	// Constructors

	// BW1W120 0078f960 BW1M119 014dbe00
	SaveGameRoom();

	// Non-virtual methods

	// BW1W120 00793860 BW1M119 014d2ad0
	void Clear();
};

#endif /* BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H */
