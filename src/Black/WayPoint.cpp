#include <stdio.h>
#include <string.h>
#include "WayPoint.h"
#include "Game.h"
#include "Setup.h"

inline uint32_t WayPoint::GetSaveType()
{
	return GAME_THING_TYPE_WAYPOINT;
}

inline char* WayPoint::GetDebugText()
{
	return "WayPoint:";
}

inline const char* WayPoint::GetText()
{
	return "WayPoint";
}

WayPoint::WayPoint(const MapCoords& coords) : GameThingWithPos(coords) {}

WayPoint::WayPoint() {}

WayPoint::~WayPoint() {}

WayPoint* WayPoint::Create(const MapCoords& coords)
{
	WayPoint* waypoint = NEW(38) WayPoint(coords);
	GGame::g_game->GameLists.waypoints.AddToFirst(waypoint);
	return waypoint;
}

void WayPoint::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.waypoints.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

bool32_t WayPoint::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char     text[200];
	char     coordText[100];
	bool32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords pos = Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_DRINK_WAYPOINT),
		        pos.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

void WayPoint::DeleteAll()
{
	GGame::g_game->GameLists.waypoints.ToBeDeletedAvailable();
}
