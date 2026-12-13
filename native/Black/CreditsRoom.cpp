#include <Black/CreditsRoom.h>

#include <string.h>

#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <chlasm/HelpTextEnums.h>
#include <chlasm/LHSample.h>

#include <Black/Audio.h>
#include <Black/DialogBoxBase.h>
#include <Black/FrontEnd.h>
#include <Black/Global.h>
#include <Black/HelpSystem.h>
#include <Black/HistoryBox.h>
#include <Black/InnerCamera.h>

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

#define CREDITS_ROOM_MAX_DID_YOU_KNOW       0x30
#define CREDITS_ROOM_SCROLL_COUNT           7
#define CREDITS_ROOM_SCROLL_TEXT_LENGTH     0x2000
#define CREDITS_ROOM_SCROLL_TEXTURE_PATH    "Data\\Textures\\ChallengeScroll.raw"
#define CREDITS_ROOM_SCROLL_TEXTURE_FLAGS   (LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA)
#define CREDITS_ROOM_ZOOMED_IN              0.5
#define CREDITS_ROOM_NAME_SCROLL_FADE       0x3fc
#define CREDITS_ROOM_NAME_SCROLL_NONE       (-1)
#define CREDITS_ROOM_NAME_SCROLL_SIZE       0.8f
#define CREDITS_ROOM_NAME_SCROLL_WIDTH      1.0f
#define CREDITS_ROOM_NUM_NAME_SCROLLS       7
#define CREDITS_ROOM_NUM_SCROLL_SQUEAKS     (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define CREDITS_ROOM_HISTORY_LINES_PER_PAGE 5
#define CREDITS_ROOM_HISTORY_NARRATOR_FIRST HELP_TEXT_NARRATOR_GOOD_SPIRIT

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

// The scroll controls of the room, in the order of CREDITS_ROOM_SCROLL without the none entry.
struct CreditsRoomScrollView
{
	LH3DTexture*  Texture;
	LH3DMaterial* Material;
	SubmeshName*  SubMesh;
	long          Offset;
	unsigned long NumLines;
	bool32_t      SoundPlayed;
	wchar_t       Text[CREDITS_ROOM_SCROLL_TEXT_LENGTH];
};

// BW1W120 00dfdde0 and following
static CreditsRoomScrollView ScrollViews[CREDITS_ROOM_SCROLL_COUNT];

static CreditsRoomScrollView& GetView(int scroll)
{
	return ScrollViews[scroll - CREDITS_ROOM_SCROLL_CREDITS];
}

// BW1W120 00e01e08
static bool32_t ScrollTextZoomed;
// BW1W120 00e01dfc
static bool32_t NameScrollTextsInitialised;
// BW1W120 00e01e0c
static wchar_t* NameScrollTexts[CREDITS_ROOM_NUM_NAME_SCROLLS];

// BW1W120 00c27d7c
static char* NameScrollNames[CREDITS_ROOM_NUM_NAME_SCROLLS] = {
	"SIGN CONTROL", "SIGN CREATURE", "SIGN CREDITS", "SIGN DIDYOUKNOW", "SIGN HISTORY", "SIGN MIRACLES", "SIGN VILLAGE",
};

static char* ScrollSubMeshNames[CREDITS_ROOM_SCROLL_COUNT] = {
	"LH_SCROLL_LIB01", "LH_SCROLL_LIB02", "LH_SCROLL_LIB03", "LH_SCROLL_LIB04",
	"LH_SCROLL_LIB05", "LH_SCROLL_LIB06", "LH_SCROLL_LIB07",
};

static const wchar_t* CreditsNames[] = {
	L"Aaron Ludlow",    L"Alex Evans",          L"Andy Bass",         L"Andy Robson",      L"Catherine Tutton",
	L"Cathy Campos",    L"Christian Bravery",   L"Claire Hedley",     L"Daniel Deptford",  L"Eric Bailey",
	L"Georg Backer",    L"Giles Jermy",         L"James Leach",       L"Jamie Durrant",    L"Janice Nussey",
	L"Jason Hutchens",  L"Jean-Claude Cottier", L"Jeremy Chatelaine", L"Joe Borthwick",    L"Jonty Barnes",
	L"Ken Malcolm",     L"Mark Healey",         L"Mark Webley",       L"Nathan Smethurst", L"Oliver Purkiss",
	L"Paul McLaughlin", L"Paul Nettleton",      L"Pete Hawley",       L"Peter Molyneux",   L"Richard Evans",
	L"Russell Shaw",    L"Scawen Roberts",      L"Steve Jackson",     L"Steve Lawrie",     L"Thomas Barnet-Lamb",
	L"Tim Rance",
};

