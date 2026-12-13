// Native implementation of the challenge room.
#include <Black/ChallengeRoom.h>

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <chlasm/HelpTextEnums.h>
#include <chlasm/LHSample.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>

#include <Black/Alignment.h>
#include <Black/Audio.h>
#include <Black/Camera.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/Global.h>
#include <Black/GameInfo.h>
#include <Black/HelpText.h>
#include <Black/InnerCamera.h>
#include <Black/Player.h>
#include <Black/Script.h>
#include <Black/Temple.h>
#include <Black/ControlMap.h>
#include <Black/WorldRoom.h>
#include <Black/WorldRoomCamera.h>

#define CHALLENGE_ROOM_PICTURE_TEXTURE_FLAGS      LH3D_TEXTURE_TYPE_FILE
#define CHALLENGE_ROOM_SCROLL_TEXTURE_PATH        "Data\\Textures\\ChallengeScroll.raw"
#define CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT      "screenshots_lores_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT      "screenshots_hires_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_PICTURE_COUNT       11
#define CHALLENGE_ROOM_LO_RES_PICTURE_COUNT       3
#define CHALLENGE_ROOM_ENGINE_PATH                "Data\\Citadel\\engine\\"
#define CHALLENGE_ROOM_MESH_PATH                  "data\\citadel\\engine\\"
#define CHALLENGE_ROOM_START_FADE_COLOUR          0xffffff
#define CHALLENGE_ROOM_TEXTURE_PATH_LENGTH        MAX_PATH
#define CHALLENGE_ROOM_START_SAMPLE_PLAY_TYPE     3
#define CHALLENGE_ROOM_POSITION_X                 87.0f
#define CHALLENGE_ROOM_POSITION_Z                 (-87.0f)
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
#define CHALLENGE_ROOM_DEFAULT_TYPE               1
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

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;
bool32_t                       ChallengeRoom::StartPending;
TempleChallenge*               ChallengeRoom::PendingChallenge;
LH3DTexture*                   ChallengeRoom::ScrollTexture;
LH3DMaterial*                  ChallengeRoom::ScrollMaterial;
int                            ChallengeRoom::ScrollOffset;
bool32_t                       ChallengeRoom::ButtonHighlighted;
SubmeshName*                   ChallengeRoom::ScrollSubMesh;
bool32_t                       ChallengeRoom::ScrollSubMeshShown;
int                            ChallengeRoom::ScrollLineCount;
wchar_t                        ChallengeRoom::ScrollText[CHALLENGE_ROOM_SCROLL_TEXT_LENGTH];

static void ClearChallengeRoomStatics()
{
	memset(ChallengeRoom::ScrollText, 0, sizeof(ChallengeRoom::ScrollText));
	ChallengeRoom::StartPending = false;
	ChallengeRoom::PendingChallenge = NULL;
	ChallengeRoom::ScrollTexture = NULL;
	ChallengeRoom::ScrollMaterial = NULL;
	ChallengeRoom::ScrollOffset = 0;
	ChallengeRoom::ScrollLineCount = 0;
	ChallengeRoom::ButtonHighlighted = false;
	ChallengeRoom::ScrollSubMeshShown = false;
	ChallengeRoom::ScrollSubMesh = NULL;
}

TempleChallenge::TempleChallenge(GameOSFile& file)
{
	LoadChallenge(file);
}

TempleChallenge::TempleChallenge(uint16_t id, char* script_name, unsigned long help_text, float success,
                                 float alignment, const LHPoint& position, const LHPoint& focus,
                                 unsigned long num_values, void** values, VMType* types)
{
	Id = id;
	SetupValues(script_name, help_text, alignment, success, position, focus, num_values, values, types);
	StartTurn = GGame::g_game->GetGameTurn();
	Type = CHALLENGE_ROOM_DEFAULT_TYPE;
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
	for (uint32_t i = 0; i < num_values; i++)
	{
		Values[i] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(values[i]));
		Types[i] = types[i];
	}
	AddThingReferences();
	if (IsComplete())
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

bool32_t TempleChallenge::IsComplete() const
{
	return Success == CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS;
}

void TempleChallenge::AddThingReferences()
{
	for (uint32_t i = 0; i < NumValues; i++)
	{
		if (Types[i] == VMType_OBJECT)
		{
			GScript::IncrementScriptReference(static_cast<unsigned long>(Values[i]));
		}
	}
}

void TempleChallenge::ReleaseThingReferences()
{
	for (uint32_t i = 0; i < NumValues; i++)
	{
		if (Types[i] == VMType_OBJECT)
		{
			GScript::DecrementScriptReference(static_cast<unsigned long>(Values[i]));
		}
	}
}

