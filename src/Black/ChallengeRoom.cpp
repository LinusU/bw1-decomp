#include "ChallengeRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */
#include <string.h>          /* For memset, strcpy */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <Black/Alignment.h>
#include <Black/Audio.h>
#include "Camera.h"     /* For class GCamera */
#include "ControlMap.h" /* For struct ControlMap */
#include <Black/Global.h>
#include <Black/GameInfo.h>
#include <Black/HelpText.h>
#include <Black/Temple.h>
#include <Black/GameOSFile.h>
#include <Black/PathCreator.h>
#include <Black/WorldRoomCamera.h>

#define CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT      "screenshots_hires_%i_map_0.raw"
#define CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT      "screenshots_lores_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_FILE_COUNT          11
#define CHALLENGE_ROOM_LO_RES_FILE_COUNT          3
#define CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS   1.0f
#define CHALLENGE_ROOM_PICTURE_CAMERA_ROLL        25.0f
#define CHALLENGE_ROOM_SCROLL_CAMERA_PITCH        (-30.0f)
#define CHALLENGE_ROOM_SCROLL_HELP_SCRIPT         "CitadelChallengeRoomScrollHelp"
#define CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE   2
#define CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE   8
#define CHALLENGE_ROOM_LO_RES_PICTURE_COLUMNS     2
#define CHALLENGE_ROOM_LO_RES_PICTURE_ROWS        4
#define CHALLENGE_ROOM_PICTURE_RENDER_MODE        LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_ALPHA
#define CHALLENGE_ROOM_MAX_ALIGNMENT              1.0f
#define CHALLENGE_ROOM_NUM_SCROLL_SQUEAKS         (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define CHALLENGE_ROOM_SECONDS_PER_MINUTE         60
#define CHALLENGE_ROOM_MINUTES_PER_HOUR           60
#define CHALLENGE_ROOM_SECONDS_PER_HOUR           (CHALLENGE_ROOM_SECONDS_PER_MINUTE * CHALLENGE_ROOM_MINUTES_PER_HOUR)
#define CHALLENGE_ROOM_PERCENT                    100.0f
#define CHALLENGE_ROOM_TEXT_TOP                   10
#define CHALLENGE_ROOM_TEXT_SHADOW_OFFSET         2
#define CHALLENGE_ROOM_TEXT_Z                     10.0f
#define CHALLENGE_ROOM_TEXT_CLIP_BOTTOM           4096.0f
#define CHALLENGE_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD 0.5f
#define CHALLENGE_ROOM_PROGRESS_FORMAT            L"%s %.2d:%.2d:%.2d  %s %i%%"
#define CHALLENGE_ROOM_PROGRESS_TEXT_LENGTH       0x80

// BW1W120 00dccbd4
int ChallengeRoom::ScrollLineCount;

// BW1W120 00dccbd8
wchar_t ChallengeRoom::ScrollText[CHALLENGE_ROOM_SCROLL_TEXT_LENGTH];

// BW1W120 00dd0bec
bool32_t ChallengeRoom::StartPending;

// BW1W120 00dd0bf0
TempleChallenge* ChallengeRoom::PendingChallenge;

// BW1W120 00dd0bf4
LH3DTexture* ChallengeRoom::ScrollTexture;

// BW1W120 00dd0bf8
LH3DMaterial* ChallengeRoom::ScrollMaterial;

// BW1W120 00dd0bfc
int ChallengeRoom::ScrollOffset;

// BW1W120 00dd0c00
bool32_t ChallengeRoom::ButtonHighlighted;

// BW1W120 00dd0c04
SubmeshName* ChallengeRoom::ScrollSubMesh;

// BW1W120 00dd0c08
bool32_t ChallengeRoom::ScrollSubMeshShown;

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;

// BW1W120 00784ea0
void ChallengeRoom::Clear()
{
	Challenges.head.Clear();
	memset(ScrollText, 0, sizeof(ScrollText));
	Challenges.count = 0;
	StartPending = false;
	PendingChallenge = NULL;
	ScrollTexture = NULL;
	ScrollMaterial = NULL;
	ScrollOffset = 0;
	ScrollLineCount = 0;
	ButtonHighlighted = false;
	ScrollSubMeshShown = false;
	ScrollSubMesh = NULL;
}

