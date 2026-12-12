// Native implementation of the drink waypoints that upstream has not decompiled yet.
#include <Black/WayPoint.h>

#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/Setup.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <stdio.h>
#include <string.h>

#define WAY_POINT_ALLOCATION_LINE 38

// BW1W120 00770b70 BW1M119 01167f50
WayPoint::WayPoint() {}

// BW1W120 00770ad0 BW1M119 inlined
WayPoint::WayPoint(const MapCoords& coords)
{
	Pos = coords;
}

// BW1W120 00770bc0 BW1M119 01167dd0
WayPoint* WayPoint::Create(const MapCoords& coords)
{
	WayPoint* way_point = NEW(WAY_POINT_ALLOCATION_LINE) WayPoint(coords);
	GGame::g_game->GameLists.waypoints.AddToFirst(way_point);
	return way_point;
}

// BW1W120 00770c00 BW1M119 01167c40
void WayPoint::ToBeDeleted(int param_1)
{
	GGame::g_game->GameLists.waypoints.Remove(this);
	GameThingWithPos::ToBeDeleted(param_1);
}

// BW1W120 00770c60 BW1M119 01167b20
void WayPoint::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coord_text[200];
	if (CheckAndSetSaved())
	{
		MapCoords pos = Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_DRINK_WAYPOINT),
		        pos.ConvertToText(coord_text));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
}
