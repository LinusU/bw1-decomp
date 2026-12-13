// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/TempleRoom.h>

// BW1W120 00e36138
GatheringText* TempleRoom::ScrollFont;

// BW1W120 00e360b8
LHPoint TempleHandUp(0.0f, 1.0f, 0.0f);
// BW1W120 00e360c8
LHPoint TempleHandPos;

#include <string.h>

#include <Black/InnerCamera.h>
#include <Black/SubOptionEntry.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

// BW1W120 00c2a1c0
BINDABLE_ACTIONS TempleRoom::ToolTipAction = (BINDABLE_ACTIONS)1;
// BW1W120 00c2a1c4
unsigned long TempleRoom::ToolTipText = 0xe77;
// BW1W120 00e36140
KEYALIGN TempleRoom::ToolTipAlign;

#define TEMPLE_ROOM_NAME_SIZE 0x20

InnerRoom::InnerRoom()
{
	Position.x = 0.0f;
	Position.y = 0.0f;
	Position.z = 0.0f;
	field_0x10 = 1;
	field_0xc = 45.0f;
	field_0x1c = 0;
	Mesh = NULL;
	field_0x20 = 0;
	Object = NULL;
	Glow = NULL;
	field_0x28 = 0;
}

InnerCamera::InnerCamera()
{
	lh3dcamera = NULL;
	filename[0] = '\0';
}

// BW1W120 007989a0 BW1M119 01548160
TempleRoom::~TempleRoom()
{
	if (inner_room != NULL)
	{
		if (inner_room->Mesh != NULL)
		{
			inner_room->Mesh->Release();
		}
		if (inner_room->Object != NULL)
		{
			inner_room->Object->Release();
		}
		inner_room->Mesh = NULL;
		inner_room->Object = NULL;
		delete inner_room;
	}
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
	field_0x34 = -1;
	field_0xc8 = -1;
	field_0xd0 = LHPoint(0.0f, 0.0f, 0.0f);
	Controls = NULL;
	NumControls = 0;
	field_0x30 = 0;
	EngineInitialised = 0;
	field_0xdc = 0;
	ControlDrawData = NULL;
	field_0x38 = 1;
	camera->field_0x128 = 2;
	People = NULL;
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