// BW1W120 00781a60 BW1M119 011bcf60
ChallengeRoom::ChallengeRoom() : PictureRoomBase("Challenge Room")
{
	Clear();
	LoadOptionData((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\challengelo.l3d"
	                                                          : "Data\\Citadel\\engine\\challenge.l3d"),
	               CHALLENGE_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(87.0f, 0.0f, -87.0f);
	MeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\challengelo.l3d"
	                                                      : "data\\citadel\\engine\\challenge.l3d");
	LightsName = "data\\citadel\\engine\\challenge.glw";
	CameraName = "data\\citadel\\engine\\challenge.cam";
	DomeMeshName = "data\\citadel\\engine\\challengedome.l3d";
	FloorMeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\challengefloorlo.l3d"
	                                                           : "data\\citadel\\engine\\challengefloor.l3d");
	ExtraMeshName = NULL;
	RoomType = TEMPLE_ROOM_CHALLENGE;
	strcpy(HelpScriptName, "CitadelChallengeRoomHelp");
}

TempleChallenge::TempleChallenge(GameOSFile& file)
{
	LoadChallenge(file);
}

TempleChallenge::TempleChallenge(uint16_t id, char* script_name, unsigned long help_text, float alignment,
                                 float success, const LHPoint& position, const LHPoint& focus, unsigned long num_values,
                                 void** values, VMType* types)
{
	Id = id;
	SetupValues(script_name, help_text, alignment, success, position, focus, num_values, values, types);
	StartTurn = GGame::g_game->GetGameTurn();
	Type = 1;
}

void TempleChallenge::SetupValues(char* script_name, unsigned long help_text, float alignment, float success,
                                  const LHPoint& position, const LHPoint& focus, unsigned long num_values,
                                  void** values, VMType* types)
{
	if (script_name != NULL)
	{
		strcpy(ScriptName, script_name);
	}
	else
	{
		ScriptName[0] = '\0';
	}
	HelpText = help_text;
	Success = success;
	Alignment = alignment;
	Position = position;
	Focus = focus;
	NumValues = num_values;
	for (unsigned long i = 0; i < num_values; i++)
	{
		Values[i] = (uint32_t)values[i];
		Types[i] = types[i];
	}
	ChallengeRoom::AddThingReferences(this);
	if (IsCompleted())
	{
		CompletedTurn = GGame::g_game->GetGameTurn();
	}
}

LHPoint TempleChallenge::GetPosition() const
{
	return Position;
}

LHPoint TempleChallenge::GetFocus() const
{
	return Focus;
}

float TempleChallenge::GetSuccess() const
{
	return Success;
}

bool32_t TempleChallenge::IsCompleted() const
{
	return Success == 1.0;
}

void TempleChallenge::StartScript(int set_camera)
{
	for (int i = NumValues - 1; i >= 0; i--)
	{
		GScript::PUSH((void*)Values[i], Types[i]);
	}
	if (GGame::g_game->control_map->CameraControlEnabled && set_camera && GGame::g_game->control_map->NormalInterface)
	{
		GGame::g_game->GetCamera()->SetPositionAndFocus(Position, Focus);
	}
	GGame::g_game->script->StartScript(ScriptName);
}

void TempleChallenge::SaveChallenge(GameOSFile& file)
{
	file.WriteIt(Id);
	file.WriteArray(ScriptName, CHALLENGE_ROOM_SCRIPT_NAME_LENGTH);
	file.WriteIt(HelpText);
	file.WriteIt(Success);
	file.WriteIt(Alignment);
	file.WriteIt(Position);
	file.WriteIt(Focus);
	file.WriteIt(StartTurn);
	file.WriteIt(StartTurn);
	file.WriteIt(CompletedTurn);
	file.WriteIt(NumValues);
	file.WriteArray(Values, NumValues);
	file.WriteArray(Types, NumValues);
	file.WriteIt(Type);
}

