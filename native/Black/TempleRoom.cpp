// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/TempleRoom.h>

// BW1W120 00e36138
GatheringText* TempleRoom::ScrollFont;
// BW1W120 00c2a1bc
unsigned long TempleRoom::ScrollVisibleLines = 0x18;
// BW1W120 00e36120
bool32_t TempleRoom::NameScrollsUseAlternateAxis;
// BW1W120 00e36104
unsigned long TempleRoom::ScrollLineHeight = 0x100 / 0x18;

// BW1W120 00e360b8
LHPoint TempleHandUp(0.0f, 1.0f, 0.0f);
// BW1W120 00e360c8
LHPoint TempleHandPos;

#include <math.h>
#include <string.h>

#include <Black/InnerCamera.h>
#include <Black/SubOptionEntry.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/Citadel.h>
#include <Black/CitadelPeople.h>
#include <Black/DialogBoxBase.h>
#include <Black/FrontEnd.h>
#include <Black/HelpSystem.h>
#include <Black/Interface.h>
#include <Black/Player.h>
#include <Black/Script.h>
#include <Black/Temple.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <Black/alexmfc.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHFile/ver3.0/LHFile.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <chlasm/LHKeyBoard.h>

// BW1W120 00c2a1c0
BINDABLE_ACTIONS TempleRoom::ToolTipAction = (BINDABLE_ACTIONS)1;
// BW1W120 00c2a1c4
unsigned long TempleRoom::ToolTipText = 0xe77;
// BW1W120 00e36140
KEYALIGN TempleRoom::ToolTipAlign;

#define TEMPLE_ROOM_NAME_SIZE         0x20
#define TEMPLE_ROOM_HELD_DOUBLE_CLICK 2

InnerRoom::InnerRoom()
{
	Position.x = 0.0f;
	Position.y = 0.0f;
	Position.z = 0.0f;
	HasFloor = 1;
	Radius = 45.0f;
	FloorMesh = NULL;
	Mesh = NULL;
	FloorObject = NULL;
	Object = NULL;
	Glow = NULL;
	VolLights = NULL;
}

InnerCamera::InnerCamera()
{
	lh3dcamera = NULL;
	filename[0] = '\0';
}

// BW1W120 007989a0 BW1M119 01548160
TempleRoom::~TempleRoom()
{
	delete inner_room;
	if (camera != NULL)
	{
		delete camera;
	}
	for (int i = 0; i < NumControls; i++)
	{
		delete Controls[i];
	}
	delete[] Controls;
	delete[] ControlDrawData;
}

TempleRoom::TempleRoom(const char* name)
{
	ScrollFont = NULL;
	ToolTipAction = (BINDABLE_ACTIONS)1;
	ToolTipText = 0xe77;
	ToolTipAlign = (KEYALIGN)0;
	TempleHandPos = LHPoint(0.0f, 0.0f, 0.0f);
	TempleHandUp = LHPoint(0.0f, 1.0f, 0.0f);
	inner_room = NEW(118) InnerRoom;
	camera = NEW(119) InnerCamera;
	strncpy(this->name, name, TEMPLE_ROOM_NAME_SIZE - 1);
	this->name[TEMPLE_ROOM_NAME_SIZE - 1] = '\0';
	SelectedControl = -1;
	HitSubMesh = -1;
	field_0xd0 = LHPoint(0.0f, 0.0f, 0.0f);
	Controls = NULL;
	NumControls = 0;
	field_0x30 = 0;
	EngineInitialised = 0;
	field_0xdc = 0;
	ControlDrawData = NULL;
	field_0x38 = 1;
	camera->ExitMode = INNER_CAMERA_EXIT_MODE_TO_LAND_FROM_ROOM;
	MouseState = TEMPLE_ROOM_MOUSE_IDLE;
	FogMin = 60.0f;
	FogMax = 200.0f;
}

#include <stdlib.h>

#include <Black/SubOptionEntry.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>

static const char* const BUTTON_TAGS[] = {"LH_Button", "LH_Buttom", "LH_BUTTON"};
static const char* const PICTURE_TAGS[] = {"LH_Picture", "LH_PICTURE"};
static const char* const SCROLL_TAGS[] = {"LH_Scroll", "LH_SCROLL"};
#define CHECK_BOX_TAG        "LH_CheckBox"
#define CHECK_BOX_OFF_TAG    "_Unchecked"
#define CHECK_BOX_ON_TAG     "_Checked"
#define SLIDER_TAG           "LH_Slider"
#define SLIDER_TRACK_SUFFIX  "Track"
#define SLIDER_THUMB_SUFFIX  "Thumb"
#define TEXT_TAG             "LH_Text"
#define LIST_BOX_TAG         "LH_ListBox"
#define FRAME_TAG            "LH_FRAME"
#define SUB_MESH_NAME_FORMAT "%s%s"