void TempleChallenge::StartScript(int set_camera)
{
	for (int i = static_cast<int>(NumValues) - 1; i >= 0; i--)
	{
		GScript::PUSH(reinterpret_cast<void*>(static_cast<uintptr_t>(Values[i])), Types[i]);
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
	uint32_t nameLength = CHALLENGE_ROOM_SCRIPT_NAME_LENGTH;
	file.WriteIt(nameLength);
	for (uint32_t i = 0; i < nameLength && GameOSFile::WriteEnabled; i++)
	{
		file.WriteIt(ScriptName[i]);
	}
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
	uint32_t nameLength;
	file.ReadIt(nameLength);
	for (uint32_t i = 0; i < nameLength && GameOSFile::ReadEnabled; i++)
	{
		file.ReadIt(ScriptName[i]);
	}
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

ChallengeRoom::ChallengeRoom() : PictureRoomBase("Challenge Room")
{
	Challenges.head.Clear();
	Challenges.count = 0;
	ClearChallengeRoomStatics();
	LoadOptionData((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CHALLENGE_ROOM_ENGINE_PATH "challengelo.l3d"
	                                                                  : CHALLENGE_ROOM_ENGINE_PATH "challenge.l3d"),
	               CHALLENGE_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(CHALLENGE_ROOM_POSITION_X, 0.0f, CHALLENGE_ROOM_POSITION_Z);
	MeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CHALLENGE_ROOM_MESH_PATH "challengelo.l3d"
	                                                              : CHALLENGE_ROOM_MESH_PATH "challenge.l3d");
	LightsName = CHALLENGE_ROOM_MESH_PATH "challenge.glw";
	CameraName = CHALLENGE_ROOM_MESH_PATH "challenge.cam";
	DomeMeshName = CHALLENGE_ROOM_MESH_PATH "challengedome.l3d";
	FloorMeshName = (char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CHALLENGE_ROOM_MESH_PATH "challengefloorlo.l3d"
	                                                                   : CHALLENGE_ROOM_MESH_PATH "challengefloor.l3d");
	ExtraMeshName = NULL;
	RoomType = WORLD_ROOM_DOOR_CHALLENGE;
	strcpy(HelpScriptName, "CitadelChallengeRoomHelp");
}

bool32_t ChallengeRoom::IsAvailable()
{
	if (GGame::g_game->SkirmishGame || GGame::g_game->IsMultiplayerGame())
	{
		return false;
	}
	if (GGame::g_game->network.session->Players.count == 1)
	{
		return WorldRoom::RoomsAvailable;
	}
	return false;
}

void ChallengeRoom::PreDraw()
{
	TempleRoom::PreDraw();
}

void ChallengeRoom::OnEnterRoom()
{
	TempleRoom::OnEnterRoom();
	DestroyPictureTextures();
	InitPictureTextures();
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	HiResPictureShown = false;
}

void ChallengeRoom::InitPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_PICTURE_TEXTURE_COUNT; i++)
	{
		char path[MAX_PATH];
		FindTextureFilenameLoResWithPath(path, i);
		PictureTextures[i] = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE, 0, NULL);
		PictureMaterials[i] =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_ALPHA, PictureTextures[i]);
		PictureMaterials[i]->AlphaReference = CHALLENGE_ROOM_PICTURE_ALPHA_REF;
	}
}

void ChallengeRoom::DestroyPictureTextures()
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

void ChallengeRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[MAX_PATH];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	sprintf(fileName, CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT, static_cast<int>(index));
	sprintf(path, "%s\\%s", gamePath, fileName);
}

void ChallengeRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	PictureRoomBase::CloseEngine();
	DestroyPictureTextures();
	ScrollTexture->Release();
	ScrollTexture = NULL;
	ScrollMaterial->texture = NULL;
	ScrollMaterial = NULL;
}

void ChallengeRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	ScrollTexture = LH3DTexture::Create((void*)CHALLENGE_ROOM_SCROLL_TEXTURE_PATH,
	                                    LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	ScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollTexture);
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_Scroll_Challenge", submeshNames->Names[submeshIndex].Name))
		{
			ScrollSubMesh = &submeshNames->Names[submeshIndex];
			break;
		}
	}
	MakeScrollText(0);
}

void ChallengeRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	ButtonHighlighted = false;
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CHALLENGE && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void ChallengeRoom::Update()
{
	PictureRoomBase::Update();
	if (StartPending && Temple::FadeCount)
	{
		GGame::g_game->LeaveInsideCitadel();
		StartPending = false;
		PendingChallenge->StartScript(1);
	}
}

void ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
}

void ChallengeRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	PictureRoomBase::UpdateKeyboard(key, modifiers);
}

void ChallengeRoom::ChallengeFramesSilverGet(CallbackData& data, unsigned long index)
{
	TempleChallenge* challenge = GetChallengeAtPosition(index);
	data.Visible = challenge != NULL && challenge->Type == 0;
}

void ChallengeRoom::ChallengeFramesGoldGet(CallbackData& data, unsigned long index)
{
	TempleChallenge* challenge = GetChallengeAtPosition(index);
	data.Visible = challenge != NULL && challenge->Type != 0;
}

