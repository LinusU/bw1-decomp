// Native implementation of the challenge room: its construction, challenge list, challenge saving and loading, and
// the room's per-frame virtuals. Drawing, the scroll text and the picture handlers are not recovered yet.
#include <Black/ChallengeRoom.h>

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>

#include <Black/Audio.h>
#include <Black/Camera.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/Global.h>
#include <Black/HelpText.h>
#include <Black/Script.h>
#include <Black/Temple.h>
#include <Black/ControlMap.h>
#include <Black/WorldRoom.h>
#include <Black/WorldRoomCamera.h>

#define CHALLENGE_ROOM_PICTURE_TEXTURE_FLAGS    LH3D_TEXTURE_TYPE_FILE
#define CHALLENGE_ROOM_SCROLL_TEXTURE_PATH      "Data\\Textures\\ChallengeScroll.raw"
#define CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT    "screenshots_lores_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT    "screenshots_hires_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_PICTURE_COUNT     11
#define CHALLENGE_ROOM_LO_RES_PICTURE_COUNT     3
#define CHALLENGE_ROOM_ENGINE_PATH              "Data\\Citadel\\engine\\"
#define CHALLENGE_ROOM_MESH_PATH                "data\\citadel\\engine\\"
#define CHALLENGE_ROOM_START_FADE_COLOUR        0xffffff
#define CHALLENGE_ROOM_TEXTURE_PATH_LENGTH      MAX_PATH
#define CHALLENGE_ROOM_START_SAMPLE_PLAY_TYPE   3
#define CHALLENGE_ROOM_POSITION_X               87.0f
#define CHALLENGE_ROOM_POSITION_Z               (-87.0f)
#define CHALLENGE_ROOM_PICTURE_COMPLETE_SUCCESS 1.0f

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