static bool HasAnyTag(const char* name, const char* const* tags, int count)
{
	for (int i = 0; i < count; i++)
	{
		if (strstr(name, tags[i]) != NULL)
		{
			return true;
		}
	}
	return false;
}

int TempleRoom::FindSubMeshByName(SubmeshNameData* sub_mesh_names, const char* name)
{
	for (unsigned long index = 0; index < sub_mesh_names->Count; index++)
	{
		if (_stricmp(sub_mesh_names->Names[index].Name, name) == 0)
		{
			return index;
		}
	}
	return 0;
}

void TempleRoom::LoadOptionData(char* file_name, unsigned long count, int (**set_callbacks)(CallbackData&),
                                int (**get_callbacks)(CallbackData&), ControlDescriptionData* controls)
{
	LH3DMesh*        mesh = LH3DMesh::CreateFromHD(file_name, 0);
	SubmeshNameData* subMeshNames = NULL;
	if (mesh->flags & LH3D_MESH_FLAGS_CONTAINS_NAME_DATA)
	{
		subMeshNames = reinterpret_cast<SubmeshNameData*>(mesh->GetNameData());
	}
	Controls = NEW(222) SubOptionEntry* [count];
	for (unsigned long i = 0; i < count; i++)
	{
		const char*     controlName = controls[i].Name;
		OptionCallback  set = set_callbacks[i];
		OptionCallback  get = get_callbacks[i];
		SubOptionEntry* entry = NULL;
		if (HasAnyTag(controlName, BUTTON_TAGS, ARRAY_SIZE(BUTTON_TAGS)))
		{
			entry = NEW(232) SubOptionEntryButton(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		else if (strstr(controlName, CHECK_BOX_TAG))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			if (strstr(controlName, CHECK_BOX_OFF_TAG))
			{
				entry = NEW(244) SubOptionEntryCheckBoxUnChecked(set, get, subMesh);
			}
			else if (strstr(controlName, CHECK_BOX_ON_TAG))
			{
				entry = NEW(248) SubOptionEntryCheckBoxChecked(set, get, subMesh);
			}
		}
		else if (strstr(controlName, SLIDER_TAG))
		{
			char partName[0x40];
			sprintf(partName, SUB_MESH_NAME_FORMAT, controlName, SLIDER_TRACK_SUFFIX);
			int track = FindSubMeshByName(subMeshNames, partName);
			sprintf(partName, SUB_MESH_NAME_FORMAT, controlName, SLIDER_THUMB_SUFFIX);
			int thumb = FindSubMeshByName(subMeshNames, partName);
			entry = NEW(268) SubOptionEntrySlider(set, get, track, thumb);
		}
		else if (HasAnyTag(controlName, PICTURE_TAGS, ARRAY_SIZE(PICTURE_TAGS)))
		{
			entry = NEW(276) SubOptionEntryPicture(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		else if (HasAnyTag(controlName, SCROLL_TAGS, ARRAY_SIZE(SCROLL_TAGS)))
		{
			entry = NEW(284) SubOptionEntryScroll(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		else if (strstr(controlName, TEXT_TAG))
		{
			entry = NEW(292) SubOptionEntryText(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		else if (strstr(controlName, LIST_BOX_TAG))
		{
			entry = NEW(300) SubOptionEntryListBox(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		else if (strstr(controlName, FRAME_TAG))
		{
			entry = NEW(308) SubOptionEntryFrame(set, get, FindSubMeshByName(subMeshNames, controlName));
		}
		Controls[i] = entry;
	}
	NumControls = count;
	ControlDrawData = NEW(326) SubMeshDrawData[count];
	// Draw order follows the sub-mesh index.
	bool sorted;
	do
	{
		sorted = true;
		for (int i = 0; i + 1 < NumControls; i++)
		{
			if (Controls[i]->SubMesh > Controls[i + 1]->SubMesh)
			{
				SubOptionEntry* swap = Controls[i];
				Controls[i] = Controls[i + 1];
				Controls[i + 1] = swap;
				sorted = false;
			}
		}
	} while (!sorted);
	mesh->Release();
}

#define TEMPLE_ROOM_SCROLL_FRAMES       0x20
#define TEMPLE_ROOM_SCROLL_TEXTURE_SIZE 0x30000
#define TEMPLE_ROOM_SCROLL_TEXTURE      "Data\\Textures\\ChallengeScroll.raw"
#define TEMPLE_ROOM_HIGHLIGHT_TIME      500.0f
#define TEMPLE_ROOM_MILLISECONDS        0.001f
#define TEMPLE_ROOM_HAND_COLOUR         0xffe0e0e0
#define TEMPLE_ROOM_MAX_TEXT            0x1b58
#define TEMPLE_ROOM_END_TEXT            L"<E>"
#define TEMPLE_ROOM_NEW_LINE            L"<N>"

// BW1W120 00e3611c
bool TempleRoom::DrawHandPending;
// BW1W120 00e3610c
int TempleRoom::MouseHeld;
// BW1W120 00e36110
int TempleRoom::ScrollState;
// BW1W120 00e36118
int TempleRoom::PressedControl;
// BW1W120 00e36130
int TempleRoom::FrameCounter;
// BW1W120 00e36134
float TempleRoom::HighlightTime;
// BW1W120 00e360f8
LHPoint TempleRoom::HitUV;
// BW1W120 00e360d8
LHPoint TempleRoom::HandPosition;

// BW1W120 00e36124
static bool ScrollTextureLoaded;
// BW1W120 00e36114
static int ScrollOffset;
// BW1W120 00e060b8
static uint8_t ScrollTexturePixels[TEMPLE_ROOM_SCROLL_TEXTURE_SIZE];

// BW1W120 007989e0 BW1M119 01547fe0
void TempleRoom::InitEngine(char* mesh_name, char* floor_mesh_name, char* lights_name, char* camera_name)
{
	LHReleasedOSFile file;
	if (EngineInitialised)
	{
		return;
	}
	EngineInitialised = 1;
	inner_room->InitMesh(LHPoint(0.0f, 0.0f, 0.0f), mesh_name, floor_mesh_name);
	inner_room->InitLights(lights_name);
	camera->Init(camera_name);
	if (!ScrollTextureLoaded)
	{
		file.Open(TEMPLE_ROOM_SCROLL_TEXTURE, LH_FILE_READ_ONLY);
		file.Read(ScrollTexturePixels, TEMPLE_ROOM_SCROLL_TEXTURE_SIZE, NULL);
		file.Close();
		ScrollTextureLoaded = true;
	}
	MouseHeld = 0;
	ScrollState = 0;
	ScrollOffset = 0;
}

// BW1W120 00798990 BW1M119 01540910
void TempleRoom::InitEngine() {}

// BW1W120 00798af0 BW1M119 01547f50
void TempleRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		EngineInitialised = 0;
		inner_room->CloseLights();
		inner_room->CloseMesh();
		camera->Close();
	}
}

// BW1W120 0079a800 BW1M119 015453c0
void TempleRoom::OnEnterRoom()
{
	GScript::StopHelpScripts();
	HelpSystem* help = GGame::g_game->help_system;
	if (help != NULL && GGame::g_game->players[GGame::g_game->PlayerIndex].GetCitadel() == NULL && help->HelpSystemOn &&
	    help->WideScreen && HelpScriptName[0] != '\0')
	{
		Temple::StartTempleScript(HelpScriptName);
	}
}

// BW1W120 00799e60 BW1M119 015468c0
void TempleRoom::Update()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	FrameCounter++;
	if (FrameCounter > TEMPLE_ROOM_SCROLL_FRAMES)
	{
		FrameCounter = 0;
	}
	if (HighlightTime > 0.0f)
	{
		HighlightTime -= LH3DTech::g_delta_time;
		if (HighlightTime < 0.0f)
		{
			HighlightTime = 0.0f;
		}
	}
}

// BW1W120 00799f80 BW1M119 01546600
void TempleRoom::PreDraw()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	for (int i = 0; i < NumControls; i++)
	{
		Controls[i]->GetSubMeshData(ControlDrawData[i], i == SelectedControl, HitSubMesh == Controls[i]->SubMesh);
	}
}

// BW1W120 00799f50 BW1M119 01546700
void TempleRoom::PostToolTipProcess()
{
	uint32_t state = camera->State;
	if (state == INNER_CAMERA_STATE_INTRO || state == INNER_CAMERA_STATE_THROUGH_DOOR)
	{
		ToolTipAction = (BINDABLE_ACTIONS)-1;
		ToolTipText = 0;
		ToolTipAlign = (KEYALIGN)0;
	}
}

// BW1W120 0079a230 BW1M119 01546280
void TempleRoom::DrawAdditional(bool reflection)
{
	Citadel* citadel = GGame::g_game->MyPlayer()->GetCitadel();
	if (LH3DLevelOfDetail::g_citadellod.People && DrawHandPending && citadel != NULL && citadel->People != NULL)
	{
		citadel->People->Draw(reflection);
		InnerRoom::SetDoorMatrices();
	}
}

// BW1W120 00799ed0 BW1M119 015467c0
void TempleRoom::DrawHand()
{
	if (!DrawHandPending || Temple::MultiplayerCitadel)
	{
		return;
	}
	CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
	if (hand != NULL && !FrontEnd::CursorOn && !(LHSys::GetMouse().ImageMode & LH_MOUSE_IMAGE_TYPE_0x02))
	{
		hand->PrepareForDrawing();
		hand->DynamicShadow->SetColorSpecular(TEMPLE_ROOM_HAND_COLOUR, 0);
		hand->Draw();
	}
	DrawHandPending = false;
}

// BW1W120 00799fe0 BW1M119 01546340
void TempleRoom::Draw()
{
	CurrentHitSubMesh = inner_room->Draw(false, ControlDrawData, NumControls);
	LH3DMesh* mesh = inner_room->Mesh;
	if (mesh->IsContainsNameData() && CurrentHitSubMesh >= 0)
	{
		SubmeshName& name = ((SubmeshNameData*)mesh->GetNameData())->Names[CurrentHitSubMesh];
		HitUV.x = (LH3DMesh::g_local_point.x - name.BoxMin.x) / (name.BoxMax.x - name.BoxMin.x);
		HitUV.y = (LH3DMesh::g_local_point.y - name.BoxMin.y) / (name.BoxMax.y - name.BoxMin.y);
		HitUV.z = (LH3DMesh::g_local_point.z - name.BoxMin.z) / (name.BoxMax.z - name.BoxMin.z);
	}
	if (MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		if (HitSubMesh != CurrentHitSubMesh)
		{
			HighlightTime = TEMPLE_ROOM_HIGHLIGHT_TIME;
		}
		HitSubMesh = CurrentHitSubMesh;
	}
	field_0xd0 = LH3DMesh::g_local_point;
	TempleHandPos = LH3DMesh::g_world_point;
	LHCoord cursor = LHSys::TheSystem.mouse.Pos();
	float   hit_distance;
	float   hit_angle;
	float   hit_height;
	bool    on_floor;
	LHPoint hit_point;
	if (camera->RayCast(cursor.x, cursor.y, inner_room, &hit_distance, &hit_angle, &hit_height, &on_floor,
	                    &hit_point) &&
	    on_floor)
	{
		TempleHandPos = hit_point;
		TempleHandUp = camera->HitNormal;
	}
	HandPosition = TempleHandPos;
	DrawAdditional(false);
	inner_room->DrawGlow(false);
}

// BW1W120 0079a290 BW1M119 015461a0
void TempleRoom::TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	camera->TriggerIntro(snap, position, focus);
}

// BW1W120 0079a5a0 BW1M119 01545900
void TempleRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	if (SelectedControl != -1)
	{
		Controls[SelectedControl]->UpdateKeyboard(key, modifiers);
	}
}

// BW1W120 0079a5d0 BW1M119 01545880
void TempleRoom::SetCameraToLookAtSubMesh(uint32_t sub_mesh, float pitch, float yaw, float roll)
{
	camera->FocusOnSubMesh(inner_room->Mesh, sub_mesh, pitch, yaw, roll);
}

// BW1W120 0079a3a0 BW1M119 01545990
void TempleRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	int hovered = 0;
	field_0xdc = 0;
	if (MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		for (uint32_t i = 0; i < (uint32_t)NumControls; i++)
		{
			if (Controls[i]->SubMesh == HitSubMesh)
			{
				field_0xdc = 1;
				hovered = i;
			}
		}
	}
	else if (MouseState == TEMPLE_ROOM_MOUSE_ON_CONTROL)
	{
		Controls[PressedControl]->UpdateMouse(coord, message, HitSubMesh == CurrentHitSubMesh);
	}
	bool dialog_showing = false;
	if (SetupBox::GetCurrentActiveBox() != NULL && DialogBoxBase::LastShown != NULL &&
	    DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
	{
		dialog_showing = DialogBoxBase::LastShown->WantsMouseControl();
	}
	SetupBox::Showing = dialog_showing;
	bool        blocked = dialog_showing && SetupBox::GetCurrentActiveBox() != NULL;
	HelpSystem* help = GGame::g_game->help_system;
	if (help != NULL && help->WideScreen)
	{
		blocked = true;
	}
	int held = MouseHeld;
	if (blocked)
	{
		MouseHeld = 0;
		ScrollState = 0;
		MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		held = 0;
	}
	else if (help != NULL)
	{
		switch (message)
		{
		case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
		case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
			MouseHeld = 1;
			held = 1;
			if (field_0xdc)
			{
				if (Controls[hovered]->field_0xc)
				{
					MouseState = TEMPLE_ROOM_MOUSE_ON_CONTROL;
					PressedControl = hovered;
					Controls[hovered]->UpdateMouse(coord, message, field_0xdc);
				}
				SelectedControl = hovered;
			}
			else
			{
				MouseState = TEMPLE_ROOM_MOUSE_OFF_CONTROL;
			}
			break;
		case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
		case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
			MouseHeld = 0;
			held = 0;
			MouseState = TEMPLE_ROOM_MOUSE_IDLE;
			break;
		case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_DOUBLE_CLICK:
			held = TEMPLE_ROOM_HELD_DOUBLE_CLICK;
			break;
		default:
			break;
		}
	}
	camera->Update(inner_room, LH3DTech::g_delta_time * TEMPLE_ROOM_MILLISECONDS, held, blocked ? 0 : ScrollState,
	               coord, MouseState == TEMPLE_ROOM_MOUSE_OFF_CONTROL);
}

// BW1W120 0079a600 BW1M119 01545820
void TempleRoom::ClearText(wchar_t* text)
{
	UNICODE_sprintf(text, L"%s", L"");
}

// BW1W120 0079a620 BW1M119 015457c0
void TempleRoom::EndText(wchar_t* text)
{
	if (text != NULL)
	{
		wcscat(text, TEMPLE_ROOM_END_TEXT);
	}
}

// BW1W120 0079a640 BW1M119 01545710
void TempleRoom::AddNewLine(wchar_t* text)
{
	if (wcslen(text) + wcslen(TEMPLE_ROOM_NEW_LINE) < TEMPLE_ROOM_MAX_TEXT && text != NULL)
	{
		wcscat(text, TEMPLE_ROOM_NEW_LINE);
	}
}

// BW1W120 0079a680 BW1M119 015456b0
void TempleRoom::InitCommon()
{
	ScrollFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
}

// Finds, for each name, the sub mesh of the room that is named so; sub meshes that are missing stay at -1.
// BW1W120 00798350 BW1M119 01548850
void TempleRoom::InitNameScrolls(char** names, int count)
{
	SubmeshNameData* subMeshNames = NULL;
	if (inner_room->Mesh->flags & LH3D_MESH_FLAGS_CONTAINS_NAME_DATA)
	{
		subMeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	}
	for (int i = 0; i < count; i++)
	{
		NameScrollSubMeshes[i] = -1;
		if (subMeshNames == NULL)
		{
			continue;
		}
		for (unsigned long index = 0; index < subMeshNames->Count; index++)
		{
			if (_stricmp(names[i], subMeshNames->Names[index].Name) == 0)
			{
				NameScrollSubMeshes[i] = index;
				break;
			}
		}
	}
}

// BW1W120 0079a6a0 BW1M119 015455f0
long TempleRoom::FindProperTextOffset(unsigned long num_lines, long offset)
{
	if (offset < 0)
	{
		offset = 0;
	}
	unsigned long visibleHeight = ScrollLineHeight * ScrollVisibleLines;
	long          maxOffset = visibleHeight > num_lines ? 0 : num_lines - visibleHeight;
	if (offset > maxOffset)
	{
		offset = maxOffset;
	}
	return offset;
}

#define TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH      256
#define TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS     0x10000
#define TEMPLE_ROOM_SCROLL_TEXT_LINE_LENGTH   64
#define TEMPLE_ROOM_SCROLL_TEXT_ASPECT        1.75f
#define TEMPLE_ROOM_SCROLL_TEXT_AREA_WIDTH    237.0f
#define TEMPLE_ROOM_SCROLL_TEXT_AREA_HEIGHT   255.0f
#define TEMPLE_ROOM_SCROLL_TEXT_SHADOW_COLOUR 0xf000
#define TEMPLE_ROOM_SCROLL_TEXT_COLOUR        0xfff0
#define TEMPLE_ROOM_SCROLL_TEXT_Z             -0.7f
#define TEMPLE_ROOM_SCROLL_TEXT_AXIS_X        2
#define TEMPLE_ROOM_SCROLL_TEXT_AXIS_Y        1
#define TEMPLE_ROOM_SCROLL_CENTRE             128.0f
#define TEMPLE_ROOM_SCROLL_MARKUP_GESTURE     0xf8ff
#define TEMPLE_ROOM_SCROLL_MARKUP_KEY         0xf900

// BW1W120 00e3612c
static unsigned long ScrollLineCounter;
// BW1W120 00e06038
static wchar_t ScrollLine[TEMPLE_ROOM_SCROLL_TEXT_LINE_LENGTH];

// BW1W120 0079a2c0
static void ResetScrollTexture(LH3DTexture* texture, unsigned long offset);
// BW1W120 00799df0
static wchar_t* NextScrollLine(wchar_t* text);

// BW1W120 0079a2c0
static void ResetScrollTexture(LH3DTexture* texture, unsigned long offset)
{
	unsigned long rows = (offset & 0xff) * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH;
	uint16_t*     pixels = texture->GetSRamTex()->Lock256x256(false);
	uint16_t*     destination = pixels;
	for (unsigned long i = rows; i < TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS; i++)
	{
		const uint8_t* source = &ScrollTexturePixels[i * 3];
		*destination++ = 0xf000 | ((source[0] & 0xf0) << 4) | (source[1] & 0xf0) | (source[2] >> 4);
	}
	for (unsigned long i = 0; i < rows; i++)
	{
		const uint8_t* source = &ScrollTexturePixels[i * 3];
		*destination++ = 0xf000 | ((source[0] & 0xf0) << 4) | (source[1] & 0xf0) | (source[2] >> 4);
	}
	texture->GetSRamTex()->UnlockLock256x256();
}

// BW1W120 00799df0
static wchar_t* NextScrollLine(wchar_t* text)
{
	for (int i = 0; i < TEMPLE_ROOM_SCROLL_TEXT_LINE_LENGTH; i++)
	{
		if (text[i] != '<')
		{
			continue;
		}
		if (text[i + 1] == 'E')
		{
			wcsncpy(ScrollLine, text, i);
			return NULL;
		}
		if (text[i + 1] == 'N')
		{
			wcsncpy(ScrollLine, text, i);
			ScrollLineCounter++;
			return &text[i + wcslen(TEMPLE_ROOM_NEW_LINE)];
		}
	}
	return NULL;
}

// BW1W120 007991c0 BW1M119 015469c0
unsigned long TempleRoom::FormatTextureForScroll(LH3DTexture* texture, GatheringText* font, wchar_t* text,
                                                 unsigned long offset, SubmeshName* sub_mesh)
{
	unsigned long lineOffset = offset / ScrollLineHeight;
	ResetScrollTexture(texture, offset);
	uint16_t* pixels = texture->GetSRamTex()->Lock256x256(false);
	ScrollLineCounter = 0;
	LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;
	LHMatrix matrix;
	float    widthScale = 0.0f;
	float    heightScale = 0.0f;
	if (sub_mesh != NULL)
	{
		matrix = sub_mesh->Transform;
		LHPoint high = sub_mesh->BoxMax;
		LHPoint low = sub_mesh->BoxMin;
		LHPoint worldHigh(high.x * matrix._11 + high.y * matrix._21 + high.z * matrix._31 + matrix._41,
		                  high.x * matrix._12 + high.y * matrix._22 + high.z * matrix._32 + matrix._42,
		                  high.x * matrix._13 + high.y * matrix._23 + high.z * matrix._33 + matrix._43);
		LHPoint worldLow(low.x * matrix._11 + low.y * matrix._21 + low.z * matrix._31 + matrix._41,
		                 low.x * matrix._12 + low.y * matrix._22 + low.z * matrix._32 + matrix._42,
		                 low.x * matrix._13 + low.y * matrix._23 + low.z * matrix._33 + matrix._43);
		matrix._41 = (worldHigh.x + worldLow.x) * 0.5f;
		matrix._42 = (worldHigh.y + worldLow.y) * 0.5f;
		matrix._43 = (worldHigh.z + worldLow.z) * 0.5f;
		LHMatrix normalised = sub_mesh->Transform;
		normalised.NormaliseMatrixOnly();
		LHMatrix inverse;
		inverse.SetInverse(normalised);
		float highY = worldHigh.x * inverse._12 + worldHigh.y * inverse._22 + worldHigh.z * inverse._32 + inverse._42;
		float highZ = worldHigh.x * inverse._13 + worldHigh.y * inverse._23 + worldHigh.z * inverse._33 + inverse._43;
		float lowY = worldLow.x * inverse._12 + worldLow.y * inverse._22 + worldLow.z * inverse._32 + inverse._42;
		float lowZ = worldLow.x * inverse._13 + worldLow.y * inverse._23 + worldLow.z * inverse._33 + inverse._43;
		matrix._21 = -matrix._21;
		matrix._22 = -matrix._22;
		matrix._23 = -matrix._23;
		matrix._31 = -matrix._31;
		matrix._32 = -matrix._32;
		matrix._33 = -matrix._33;
		widthScale = fabsf(highZ - lowZ) / (TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH /
		                                    TEMPLE_ROOM_SCROLL_TEXT_AREA_WIDTH);
		heightScale = fabsf(highY - lowY) / (TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH /
		                                     TEMPLE_ROOM_SCROLL_TEXT_AREA_HEIGHT);
	}
	float    row = 0.0f;
	wchar_t* next = text;
	memset(ScrollLine, 0, sizeof(ScrollLine));
	while ((next = NextScrollLine(next)) != NULL)
	{
		float lineHeight = (float)ScrollLineHeight;
		if (ScrollLine[0] == TEMPLE_ROOM_SCROLL_MARKUP_GESTURE || ScrollLine[0] == TEMPLE_ROOM_SCROLL_MARKUP_KEY)
		{
			if (ScrollLineCounter > lineOffset)
			{
				row += 1.0f;
			}
			memset(ScrollLine, 0, sizeof(ScrollLine));
			continue;
		}
		float width = font->GetStringWidth(ScrollLine, wcslen(ScrollLine), lineHeight) * TEMPLE_ROOM_SCROLL_TEXT_ASPECT;
		float left = (TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH - width) * 0.5f;
		if (ScrollLineCounter > lineOffset)
		{
			float y = lineHeight * row - (float)(offset % ScrollLineHeight);
			if (sub_mesh == NULL)
			{
				font->DrawText2Texture(pixels, TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH, ScrollLine, wcslen(ScrollLine),
				                       left + 1.0f, y + 1.0f, lineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT,
				                       TEMPLE_ROOM_SCROLL_TEXT_SHADOW_COLOUR);
				font->DrawText2Texture(pixels, TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH, ScrollLine, wcslen(ScrollLine), left,
				                       y, lineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT, TEMPLE_ROOM_SCROLL_TEXT_COLOUR);
			}
			else if (-lineHeight <= y && y <= TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH)
			{
				float     aspect = widthScale * TEMPLE_ROOM_SCROLL_TEXT_ASPECT / heightScale;
				float     top = (y - TEMPLE_ROOM_SCROLL_CENTRE) * heightScale;
				float     leftOffset = left - TEMPLE_ROOM_SCROLL_CENTRE;
				LH3DColor shadow(0, 0, 0, 0xff);
				LH3DColor colour(0xff, 0xff, 0xff, 0xff);
				font->DrawTextRawOriented(matrix, TEMPLE_ROOM_SCROLL_TEXT_AXIS_X, TEMPLE_ROOM_SCROLL_TEXT_AXIS_Y,
				                          ScrollLine, wcslen(ScrollLine), (leftOffset + 1.0f) * widthScale,
				                          top + heightScale, TEMPLE_ROOM_SCROLL_TEXT_Z, lineHeight * heightScale,
				                          aspect, &shadow, true, NULL);
				font->DrawTextRawOriented(matrix, TEMPLE_ROOM_SCROLL_TEXT_AXIS_X, TEMPLE_ROOM_SCROLL_TEXT_AXIS_Y,
				                          ScrollLine, wcslen(ScrollLine), leftOffset * widthScale, top,
				                          TEMPLE_ROOM_SCROLL_TEXT_Z, lineHeight * heightScale, aspect, &colour, true,
				                          NULL);
			}
			row += 1.0f;
		}
		memset(ScrollLine, 0, sizeof(ScrollLine));
	}
	texture->GetSRamTex()->UnlockLock256x256();
	return ScrollLineCounter * ScrollLineHeight;
}

#define TEMPLE_ROOM_NAME_SCROLL_PULSE_SPEED      0.006135923f
#define TEMPLE_ROOM_NAME_SCROLL_PULSE_AMPLITUDE  24.0
#define TEMPLE_ROOM_NAME_SCROLL_PULSE_BASE       230.0
#define TEMPLE_ROOM_NAME_SCROLL_PULSE_MASK       0x3ff
#define TEMPLE_ROOM_NAME_SCROLL_ALPHA_DIVISOR    4
#define TEMPLE_ROOM_NAME_SCROLL_TEXT_SIZE        2.1f
#define TEMPLE_ROOM_NAME_SCROLL_TEXT_SCALE       0.8f
#define TEMPLE_ROOM_NAME_SCROLL_WIDTH_SCALE      0.8f
#define TEMPLE_ROOM_NAME_SCROLL_SHADOW_OFFSET    0.21f
#define TEMPLE_ROOM_NAME_SCROLL_SHADOW_Z         -0.4f
#define TEMPLE_ROOM_NAME_SCROLL_TEXT_Z           -0.6f
#define TEMPLE_ROOM_NAME_SCROLL_AXIS_X           1
#define TEMPLE_ROOM_NAME_SCROLL_ALTERNATE_AXIS_X 0
#define TEMPLE_ROOM_NAME_SCROLL_AXIS_Y           2
#define TEMPLE_ROOM_NAME_SCROLL_DEFAULT_RED      0xc8
#define TEMPLE_ROOM_NAME_SCROLL_DEFAULT_GREEN    0xc8
#define TEMPLE_ROOM_NAME_SCROLL_DEFAULT_BLUE     0x32

// BW1W120 00798430 BW1M119 015483d0
void TempleRoom::DrawNameScrolls(int count, int fade, int highlighted, wchar_t** names, unsigned long (*colours)[3],
                                 float param_6, float param_7)
{
	GatheringText*   font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	LH3DMesh*        mesh = inner_room->Mesh;
	SubmeshNameData* subMeshNames = NULL;
	if (mesh->flags & LH3D_MESH_FLAGS_CONTAINS_NAME_DATA)
	{
		subMeshNames = reinterpret_cast<SubmeshNameData*>(mesh->GetNameData());
	}
	LH3DMaterial::g_list_render_func = LH3DMaterial::g_list_render_func_global_alpha;
	int axisX = NameScrollsUseAlternateAxis ? TEMPLE_ROOM_NAME_SCROLL_ALTERNATE_AXIS_X : TEMPLE_ROOM_NAME_SCROLL_AXIS_X;
	uint8_t pulse = (uint8_t)(int)(sin((float)(GetTickCount() & TEMPLE_ROOM_NAME_SCROLL_PULSE_MASK) *
	                                   TEMPLE_ROOM_NAME_SCROLL_PULSE_SPEED) *
	                                   TEMPLE_ROOM_NAME_SCROLL_PULSE_AMPLITUDE +
	                               TEMPLE_ROOM_NAME_SCROLL_PULSE_BASE);
	if (fade != 0 && subMeshNames != NULL)
	{
		uint8_t alpha = (uint8_t)(fade / TEMPLE_ROOM_NAME_SCROLL_ALPHA_DIVISOR);
		for (int i = 0; i < count; i++)
		{
			if (NameScrollSubMeshes[i] < 0)
			{
				continue;
			}
			SubmeshName& subMesh = subMeshNames->Names[NameScrollSubMeshes[i]];
			wchar_t*     name = names[i];
			LHMatrix     matrix = subMesh.Transform;
			LHPoint centre((subMesh.BoxMin.x + subMesh.BoxMax.x) * 0.5f, (subMesh.BoxMin.y + subMesh.BoxMax.y) * 0.5f,
			               (subMesh.BoxMin.z + subMesh.BoxMax.z) * 0.5f);
			LHPoint world(centre.x * matrix._11 + centre.y * matrix._21 + centre.z * matrix._31 + matrix._41,
			              centre.x * matrix._12 + centre.y * matrix._22 + centre.z * matrix._32 + matrix._42,
			              centre.x * matrix._13 + centre.y * matrix._23 + centre.z * matrix._33 + matrix._43);
			matrix.NormaliseMatrixOnly();
			matrix._21 = -matrix._21;
			matrix._22 = -matrix._22;
			matrix._23 = -matrix._23;
			matrix._41 = world.x;
			matrix._42 = world.y;
			matrix._43 = world.z;
			float size = param_6 * TEMPLE_ROOM_NAME_SCROLL_TEXT_SIZE;
			float width =
				font->GetStringWidth(name, wcslen(name), size) * param_7 * TEMPLE_ROOM_NAME_SCROLL_WIDTH_SCALE;
			float     scale = param_7 * TEMPLE_ROOM_NAME_SCROLL_TEXT_SCALE;
			float     x = width * -0.5f;
			float     y = size * -0.5f;
			LH3DColor shadow(0, 0, 0, alpha);
			font->DrawTextRawOriented(matrix, axisX, TEMPLE_ROOM_NAME_SCROLL_AXIS_Y, name, wcslen(name), x,
			                          y - param_6 * TEMPLE_ROOM_NAME_SCROLL_SHADOW_OFFSET,
			                          TEMPLE_ROOM_NAME_SCROLL_SHADOW_Z, size, scale, &shadow, true, NULL);
			LH3DColor colour(TEMPLE_ROOM_NAME_SCROLL_DEFAULT_RED, TEMPLE_ROOM_NAME_SCROLL_DEFAULT_GREEN,
			                 TEMPLE_ROOM_NAME_SCROLL_DEFAULT_BLUE, alpha);
			if (highlighted == i)
			{
				colour = LH3DColor(pulse, pulse, pulse, alpha);
			}
			else if (colours != NULL)
			{
				colour = LH3DColor((uint8_t)colours[i][0], (uint8_t)colours[i][1], (uint8_t)colours[i][2], alpha);
			}
			font->DrawTextRawOriented(matrix, axisX, TEMPLE_ROOM_NAME_SCROLL_AXIS_Y, name, wcslen(name), x, y,
			                          TEMPLE_ROOM_NAME_SCROLL_TEXT_Z, size, scale, &colour, true, NULL);
		}
	}
	LH3DMaterial::g_list_render_func = LH3DMaterial::g_list_render_func_normal;
}
