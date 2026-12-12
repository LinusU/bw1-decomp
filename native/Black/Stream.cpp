// Native implementation of the river streams that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/MapCoords.h>
#include <Black/Stream.h>
#include <Black/Utils.h>

namespace
{
const float STREAM_UNITS_PER_METRE = MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL;
}

// BW1W120 00733ac0 BW1M119 0115d3e0
GStream::GStream(unsigned long id)
{
	ID = id;
	next.Set(GGame::g_game->GameLists.streams.head);
	GGame::g_game->GameLists.streams.head = this;
	GGame::g_game->GameLists.streams.count++;
}

// BW1W120 00733b10 BW1M119 0115d090
void GStream::ToBeDeleted(int delete_now)
{
	GStreamPoint* point = Points.head;
	while (point != NULL)
	{
		GStreamPoint* following = point->next;
		delete point;
		point = following;
	}
	Points.Clear();

	LHListHead<GStream>& streams = GGame::g_game->GameLists.streams;
	if (streams.head == this)
	{
		streams.head = next;
	}
	else
	{
		GStream* previous = streams.head;
		while (previous != NULL && previous->next != this)
		{
			previous = previous->next;
		}
		if (previous == NULL)
		{
			GameThing::ToBeDeleted(delete_now);
			return;
		}
		previous->next = next;
	}
	streams.count--;
	next = NULL;
	GameThing::ToBeDeleted(delete_now);
}

// BW1W120 00733b90 BW1M119 0115cf20
void GStream::AddPoint(LHPoint point)
{
	GStreamPoint* added = NEW(45) GStreamPoint(point);
	GStreamPoint* last = Points.head;
	if (last == NULL)
	{
		Points.head = added;
	}
	else
	{
		while (last->next != NULL)
		{
			last = last->next;
		}
		last->next = added;
	}
	added->next = NULL;
	Points.count++;
}

// BW1W120 00733d30 BW1M119 0115ca60
bool32_t GStream::FindNearestPosTo(MapCoords& pos, MapCoords& nearest_pos, float max_distance)
{
	LHPoint  here((float)pos.x / STREAM_UNITS_PER_METRE, pos.altitude + LH3DIsland::GetAltitude(pos),
	              (float)pos.z / STREAM_UNITS_PER_METRE);
	GStream* nearest = NULL;
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		for (GStreamPoint* point = stream->Points.head; point != NULL; point = point->next)
		{
			float distance = GUtils::GetDistance(point->Pos, here);
			if (distance < max_distance)
			{
				max_distance = distance;
				nearest_pos.x = (LH3DMapCoordsFull)(point->Pos.x * STREAM_UNITS_PER_METRE);
				nearest_pos.z = (LH3DMapCoordsFull)(point->Pos.z * STREAM_UNITS_PER_METRE);
				LH3DMapCoords ground;
				ground.x = (LH3DMapCoordsFull)(point->Pos.x * STREAM_UNITS_PER_METRE);
				ground.z = (LH3DMapCoordsFull)(point->Pos.z * STREAM_UNITS_PER_METRE);
				ground.altitude = 0.0f;
				nearest_pos.altitude = point->Pos.y - LH3DIsland::GetAltitude(ground);
				nearest = stream;
			}
		}
	}
	return nearest != NULL;
}
