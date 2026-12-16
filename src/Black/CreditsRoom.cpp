#include "CreditsRoom.h"

#include <string.h> /* For memset, strcpy */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */

#include "ColourConstants.h" /* For White */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "GameTimeConstants.h"
#include "WorldRoomCamera.h" /* For enum WORLD_ROOM_DOOR */

#define CREDITS_ROOM_TEXT_SIZE      0x2000
#define CREDITS_ROOM_SCROLL_COUNT   7
#define CREDITS_ROOM_SCROLL_FLAGS   9
#define CREDITS_ROOM_DYK_CATEGORIES 5

// The statics of the original's Credits Room that the source does not otherwise define. Each scroll has its text and
// the texture it is drawn to; the Did You Know ones keep their list of seen script ids (declared in the header)
// between the two.
// BW1W120 00de1a04
wchar_t CreditsRoomReservedText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00de5a04 and 00de5a08
LH3DTexture* CreditsRoomHistoryTexture;
wchar_t      CreditsRoomHistoryText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00de9a08 and 00de9acc
LH3DTexture* CreditsRoomMiscTexture;
wchar_t      CreditsRoomMiscText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00dedacc and 00dedb90
LH3DTexture* CreditsRoomMiraclesTexture;
wchar_t      CreditsRoomMiraclesText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df1b90 and 00df1c54
LH3DTexture* CreditsRoomVillageLifeTexture;
wchar_t      CreditsRoomVillageLifeText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df5c54 and 00df5d18
LH3DTexture* CreditsRoomCreatureTexture;
wchar_t      CreditsRoomCreatureText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df9d18 and 00df9ddc
LH3DTexture* CreditsRoomNavigationTexture;
wchar_t      CreditsRoomNavigationText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00dfdddc and 00dfdde0
LH3DTexture* CreditsRoomCreditsTexture;
wchar_t      CreditsRoomCreditsText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00e01de0: the sub mesh each scroll is drawn on
SubmeshName* CreditsRoomSubMeshes[CREDITS_ROOM_SCROLL_COUNT];
// BW1W120 00e01e48
int CreditsRoomScrollFlags[CREDITS_ROOM_SCROLL_FLAGS];
// BW1W120 00e01e80: for each scroll the offset into its text and the height of its texture
int CreditsRoomScrollOffsets[CREDITS_ROOM_SCROLL_COUNT][2];

int      CreditsRoom::HistoryPage;
uint32_t CreditsRoom::NumDidYouKnowSeen[DYK_LAST];
int      CreditsRoom::CurrentScroll;
uint32_t CreditsRoom::NavigationSeen[CREDITS_ROOM_DYK_MAX];
uint32_t CreditsRoom::CreatureSeen[CREDITS_ROOM_DYK_MAX];
uint32_t CreditsRoom::VillageLifeSeen[CREDITS_ROOM_DYK_MAX];
uint32_t CreditsRoom::MiraclesSeen[CREDITS_ROOM_DYK_MAX];
uint32_t CreditsRoom::MiscSeen[CREDITS_ROOM_DYK_MAX];

bool32_t (*CreditsRoom::ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsSet,  CreditsScrollNavigationSet,  CreditsScrollCreatureSet,    CreditsScrollVillageLifeSet,
	CreditsScrollMiraclesSet, CreditsScrollMiscalaneusSet, CreditsScrollTextHistorySet,
};

bool32_t (*CreditsRoom::ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsGet,  CreditsScrollNavigationGet,  CreditsScrollCreatureGet,    CreditsScrollVillageLifeGet,
	CreditsScrollMiraclesGet, CreditsScrollMiscalaneusGet, CreditsScrollTextHistoryGet,
};

ControlDescriptionData CreditsRoom::Controls[CREDITS_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_LIB01"}, {"LH_SCROLL_LIB02"}, {"LH_SCROLL_LIB03"}, {"LH_SCROLL_LIB04"},
	{"LH_SCROLL_LIB05"}, {"LH_SCROLL_LIB06"}, {"LH_SCROLL_LIB07"},
};

CreditsRoom::CreditsRoom() : PictureRoomBase("Credits Room")
{
	this->Clear();
	LoadOptionData((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\creditslo.l3d"
	                                                          : "Data\\Citadel\\engine\\credits.l3d"),
	               CREDITS_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-123.0f, 0.0f, 0.0f);
	MeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\creditslo.l3d"
	                                                              : "data\\citadel\\engine\\credits.l3d");
	LightsName = "data\\citadel\\engine\\credits.glw";
	CameraName = "data\\citadel\\engine\\credits.cam";
	DomeMeshName = "data\\citadel\\engine\\creditsdome.l3d";
	FloorMeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\creditsfloorlo.l3d"
	                                                                   : "data\\citadel\\engine\\creditsfloor.l3d");
	ExtraMeshName = NULL;
	RoomType = WORLD_ROOM_DOOR_CREDITS;
	CameraZoomMax = 30.0f;
	strcpy(HelpScriptName, "CitadelCreditsRoomHelp");
	CameraFlag = 1;
	CameraPoints[0].Set(0.0f, -0.1f, 0.1f);
	CameraPoints[2].Set(0.0f, 0.5f, -1.0f);
	CameraPoints[1].Set(0.0f, 0.1f, 0.1f);
	CameraPoints[3].Set(0.0f, -0.5f, -1.0f);
}

