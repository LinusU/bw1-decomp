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
	field_0x0 = 0;
	field_0x4 = 0;
	field_0x8 = 0;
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
	field_0x24 = 0;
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