void TempleChallenge::LoadChallenge(GameOSFile& file)
{
	file.ReadIt(Id);
	file.ReadArray(ScriptName);
	file.ReadIt(HelpText);
	file.ReadIt(Success);
	file.ReadIt(Alignment);
	file.ReadIt(Position);
	file.ReadIt(Focus);
	file.ReadIt(StartTurn);
	file.ReadIt(StartTurn);
	file.ReadIt(CompletedTurn);
	file.ReadIt(NumValues);
	file.ReadArray(Values);
	file.ReadArray(Types);
	file.ReadIt(Type);
}

static void DrawChallengeText(wchar_t* text, int x, int y, LH3DColor* colour)
{
	TempleRoom::ScrollFont->DrawTextRaw(text, wcslen(text), x, y, CHALLENGE_ROOM_TEXT_Z, GetScrollTextSize(), colour,
	                                    false, NULL, 0.0f, CHALLENGE_ROOM_TEXT_CLIP_BOTTOM);
}

// The text is centred, with a yellow copy on top of a black one that is a little to the side of it.
static void DrawChallengeLine(wchar_t* text, int y, LH3DColor* black, LH3DColor* yellow)
{
	uint32_t width = TempleRoom::ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
	int      x = (LHSys::GetScreen().Width() - width) / 2;
	DrawChallengeText(text, x, y, black);
	DrawChallengeText(text, x + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET, y + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET, yellow);
}

// BW1W120 00781d30 BW1M119 011bc720
void ChallengeRoom::Draw()
{
	PictureRoomBase::Draw();
	if (camera->ZoomProgress != 0.0f && HiResPictureShown)
	{
		LH3DColor yellow;
		LH3DColor black;
		yellow.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0xff, 0xff, 0x00);
		black.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0x00, 0x00, 0x00);
		TempleChallenge* challenge = GetChallengeAtPosition(HiResPictureIndex);
		wchar_t          title[CHALLENGE_ROOM_PROGRESS_TEXT_LENGTH];
		wcscpy(title, HelpTextDataBase::HelpTextDatabase.GetHelpText(challenge->HelpText));
		DrawChallengeLine(title, CHALLENGE_ROOM_TEXT_TOP, &black, &yellow);
		int      percent = static_cast<int>(challenge->GetSuccess() * CHALLENGE_ROOM_PERCENT);
		uint32_t turns = challenge->IsCompleted() ? challenge->CompletedTurn - challenge->StartTurn
		                                          : GGame::g_game->GetGameTurn() - challenge->StartTurn;
		uint32_t seconds = turns / GGameInfo::Info.NumGameTicksPerSecond();
		wchar_t  progress[CHALLENGE_ROOM_PROGRESS_TEXT_LENGTH];
		UNICODE_sprintf(
			progress, CHALLENGE_ROOM_PROGRESS_FORMAT,
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_CHALLENGE_ROOM_TIME),
			seconds / CHALLENGE_ROOM_SECONDS_PER_HOUR,
			seconds / CHALLENGE_ROOM_SECONDS_PER_MINUTE % CHALLENGE_ROOM_MINUTES_PER_HOUR,
			seconds % CHALLENGE_ROOM_SECONDS_PER_MINUTE,
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_CHALLENGE_ROOM_PERCENTCOMPLETE),
			percent);
		DrawChallengeLine(progress, GetScrollTextSize() + CHALLENGE_ROOM_TEXT_TOP, &black, &yellow);
	}
	ChallengeRoom* room = static_cast<ChallengeRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CHALLENGE));
	if (!ScrollSubMeshShown)
	{
		if (room->camera->ZoomProgress > CHALLENGE_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			ScrollSubMeshShown = true;
		}
		return;
	}
	MakeScrollText(1);
	if (room->camera->ZoomProgress <= CHALLENGE_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
	{
		ScrollSubMeshShown = false;
		MakeScrollText(0);
	}
}

bool32_t ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
	return true;
}

static InnerCamera* GetActiveCamera()
{
	return GGame::g_game->temple->ActiveRoom->camera;
}

void ChallengeRoom::ChallengePicturesSet(CallbackData& data, unsigned long index)
{
	if (GetActiveCamera()->ZoomProgress == 1.0f)
	{
		ChallengeButtonsSet(data, index);
		return;
	}
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, 0.0f, 0.0f, CHALLENGE_ROOM_PICTURE_CAMERA_ROLL);
	HiResPictureIndex = index;
	MakeHiResPicture(index);
	HiResPictureShown = true;
}

