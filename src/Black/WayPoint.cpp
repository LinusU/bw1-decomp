#include "WayPoint.h"
#include "Game.h" /* For GGame::g_game */
#include "GameOSFile.h"
#include "Setup.h"                       /* For GSetup */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <stdio.h>                       /* For sprintf */
#include <string.h>                      /* For strlen */

WayPoint::WayPoint(const MapCoords& coords)
{
	Pos = coords;
}

uint32_t WayPoint::GetSaveType()
{
	return GAME_THING_TYPE_WAYPOINT;
}

char* WayPoint::GetDebugText()
{
	return "WayPoint:";
}

const char* WayPoint::GetText()
{
	return "WayPoint";
}

WayPoint::~WayPoint() {}

WayPoint::WayPoint() {}

WayPoint* WayPoint::Create(const MapCoords& coords)
{
	WayPoint* way_point = NEW(38) WayPoint(coords);
	GGame::g_game->GameLists.waypoints.AddToFirst(way_point);
	return way_point;
}

void WayPoint::ToBeDeleted(int param_1)
{
	GGame::g_game->GameLists.waypoints.Remove(this);
	GameThingWithPos::ToBeDeleted(param_1);
}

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
