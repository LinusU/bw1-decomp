#include <Black/CreditsRoom.h>

#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>

#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/HelpText.h>
#include <Black/Temple.h>
#include <Black/WorldRoom.h>
#include <Black/WorldRoomCamera.h>

#define CREDITS_ROOM_ENGINE_PATH        "Data\\Citadel\\engine\\"
#define CREDITS_ROOM_MESH_PATH          "data\\citadel\\engine\\"
#define CREDITS_ROOM_POSITION_X         (-123.0f)
#define CREDITS_ROOM_CAMERA_ZOOM_MAX    30.0f
#define CREDITS_ROOM_CAMERA_NEAR_Y      0.1f
#define CREDITS_ROOM_CAMERA_NEAR_Z      0.1f
#define CREDITS_ROOM_CAMERA_FAR_Y       0.5f
#define CREDITS_ROOM_CAMERA_FAR_Z       (-1.0f)
#define CREDITS_ROOM_SCROLL_CAMERA_ROLL (-30.0f)
#define CREDITS_ROOM_LAST_DYK_CATEGORY  DYK_MISC

#define CREDITS_ROOM_MAX_DID_YOU_KNOW 0x30

uint32_t CreditsRoom::DidYouKnowCount[DYK_LAST];

static uint32_t DidYouKnow[DYK_LAST][CREDITS_ROOM_MAX_DID_YOU_KNOW];

bool32_t CreditsRoom::HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category)
{
	if (category > DYK_MISC)
	{
		return false;
	}
	uint32_t count = DidYouKnowCount[category];
	if (count >= CREDITS_ROOM_MAX_DID_YOU_KNOW)
	{
		return false;
	}
	for (uint32_t i = 0; i < count; i++)
	{
		if (DidYouKnow[category][i] == script_id)
		{
			return true;
		}
	}
	return false;
}

void CreditsRoom::AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category)
{
	if (category > DYK_MISC)
	{
		return;
	}
	uint32_t count = DidYouKnowCount[category];
	if (count >= CREDITS_ROOM_MAX_DID_YOU_KNOW)
	{
		return;
	}
	for (uint32_t i = 0; i < count; i++)
	{
		if (DidYouKnow[category][i] == script_id)
		{
			return;
		}
	}
	DidYouKnow[category][count] = script_id;
	DidYouKnowCount[category] = count + 1;
}

int CreditsRoom::HistoryPage;
int CreditsRoom::CurrentScroll;

// The scrolls the control callbacks select, in the order of the library scroll controls.
enum CREDITS_ROOM_SCROLL
{
	CREDITS_ROOM_SCROLL_NONE = 0,
	CREDITS_ROOM_SCROLL_CREDITS = 1,
	CREDITS_ROOM_SCROLL_NAVIGATION = 2,
	CREDITS_ROOM_SCROLL_CREATURE = 3,
	CREDITS_ROOM_SCROLL_VILLAGE_LIFE = 4,
	CREDITS_ROOM_SCROLL_MIRACLES = 5,
	CREDITS_ROOM_SCROLL_MISC = 6,
	CREDITS_ROOM_SCROLL_HISTORY = 7,
};