static void StartFade()
{
	Temple::FadeColour.a = 0;
	Temple::FadeColour.r = (CHALLENGE_ROOM_START_FADE_COLOUR >> 16) & 0xff;
	Temple::FadeColour.g = (CHALLENGE_ROOM_START_FADE_COLOUR >> 8) & 0xff;
	Temple::FadeColour.b = CHALLENGE_ROOM_START_FADE_COLOUR & 0xff;
	Temple::FadeTarget = 1.0f;
	Temple::FadeLevel = 0.0f;
	Temple::FadeCount = 0;
}

void ChallengeRoom::ChallengeButtonsSet(CallbackData& data, unsigned long index)
{
	TempleChallenge* challenge = GetChallengeAtPosition(index);
	PendingChallenge = challenge;
	if (challenge->GetSuccess() != CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS)
	{
		StartPending = true;
		StartFade();
		GGlobal::Global.audio->PlaySoundEffect(
			NULL, (GetTickCount() & CHALLENGE_ROOM_START_SAMPLE_MASK) + CHALLENGE_ROOM_START_SAMPLE_FIRST,
			CHALLENGE_ROOM_START_SAMPLE_PLAY_TYPE, 0, 0, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
}

void ChallengeRoom::ChallengeButtonsGet(CallbackData& data, unsigned long index)
{
	TempleChallenge* challenge = GetChallengeAtPosition(index);
	if (challenge == NULL || challenge->GetSuccess() == CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS)
	{
		data.Visible = false;
		return;
	}
	data.Visible = true;
	if (data.Highlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_45;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		ButtonHighlighted = true;
	}
}

unsigned long ChallengeRoom::GetNumOfChallenges()
{
	return Challenges.count;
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
		if (node->payload->IsComplete())
		{
			completed++;
		}
	}
	return completed;
}

TempleChallenge* ChallengeRoom::GetChallengeAtPosition(unsigned long position)
{
	return Challenges.GetAtPosition(position);
}

bool32_t ChallengeRoom::CreateChallengeFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

bool32_t ChallengeRoom::CopyChallengeFiles(char* from, char* to)
{
	bool32_t copied = true;
	for (uint32_t i = 0; i < CHALLENGE_ROOM_HI_RES_PICTURE_COUNT; i++)
	{
		char fileName[MAX_PATH];
		char source[MAX_PATH];
		char destination[MAX_PATH];
		sprintf(fileName, CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT, static_cast<int>(i));
		sprintf(source, "%s\\%s", from, fileName);
		sprintf(destination, "%s\\%s", to, fileName);
		if (!CopyFileA(source, destination, false))
		{
			copied = false;
		}
	}
	for (uint32_t i = 0; i < CHALLENGE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		char fileName[MAX_PATH];
		char source[MAX_PATH];
		char destination[MAX_PATH];
		sprintf(fileName, CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT, static_cast<int>(i));
		sprintf(source, "%s\\%s", from, fileName);
		sprintf(destination, "%s\\%s", to, fileName);
		if (!CopyFileA(source, destination, false))
		{
			copied = false;
		}
	}
	return copied;
}

bool ChallengeRoom::StartScript(unsigned long challenge_id)
{
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload != NULL && node->payload->Id == challenge_id)
		{
			node->payload->StartScript(0);
			return true;
		}
	}
	return false;
}

void ChallengeRoom::ChallengeSave(GameOSFile& file)
{
	uint32_t count = Challenges.count;
	file.WriteIt(count);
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
		TempleChallenge* challenge = NEW(3049) TempleChallenge(file);
		if (challenge != NULL)
		{
			Challenges.AddToEnd(challenge);
		}
	}
}

void ChallengeRoom::ChallengeClear()
{
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		Challenges.GetAtPosition(i)->ReleaseThingReferences();
	}
	Challenges.DeleteAll();
}

static InnerCamera* GetActiveCamera()
{
	return GGame::g_game->temple->ActiveRoom->camera;
}

static InnerCamera* GetChallengeCamera()
{
	return GGame::g_game->temple->rooms[TEMPLE_ROOM_CHALLENGE]->camera;
}

static void SetToolTip(BINDABLE_ACTIONS action, unsigned long text, KEYALIGN align)
{
	TempleRoom::ToolTipAction = action;
	TempleRoom::ToolTipText = text;
	TempleRoom::ToolTipAlign = align;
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
	return PictureMaterials[index / CHALLENGE_ROOM_LO_RES_PICTURES_PER_FILE];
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
			                          data.Success, data.Alignment, data.Position, data.Focus, count, values, types);
		if (challenge != NULL)
		{
			challenge->Type = data.Type;
			Challenges.AddToEnd(challenge);
		}
		return;
	}
	challenge->ReleaseThingReferences();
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

// BW1W120 007821f0 BW1M119 011bc4a0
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
		uint32_t turns = challenge->IsComplete() ? challenge->CompletedTurn - challenge->StartTurn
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