static void FormatView(CreditsRoomScrollView& view, bool32_t use_scroll_submesh)
{
	view.NumLines = TempleRoom::FormatTextureForScroll(view.Texture, TempleRoom::ScrollFont, view.Text, view.Offset,
	                                                   use_scroll_submesh ? view.SubMesh : NULL);
	LH3DTexture* texture = view.Material->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

static void MakeDidYouKnowText(CreditsRoomScrollView& view, DYK_CATEGORY category, unsigned long title,
                               bool32_t use_scroll_submesh)
{
	TempleRoom::ClearText(view.Text);
	TempleRoom::AddText(view.Text, title, 0);
	TempleRoom::AddNewLine(view.Text);
	for (uint32_t i = 0; i < CreditsRoom::DidYouKnowCount[category]; i++)
	{
		TempleRoom::AddText(view.Text, DidYouKnow[category][i], 0);
		TempleRoom::AddNewLine(view.Text);
	}
	TempleRoom::EndText(view.Text);
	FormatView(view, use_scroll_submesh);
}

void CreditsRoom::MakeCreditsText(int page)
{
	CreditsRoomScrollView& view = GetView(CREDITS_ROOM_SCROLL_CREDITS);
	ClearText(view.Text);
	for (unsigned int i = 0; i < sizeof(CreditsNames) / sizeof(CreditsNames[0]); i++)
	{
		AddRawText(view.Text, (wchar_t*)CreditsNames[i]);
	}
	EndText(view.Text);
	FormatView(view, page);
}

void CreditsRoom::MakeNavigationText(int page)
{
	MakeDidYouKnowText(GetView(CREDITS_ROOM_SCROLL_NAVIGATION), DYK_NAVIGATION, HELP_TEXT_LIBRARY_ROOM_02, page);
}

void CreditsRoom::MakeCreatureText(int page)
{
	MakeDidYouKnowText(GetView(CREDITS_ROOM_SCROLL_CREATURE), DYK_CREATURE, HELP_TEXT_LIBRARY_ROOM_03, page);
}

void CreditsRoom::MakeVillageLifeText(int page)
{
	MakeDidYouKnowText(GetView(CREDITS_ROOM_SCROLL_VILLAGE_LIFE), DYK_VILLAGE_LIFE, HELP_TEXT_LIBRARY_ROOM_04, page);
}

void CreditsRoom::MakeMiraclesText(int page)
{
	MakeDidYouKnowText(GetView(CREDITS_ROOM_SCROLL_MIRACLES), DYK_MIRACLES, HELP_TEXT_LIBRARY_ROOM_05, page);
}

void CreditsRoom::MakeMiscText(int page)
{
	MakeDidYouKnowText(GetView(CREDITS_ROOM_SCROLL_MISC), DYK_MISC, HELP_TEXT_LIBRARY_ROOM_06, page);
}

static unsigned long GetNarratorHelpText(HELP_TEXT_NARRATOR narrator)
{
	switch (narrator)
	{
	case HELP_TEXT_NARRATOR_GOOD_SPIRIT:
		return HELP_TEXT_DIALOG_ADDITION_131;
	case HELP_TEXT_NARRATOR_EVIL_SPIRIT:
		return HELP_TEXT_DIALOG_ADDITION_128;
	case HELP_TEXT_NARRATOR_WOMAN:
		return HELP_TEXT_DIALOG_ADDITION_18;
	case HELP_TEXT_NARRATOR_MAN:
		return HELP_TEXT_DIALOG_ADDITION_17;
	case HELP_TEXT_NARRATOR_OGRE:
		return HELP_TEXT_DIALOG_ADDITION_133;
	case HELP_TEXT_NARRATOR_KHAZAR:
		return HELP_TEXT_DIALOG_ADDITION_79;
	case HELP_TEXT_NARRATOR_LETHYS:
		return HELP_TEXT_DIALOG_ADDITION_82;
	case HELP_TEXT_NARRATOR_NEMESIS:
		return HELP_TEXT_DIALOG_ADDITION_95;
	case HELP_TEXT_NARRATOR_BOY:
		return HELP_TEXT_DIALOG_ADDITION_16;
	case HELP_TEXT_NARRATOR_BIG_VOICE:
		return HELP_TEXT_DIALOG_ADDITION_15;
	case HELP_TEXT_NARRATOR_TRAINER:
		return HELP_TEXT_DIALOG_ADDITION_134;
	default:
		return HELP_TEXT_DIALOG_ADDITION_135;
	}
}

void CreditsRoom::MakeHistoryText(int page)
{
	CreditsRoomScrollView& view = GetView(CREDITS_ROOM_SCROLL_HISTORY);
	ClearText(view.Text);
	AddText(view.Text, HELP_TEXT_LIBRARY_ROOM_07, 0);
	AddNewLine(view.Text);
	for (int i = 0; i < CREDITS_ROOM_HISTORY_LINES_PER_PAGE; i++)
	{
		HelpHistoryLine* line = GGame::g_game->help_system->GetFromHistory(HistoryPage + i);
		if (line == NULL)
		{
			continue;
		}
		if (HistoryPage + i > 0)
		{
			LHSPrintfW pageNumber((wchar_t*)HelpTextData::GetTextL(HELP_TEXT_DIALOG_ADDITION_06), HistoryPage + i);
			AddRawText(view.Text, pageNumber.Text);
		}
		AddRawText(view.Text, (wchar_t*)HelpTextData::GetTextL(GetNarratorHelpText(line->Narrator)));
		AddNewLine(view.Text);
		AddText(view.Text, line->Text, 0);
		AddNewLine(view.Text);
		AddNewLine(view.Text);
	}
	EndText(view.Text);
	FormatView(view, page);
}

static void PlayScrollSound(long previous_offset, CreditsRoomScrollView& view)
{
	if (view.Offset == previous_offset)
	{
		view.SoundPlayed = false;
		return;
	}
	if (view.SoundPlayed)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(
		NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % CREDITS_ROOM_NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
		0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	view.SoundPlayed = true;
}

static bool32_t GetScroll(CallbackData& data, CreditsRoomScrollView& view, void (*make_text)(int))
{
	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = view.Material;
	InnerCamera* camera = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS)->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = view.Offset;
		view.Offset -= data.ScrollAmount;
		view.Offset = TempleRoom::FindProperTextOffset(view.NumLines, view.Offset);
		if (camera->ZoomProgress <= CREDITS_ROOM_ZOOMED_IN)
		{
			make_text(false);
		}
		PlayScrollSound(previousOffset, view);
	}
	else
	{
		view.SoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreditsGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_CREDITS), MakeCreditsText);
}