static void SetToolTip(BINDABLE_ACTIONS action, unsigned long text, KEYALIGN align)
{
	TempleRoom::ToolTipAction = action;
	TempleRoom::ToolTipText = text;
	TempleRoom::ToolTipAlign = align;
}

// BW1W120 00782260 BW1M119 011bc1a0
void ChallengeRoom::ChallengePicturesGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count <= index)
	{
		data.Visible = false;
		data.Material = NULL;
		return;
	}
	data.Visible = SUB_MESH_DRAW_TYPE_UV_REMAP;
	data.Material = FindPictureAndUV(index, data.U0, data.V0, data.U1, data.V1);
	InnerCamera* camera = GetActiveCamera();
	if (data.Highlighted && camera->ZoomProgress == 0.0f)
	{
		SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_ZOOM_IN, KEYALIGN_ANCHOR_LEFT);
	}
	else if (data.Highlighted && camera->ZoomProgress == 1.0f && HiResPictureIndex == index && !ButtonHighlighted)
	{
		if (GetChallengeAtPosition(index)->GetSuccess() != CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS)
		{
			SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_45, KEYALIGN_ANCHOR_LEFT);
		}
		else
		{
			SetToolTip(BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT);
		}
	}
	else if (camera->ZoomProgress == 1.0f && HiResPictureIndex == index && !data.Highlighted && !ButtonHighlighted)
	{
		SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_ZOOM_OUT, KEYALIGN_ANCHOR_LEFT);
	}
}

// BW1W120 00784100 BW1M119 011b5c00
void ChallengeRoom::MakeScrollText(int use_scroll_submesh)
{
	ClearText(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_TITLE, 0);
	AddNewLine(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES, 0);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES, 0);
	AddNewLine(ScrollText);
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		AddText(ScrollText, GetChallengeAtPosition(i)->HelpText, 0);
	}
	EndText(ScrollText);
	ScrollLineCount = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset,
	                                         use_scroll_submesh ? ScrollSubMesh : NULL);
	LH3DTexture* texture = ScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

static InnerCamera* GetChallengeCamera()
{
	return GGame::g_game->temple->rooms[TEMPLE_ROOM_CHALLENGE]->camera;
}

static void PlayScrollSound(int previous_offset, bool32_t& sound_played)
{
	if (ChallengeRoom::ScrollOffset == previous_offset)
	{
		sound_played = false;
		return;
	}
	if (sound_played)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(
		NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % CHALLENGE_ROOM_NUM_SCROLL_SQUEAKS,
		LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	sound_played = true;
}

// BW1W120 00784210 BW1M119 011b59a0
void ChallengeRoom::ChallengeScrollGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	if (data.ScrollAmount != 0)
	{
		int previousOffset = ScrollOffset;
		ScrollOffset -= data.ScrollAmount;
		ScrollOffset = FindProperTextOffset(ScrollLineCount, ScrollOffset);
		if (!ScrollSubMeshShown)
		{
			MakeScrollText(0);
		}
		PlayScrollSound(previousOffset, scrollSoundPlayed);
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = ScrollMaterial;
	InnerCamera* camera = GetChallengeCamera();
	if (data.Highlighted)
	{
		if (camera->ZoomProgress == 1.0f && !HiResPictureShown)
		{
			SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_SCROLL,
			           static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN));
		}
		else if (camera->ZoomProgress == 0.0f)
		{
			SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_115, KEYALIGN_ANCHOR_LEFT);
		}
	}
	else if (camera->State == INNER_CAMERA_STATE_FOCUSED && camera->ZoomProgress == 1.0f && !HiResPictureShown)
	{
		SetToolTip(BINDABLE_ACTION_MOVE, HELP_TEXT_TOOLTIP_ZOOM_OUT, KEYALIGN_ANCHOR_LEFT);
	}
}

