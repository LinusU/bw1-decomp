#include "WayPoint.h"
#include "Game.h"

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
