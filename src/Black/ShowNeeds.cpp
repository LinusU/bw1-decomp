#include "ShowNeeds.h"

#include "GameThingWithPos.h"
#include "ShowNeedsInfo.h"
#include "CreatureInfo.h"
#include "GameOSFile.h"
#include "ShowNeedsVisuals.h"

#define SHOW_NEEDS_VISUALS_COUNT 3

GShowNeedsInfo GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_LAST];

// BW1W120 00719a80 BW1M119 0114e240
GShowNeedsInfo::~GShowNeedsInfo() {}


GPlayer* ShowNeeds::GetPlayer()
{
	if (thing.Get() != NULL)
	{
		return thing.Get()->GetPlayer();
	}
	return NULL;
}

GBaseInfo* GShowNeedsInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SHOW_NEEDS_INFO_LAST;
	return Infos;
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

// BW1W120 0071a410 BW1M119 0114cdb0
void ShowNeedsVisuals::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
}