bool32_t CreditsRoom::CreditsScrollNavigationGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_NAVIGATION), MakeNavigationText);
}

bool32_t CreditsRoom::CreditsScrollCreatureGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_CREATURE), MakeCreatureText);
}

bool32_t CreditsRoom::CreditsScrollVillageLifeGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_VILLAGE_LIFE), MakeVillageLifeText);
}

bool32_t CreditsRoom::CreditsScrollMiraclesGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_MIRACLES), MakeMiraclesText);
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusGet(CallbackData& data)
{
	return GetScroll(data, GetView(CREDITS_ROOM_SCROLL_MISC), MakeMiscText);
}

bool32_t CreditsRoom::CreditsScrollTextHistoryGet(CallbackData& data)
{
	CreditsRoomScrollView& view = GetView(CREDITS_ROOM_SCROLL_HISTORY);
	CreditsRoomScrollView& miracles = GetView(CREDITS_ROOM_SCROLL_MIRACLES);
	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = view.Material;
	InnerCamera* camera = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS)->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = view.Offset;
		view.Offset = TempleRoom::FindProperTextOffset(miracles.NumLines, miracles.Offset);
		if (camera->ZoomProgress <= CREDITS_ROOM_ZOOMED_IN)
		{
			MakeHistoryText(false);
		}
		PlayScrollSound(previousOffset, view);
	}
	else
	{
		view.SoundPlayed = false;
	}
	return true;
}