// BW1W120 00784390 BW1M119 011b58e0
void ChallengeRoom::ChallengeScrollSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CHALLENGE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	if (GGame::g_game->temple->HelpSuppressed == 0)
	{
		Temple::StartTempleScript(CHALLENGE_ROOM_SCROLL_HELP_SCRIPT);
	}
	HiResPictureShown = false;
}

// BW1W120 00784450 BW1M119 011b5810
void ChallengeRoom::FindTextureFilenameHiResWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	sprintf(fileName, CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT, static_cast<int>(index));
	sprintf(path, "%s\\%s", gamePath, fileName);
}

void ChallengeRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[0x40];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	sprintf(fileName, CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT, static_cast<int>(index));
	sprintf(path, "%s\\%s", gamePath, fileName);
}

// BW1W120 00784570 BW1M119 inlined
LH3DMaterial* ChallengeRoom::FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1)
{
	if (index == HiResPictureIndex)
	{
		u0 = 0.0f;
		v0 = (index % CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE) /
		     static_cast<float>(CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE);
		u1 = u0 + 1.0f;
		v1 = v0 + 1.0f / CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE;
		return HiResPictureMaterial;
	}
	const uint32_t picture = index % CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE;
	u0 = (picture % CHALLENGE_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(CHALLENGE_ROOM_LO_RES_PICTURE_COLUMNS);
	v0 = (picture / CHALLENGE_ROOM_LO_RES_PICTURE_COLUMNS) / static_cast<float>(CHALLENGE_ROOM_LO_RES_PICTURE_ROWS);
	u1 = u0 + 1.0f / CHALLENGE_ROOM_LO_RES_PICTURE_COLUMNS;
	v1 = v0 + 1.0f / CHALLENGE_ROOM_LO_RES_PICTURE_ROWS;
	return LoResPictureMaterials[index / CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE];
}

// BW1W120 00784640 BW1M119 011b5690
void ChallengeRoom::MakeHiResPicture(unsigned long index)
{
	DestroyHiResPicture();
	char path[MAX_PATH];
	FindTextureFilenameHiResWithPath(path, index / CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE);
	HiResPictureTexture = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE, 0, NULL);
	HiResPictureMaterial = LH3DRender::CreateMaterial(CHALLENGE_ROOM_PICTURE_RENDER_MODE, HiResPictureTexture);
}

// BW1W120 00784690 BW1M119 011b55c0
void ChallengeRoom::FindScreenShot(unsigned long index)
{
	ScriptedScreenShot::Shot shot;
	shot.Half = index % CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE;
	shot.Thumbnail = index % CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE;
	shot.FullScreen = NULL;
	FindTextureFilenameHiResWithPath(shot.PictureTexture, index / CHALLENGE_ROOM_HI_RES_PICTURES_PER_FILE);
	FindTextureFilenameLoResWithPath(shot.ThumbnailTexture, index / CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE);
	if (index == HiResPictureIndex)
	{
		MakeHiResPicture(index);
	}
	ScriptedScreenShot::Request(&shot, false, NULL, NULL);
}

void ChallengeRoom::AddThingReferences(TempleChallenge* challenge)
{
	int count = challenge->NumValues;
	for (int i = 0; i < count; i++)
	{
		if (challenge->Types[i] == VMType_OBJECT)
		{
			GScript::IncrementScriptReference((unsigned long)challenge->Values[i]);
		}
	}
}

void ChallengeRoom::ReleaseThingReferences(TempleChallenge* challenge)
{
	int count = challenge->NumValues;
	for (int i = 0; i < count; i++)
	{
		if (challenge->Types[i] == VMType_OBJECT)
		{
			GScript::DecrementScriptReference((unsigned long)challenge->Values[i]);
		}
	}
}

