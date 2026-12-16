#include "CreditsRoom.h"

#include <string.h> /* For strcpy */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */

#include "ColourConstants.h" /* For White */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "GameTimeConstants.h"
#include "WorldRoomCamera.h" /* For enum WORLD_ROOM_DOOR */

// BW1W120 00de9a0c
uint32_t CreditsRoom::MiscSeen[CREDITS_ROOM_DYK_MAX];
// BW1W120 00dedad0
uint32_t CreditsRoom::MiraclesSeen[CREDITS_ROOM_DYK_MAX];
// BW1W120 00df1b94
uint32_t CreditsRoom::VillageLifeSeen[CREDITS_ROOM_DYK_MAX];
// BW1W120 00df5c58
uint32_t CreditsRoom::CreatureSeen[CREDITS_ROOM_DYK_MAX];
// BW1W120 00df9d1c
uint32_t CreditsRoom::NavigationSeen[CREDITS_ROOM_DYK_MAX];
// BW1W120 00e01e6c
uint32_t CreditsRoom::NumDidYouKnowSeen[DYK_LAST];

bool32_t (*CreditsRoom::ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
    CreditsScrollCreditsSet,      CreditsScrollNavigationSet,   CreditsScrollCreatureSet,
    CreditsScrollVillageLifeSet,  CreditsScrollMiraclesSet,     CreditsScrollMiscalaneusSet,
    CreditsScrollTextHistorySet,
};

bool32_t (*CreditsRoom::ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
    CreditsScrollCreditsGet,      CreditsScrollNavigationGet,   CreditsScrollCreatureGet,
    CreditsScrollVillageLifeGet,  CreditsScrollMiraclesGet,     CreditsScrollMiscalaneusGet,
    CreditsScrollTextHistoryGet,
};

ControlDescriptionData CreditsRoom::Controls[CREDITS_ROOM_CONTROL_COUNT] = {
    {"LH_SCROLL_LIB01"}, {"LH_SCROLL_LIB02"}, {"LH_SCROLL_LIB03"}, {"LH_SCROLL_LIB04"},
    {"LH_SCROLL_LIB05"}, {"LH_SCROLL_LIB06"}, {"LH_SCROLL_LIB07"},
};

CreditsRoom::CreditsRoom() : PictureRoomBase("Credits Room")
{
	this->Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\creditslo.l3d"
	                                                          : "Data\\Citadel\\engine\\credits.l3d",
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
#define DYK_CHECK(index, list)                                          \
	{                                                                   \
		unsigned int count = NumDidYouKnowSeen[index];                  \
		if (count < CREDITS_ROOM_DYK_MAX)                               \
		{                                                               \
			for (unsigned int i = 0; i < count; i++)                    \
			{                                                           \
				if (list[i] == script_id)                               \
				{                                                       \
					return true;                                        \
				}                                                       \
			}                                                           \
		}                                                               \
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
#define DYK_SAVE(index, list)                                           \
	{                                                                   \
		uint32_t count = NumDidYouKnowSeen[index];                      \
		file.WriteIt(count);                                            \
		for (uint32_t i = 0; i < count; i++)                            \
		{                                                               \
			file.WriteIt(list[i]);                                      \
			if (!GameOSFile::WriteEnabled)                              \
			{                                                           \
				break;                                                  \
			}                                                           \
		}                                                               \
		file.WriteIt(NumDidYouKnowSeen[index]);                         \
	}
	DYK_SAVE(0, NavigationSeen);
	DYK_SAVE(1, CreatureSeen);
	DYK_SAVE(2, VillageLifeSeen);
	DYK_SAVE(3, MiraclesSeen);
	DYK_SAVE(4, MiscSeen);
#undef DYK_SAVE
}