// BW1W120 0078cc10 BW1M119 010810f0
bool32_t CreditsRoom::HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category)
{
#define DYK_CHECK(index, list)                                                                                         \
	{                                                                                                                  \
		unsigned int count = NumDidYouKnowSeen[index];                                                                 \
		if (count < CREDITS_ROOM_DYK_MAX)                                                                              \
		{                                                                                                              \
			for (unsigned int i = 0; i < count; i++)                                                                   \
			{                                                                                                          \
				if (list[i] == script_id)                                                                              \
				{                                                                                                      \
					return true;                                                                                       \
				}                                                                                                      \
			}                                                                                                          \
		}                                                                                                              \
	}
	switch (category)
	{
	case DYK_NAVIGATION:
		DYK_CHECK(0, NavigationSeen);
		break;
	case DYK_CREATURE:
		DYK_CHECK(1, CreatureSeen);
		break;
	case DYK_VILLAGE_LIFE:
		DYK_CHECK(2, VillageLifeSeen);
		break;
	case DYK_MIRACLES:
		DYK_CHECK(3, MiraclesSeen);
		break;
	case DYK_MISC:
		DYK_CHECK(4, MiscSeen);
		break;
	}
#undef DYK_CHECK
	return false;
}

// BW1W120 0078ce70 BW1M119 012a79e0
void CreditsRoom::DYKSave(GameOSFile& file)
{
#define DYK_SAVE(index, list)                                                                                          \
	{                                                                                                                  \
		uint32_t count = NumDidYouKnowSeen[index];                                                                     \
		file.WriteIt(count);                                                                                           \
		for (uint32_t i = 0; i < count; i++)                                                                           \
		{                                                                                                              \
			file.WriteIt(list[i]);                                                                                     \
			if (!GameOSFile::WriteEnabled)                                                                             \
			{                                                                                                          \
				break;                                                                                                 \
			}                                                                                                          \
		}                                                                                                              \
		file.WriteIt(NumDidYouKnowSeen[index]);                                                                        \
	}
	DYK_SAVE(0, NavigationSeen);
	DYK_SAVE(1, CreatureSeen);
	DYK_SAVE(2, VillageLifeSeen);
	DYK_SAVE(3, MiraclesSeen);
	DYK_SAVE(4, MiscSeen);
#undef DYK_SAVE
}

// BW1W120 0078d420 BW1M119 012a7250
void CreditsRoom::Clear()
{
	int i;
	memset(CreditsRoomReservedText, 0, sizeof(CreditsRoomReservedText));
	memset(NavigationSeen, 0, sizeof(NavigationSeen));
	memset(CreatureSeen, 0, sizeof(CreatureSeen));
	memset(VillageLifeSeen, 0, sizeof(VillageLifeSeen));
	memset(MiraclesSeen, 0, sizeof(MiraclesSeen));
	memset(MiscSeen, 0, sizeof(MiscSeen));
	memset(CreditsRoomCreditsText, 0, sizeof(CreditsRoomCreditsText));
	memset(CreditsRoomNavigationText, 0, sizeof(CreditsRoomNavigationText));
	memset(CreditsRoomMiraclesText, 0, sizeof(CreditsRoomMiraclesText));
	memset(CreditsRoomCreatureText, 0, sizeof(CreditsRoomCreatureText));
	memset(CreditsRoomVillageLifeText, 0, sizeof(CreditsRoomVillageLifeText));
	memset(CreditsRoomMiscText, 0, sizeof(CreditsRoomMiscText));
	memset(CreditsRoomHistoryText, 0, sizeof(CreditsRoomHistoryText));
	CreditsRoomCreditsTexture = NULL;
	CreditsRoomNavigationTexture = NULL;
	CreditsRoomCreatureTexture = NULL;
	CreditsRoomHistoryTexture = NULL;
	CreditsRoomVillageLifeTexture = NULL;
	CreditsRoomMiraclesTexture = NULL;
	CreditsRoomMiscTexture = NULL;
	for (i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		CreditsRoomSubMeshes[i] = NULL;
	}
	for (i = 0; i < CREDITS_ROOM_SCROLL_FLAGS; i++)
	{
		CreditsRoomScrollFlags[i] = 0;
	}
	for (i = 0; i < CREDITS_ROOM_DYK_CATEGORIES; i++)
	{
		NumDidYouKnowSeen[i] = 0;
	}
	for (i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		CreditsRoomScrollOffsets[i][0] = 0;
		CreditsRoomScrollOffsets[i][1] = 0;
	}
	HistoryPage = 0;
	CurrentScroll = 0;
}
