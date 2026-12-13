// Native, non-matching implementations of the ShowNeeds functions that upstream has not decompiled yet.
#include <Black/ShowNeeds.h>

#include <Lionhead/LH3DLib/development/LH3DColor.h>

#include <Black/GameOSFile.h>
#include <Black/GameThingWithPos.h>
#include <Black/MapCoords.h>
#include <Black/ShowNeedsVisuals.h>

#define SHOW_NEEDS_VISUALS_COUNT 3

// BW1W120 00719cf0 BW1M119 0114db00
bool32_t ShowNeeds::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&thing);
	file.ReadPtrArray((GameThing**)visuals);
	return true;
}

// BW1W120 00719cb0 BW1M119 0114dba0
bool32_t ShowNeeds::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)thing.Get());
	file.WritePtrArray((GameThing**)visuals, SHOW_NEEDS_VISUALS_COUNT);
	return true;
}

// BW1W120 0071a320 BW1M119 0114ce20
bool32_t ShowNeedsVisuals::Load(GameOSFile& file)
{
	if (!Object::Load(file))
	{
		return false;
	}
	file.ReadIt(field_0x54);
	file.ReadIt(Scale);
	file.ReadPtr((GameThing**)&game_thing);
	file.ReadIt(field_0x5c);
	return true;
}

// BW1W120 0071a230 BW1M119 0114cfa0
bool32_t ShowNeedsVisuals::Save(GameOSFile& file)
{
	if (!Object::Save(file))
	{
		return false;
	}
	file.WriteIt(field_0x54);
	file.WriteIt(Scale);
	file.WritePtr(game_thing.Get());
	file.WriteIt(field_0x5c);
	return true;
}

// BW1W120 0071a410 BW1M119 0114cdb0
void ShowNeedsVisuals::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
}