void CreditsRoom::Draw()
{
	PictureRoomBase::Draw();
	if (!NameScrollTextsInitialised)
	{
		NameScrollTextsInitialised = true;
		NameScrollTexts[0] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_02);
		NameScrollTexts[1] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_03);
		NameScrollTexts[2] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_01);
		NameScrollTexts[3] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_06);
		NameScrollTexts[4] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_07);
		NameScrollTexts[5] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_05);
		NameScrollTexts[6] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_04);
	}
	NameScrollsUseAlternateAxis = true;
	DrawNameScrolls(CREDITS_ROOM_NUM_NAME_SCROLLS, CREDITS_ROOM_NAME_SCROLL_FADE, CREDITS_ROOM_NAME_SCROLL_NONE,
	                NameScrollTexts, NULL, CREDITS_ROOM_NAME_SCROLL_SIZE, CREDITS_ROOM_NAME_SCROLL_WIDTH);
	NameScrollsUseAlternateAxis = false;
	if (camera->ZoomProgress > CREDITS_ROOM_ZOOMED_IN)
	{
		ScrollTextZoomed = true;
		switch (CurrentScroll)
		{
		case CREDITS_ROOM_SCROLL_CREDITS:
			MakeCreditsText(true);
			break;
		case CREDITS_ROOM_SCROLL_NAVIGATION:
			MakeNavigationText(true);
			break;
		case CREDITS_ROOM_SCROLL_CREATURE:
			MakeCreatureText(true);
			break;
		case CREDITS_ROOM_SCROLL_VILLAGE_LIFE:
			MakeVillageLifeText(true);
			break;
		case CREDITS_ROOM_SCROLL_MIRACLES:
			MakeMiraclesText(true);
			break;
		case CREDITS_ROOM_SCROLL_MISC:
			MakeMiscText(true);
			break;
		case CREDITS_ROOM_SCROLL_HISTORY: {
			FrontEnd::HistoryDialog->Show();
			HelpSystem* helpSystem = GGame::g_game->help_system;
			int         numEntries = helpSystem != NULL ? helpSystem->NumHistoryEntries : 0;
			if (HistoryPage >= numEntries)
			{
				HistoryPage = numEntries - 1;
			}
			if (HistoryPage < 0)
			{
				HistoryPage = 0;
			}
			MakeHistoryText(true);
			break;
		}
		}
	}
	else if (ScrollTextZoomed)
	{
		MakeCreditsText(false);
		MakeNavigationText(false);
		MakeCreatureText(false);
		MakeVillageLifeText(false);
		MakeMiraclesText(false);
		MakeMiscText(false);
		MakeHistoryText(false);
		DialogBoxBase::Hide();
		ScrollTextZoomed = false;
	}
}

void CreditsRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	HistoryPage = 0;
	for (int i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		ScrollViews[i].Texture =
			LH3DTexture::Create((void*)CREDITS_ROOM_SCROLL_TEXTURE_PATH, CREDITS_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
	}
	for (int i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		ScrollViews[i].Material = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollViews[i].Texture);
	}
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t i = 0; i < submeshNames->Count; i++)
	{
		for (int view = 0; view < CREDITS_ROOM_SCROLL_COUNT; view++)
		{
			if (!_stricmp(ScrollSubMeshNames[view], submeshNames->Names[i].Name))
			{
				ScrollViews[view].SubMesh = &submeshNames->Names[i];
			}
		}
	}
	MakeCreditsText(false);
	MakeNavigationText(false);
	MakeCreatureText(false);
	MakeVillageLifeText(false);
	MakeMiraclesText(false);
	MakeMiscText(false);
	MakeHistoryText(false);
	InitNameScrolls(NameScrollNames, CREDITS_ROOM_NUM_NAME_SCROLLS);
}

void CreditsRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	PictureRoomBase::CloseEngine();
	for (int i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		if (ScrollViews[i].Texture != NULL)
		{
			ScrollViews[i].Texture->Release();
		}
		ScrollViews[i].Texture = NULL;
	}
	for (int i = 0; i < CREDITS_ROOM_SCROLL_COUNT; i++)
	{
		if (ScrollViews[i].Material != NULL)
		{
			ScrollViews[i].Material->texture = NULL;
		}
		ScrollViews[i].Material = NULL;
	}
}
