#include "WayPoint.h"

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
