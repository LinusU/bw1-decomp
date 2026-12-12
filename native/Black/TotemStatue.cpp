// Native implementation of the town totem statue that upstream has not decompiled yet.
#include <Black/TotemStatue.h>

#include <Black/Audio.h>
#include <Black/Game3DObject.h>
#include <Black/Global.h>
#include <Black/Landscape.h>
#include <Black/Player.h>
#include <Black/SoundTag.h>
#include <Black/TotemStatueInfo.h>
#include <Black/Town.h>
#include <Black/TownCentre.h>
#include <Black/Utils.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include <float.h>
#include <math.h>

// How long, in game turns, the statue takes to rise or sink across the whole worship range.
static const float TOTEM_STATUE_ZOOM_TURNS_PER_PERCENTAGE = 5200.0f;
static const float TOTEM_STATUE_MIN_ZOOM_TURNS = 0.001f;

static MapCoords GetTotemCoords(TownCentre* town_centre)
{
	MapCoords coords;
	town_centre->GetTotemPos(&coords);
	return coords;
}

// BW1W120 00737b20 BW1M119 0154f2c0
TotemStatue::TotemStatue(TownCentre* tc, const GTotemStatueInfo* info)
	: MultiMapFixed(GetTotemCoords(tc), info, tc->GetYAngle(), tc->GetScale(), 1.0f,
	                (tc->FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
{
	town_centre = tc;
	zoomer.SetPosition(WorshipSpeed);
	field_0x98 = 0;
	field_0xcc = 0;
	field_0xd0 = 0;
}

// BW1W120 00737bf0 BW1M119 0154f210
TotemStatue::~TotemStatue()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

// BW1W120 00737cc0 BW1M119 0154ec50
TotemStatue* TotemStatue::Create(TownCentre* town_centre)
{
	TRIBE_TYPE   tribe = town_centre->GetTribeType();
	TotemStatue* totem = NEW(104) TotemStatue(town_centre, &GTotemStatueInfo::Infos[tribe]);
	if (totem != NULL)
	{
		MapCoords coords;
		town_centre->GetTotemPos(&coords);
		totem->CallVirtualFunctionsForCreation(coords);
		totem->AddToPlayer();
	}
	return totem;
}