CreditsRoom::CreditsRoom() : PictureRoomBase("Credits Room")
{
	Clear();
	LoadOptionData((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_ENGINE_PATH "creditslo.l3d"
	                                                                  : CREDITS_ROOM_ENGINE_PATH "credits.l3d"),
	               CREDITS_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(CREDITS_ROOM_POSITION_X, 0.0f, 0.0f);
	MeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_MESH_PATH "creditslo.l3d"
	                                                              : CREDITS_ROOM_MESH_PATH "credits.l3d");
	LightsName = CREDITS_ROOM_MESH_PATH "credits.glw";
	CameraName = CREDITS_ROOM_MESH_PATH "credits.cam";
	DomeMeshName = CREDITS_ROOM_MESH_PATH "creditsdome.l3d";
	FloorMeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_MESH_PATH "creditsfloorlo.l3d"
	                                                                   : CREDITS_ROOM_MESH_PATH "creditsfloor.l3d");
	ExtraMeshName = NULL;
	RoomType = WORLD_ROOM_DOOR_CREDITS;
	CameraZoomMax = CREDITS_ROOM_CAMERA_ZOOM_MAX;
	strcpy(HelpScriptName, "CitadelCreditsRoomHelp");
	CameraFlag = 1;
	CameraPoints[0] = LHPoint(0.0f, -CREDITS_ROOM_CAMERA_NEAR_Y, CREDITS_ROOM_CAMERA_NEAR_Z);
	CameraPoints[1] = LHPoint(0.0f, CREDITS_ROOM_CAMERA_NEAR_Y, CREDITS_ROOM_CAMERA_NEAR_Z);
	CameraPoints[2] = LHPoint(0.0f, CREDITS_ROOM_CAMERA_FAR_Y, CREDITS_ROOM_CAMERA_FAR_Z);
	CameraPoints[3] = LHPoint(0.0f, -CREDITS_ROOM_CAMERA_FAR_Y, CREDITS_ROOM_CAMERA_FAR_Z);
}

void CreditsRoom::Clear()
{
	memset(DidYouKnow, 0, sizeof(DidYouKnow));
	memset(DidYouKnowCount, 0, sizeof(DidYouKnowCount));
	HistoryPage = 0;
	CurrentScroll = CREDITS_ROOM_SCROLL_NONE;
}

bool32_t CreditsRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return true;
	}
	return GGame::g_game->SkirmishGame ? true : WorldRoom::RoomsAvailable;
}

void CreditsRoom::TriggerIntroCamera(bool param_1, Zoomer3d* param_2, Zoomer3d* param_3)
{
	TempleRoom::TriggerIntroCamera(param_1, param_2, param_3);
	HistoryPage = 0;
}

void CreditsRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CREDITS && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

static bool32_t SelectScroll(CallbackData& data, int scroll)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_CAMERA_ROLL, 0.0f, 0.0f);
	CreditsRoom::CurrentScroll = scroll;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreditsSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_CREDITS);
}

bool32_t CreditsRoom::CreditsScrollNavigationSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_NAVIGATION);
}

bool32_t CreditsRoom::CreditsScrollCreatureSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_CREATURE);
}

bool32_t CreditsRoom::CreditsScrollVillageLifeSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_VILLAGE_LIFE);
}

bool32_t CreditsRoom::CreditsScrollMiraclesSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_MIRACLES);
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusSet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_MISC);
}

bool32_t CreditsRoom::CreditsScrollTextHistorySet(CallbackData& data)
{
	return SelectScroll(data, CREDITS_ROOM_SCROLL_HISTORY);
}

void CreditsRoom::DYKSave(GameOSFile& file)
{
	for (uint32_t category = 0; category < DYK_LAST; category++)
	{
		uint32_t count = DidYouKnowCount[category];
		file.WriteIt(count);
		for (uint32_t i = 0; i < count && GameOSFile::WriteEnabled; i++)
		{
			file.WriteIt(DidYouKnow[category][i]);
		}
		file.WriteIt(DidYouKnowCount[category]);
	}
}

void CreditsRoom::DYKLoad(GameOSFile& file)
{
	for (uint32_t category = 0; category < DYK_LAST; category++)
	{
		uint32_t count;
		file.ReadIt(count);
		for (uint32_t i = 0; i < count && GameOSFile::ReadEnabled; i++)
		{
			uint32_t id;
			file.ReadIt(id);
			if (i < CREDITS_ROOM_MAX_DID_YOU_KNOW)
			{
				DidYouKnow[category][i] = id;
			}
		}
		file.ReadIt(DidYouKnowCount[category]);
	}
}