// BW1W120 00784780 BW1M119 011b5180
void ChallengeRoom::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types,
                                    int take_picture)
{
	uint32_t         position;
	TempleChallenge* challenge = NULL;
	for (position = 0; position < Challenges.count; position++)
	{
		challenge = GetChallengeAtPosition(position);
		if (static_cast<uint16_t>(data.Challenge) == challenge->Id)
		{
			break;
		}
	}
	if (position == Challenges.count)
	{
		FindScreenShot(position);
		challenge =
			NEW(2853) TempleChallenge(static_cast<uint16_t>(data.Challenge), data.ScriptName, data.HelpText,
		                              data.Alignment, data.Success, data.Position, data.Focus, count, values, types);
		if (challenge != NULL)
		{
			challenge->Type = data.Type;
			Challenges.AddToEnd(challenge);
		}
		return;
	}
	ReleaseThingReferences(challenge);
	float alignment = data.Alignment;
	if (alignment < -CHALLENGE_ROOM_MAX_ALIGNMENT)
	{
		alignment = -CHALLENGE_ROOM_MAX_ALIGNMENT;
	}
	else if (alignment > CHALLENGE_ROOM_MAX_ALIGNMENT)
	{
		alignment = CHALLENGE_ROOM_MAX_ALIGNMENT;
	}
	GPlayer* player = GGame::g_game->MyPlayer();
	player->GetAlignment()->ScriptUpdate(alignment, player, data.Challenge);
	if (challenge->GetSuccess() >= CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS)
	{
		data.Success = CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS;
	}
	if (take_picture)
	{
		FindScreenShot(position);
		challenge->SetupValues(data.ScriptName, data.HelpText, data.Alignment, data.Success, data.Position, data.Focus,
		                       count, values, types);
	}
	else
	{
		challenge->SetupValues(data.ScriptName, data.HelpText, data.Alignment, data.Success, challenge->GetPosition(),
		                       challenge->GetFocus(), count, values, types);
	}
}

unsigned long ChallengeRoom::GetNumberOfChallenges()
{
	return Challenges.count;
}

unsigned long ChallengeRoom::GetNumberOfCompletedChallenges()
{
	unsigned long completed = 0;
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsCompleted())
		{
			completed++;
		}
	}
	return completed;
}

bool32_t ChallengeRoom::CreateChallengeFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

// BW1W120 00784a30 BW1M119 011b4e70
bool32_t ChallengeRoom::CopyChallengeFiles(char* from, char* to)
{
	bool32_t success = true;
	for (unsigned long i = 0; i < CHALLENGE_ROOM_HI_RES_FILE_COUNT; i++)
	{
		char fileName[0x48];
		char source[MAX_PATH];
		char destination[MAX_PATH];
		sprintf(fileName, CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT, i);
		sprintf(source, "%s\\%s", from, fileName);
		sprintf(destination, "%s\\%s", to, fileName);
		if (!CopyFileA(source, destination, FALSE))
		{
			success = false;
		}
	}
	for (unsigned long j = 0; j < CHALLENGE_ROOM_LO_RES_FILE_COUNT; j++)
	{
		char fileName[0x48];
		char source[MAX_PATH];
		char destination[MAX_PATH];
		sprintf(fileName, CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT, j);
		sprintf(source, "%s\\%s", from, fileName);
		sprintf(destination, "%s\\%s", to, fileName);
		if (!CopyFileA(source, destination, FALSE))
		{
			success = false;
		}
	}
	return success;
}

void ChallengeRoom::ChallengeSave(GameOSFile& file)
{
	file.WriteIt(Challenges.count);
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		Challenges.GetAtPosition(i)->SaveChallenge(file);
	}
}

void ChallengeRoom::ChallengeLoad(GameOSFile& file)
{
	uint32_t count;
	file.ReadIt(count);
	for (uint32_t i = 0; i < count; i++)
	{
		Challenges.AddToEnd(NEW(3049) TempleChallenge(file));
	}
}

// BW1W120 00784de0 BW1M119 011b4630
void ChallengeRoom::ChallengeClear()
{
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		ReleaseThingReferences(Challenges.GetAtPosition(i));
	}
	Challenges.DeleteAll();
}

bool ChallengeRoom::StartScript(unsigned long challenge_id)
{
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.head.Get(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Id == static_cast<uint16_t>(challenge_id))
		{
			node->payload->StartScript(false);
			return true;
		}
	}
	return false;
}

unsigned long ChallengeRoom::GetNumOfChallenges()
{
	return Challenges.count;
}

TempleChallenge* ChallengeRoom::GetChallengeAtPosition(unsigned long position)
{
	return Challenges.GetAtPosition(position);
}
