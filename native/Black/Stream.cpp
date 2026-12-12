// Native implementation of the river streams that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/MapCoords.h>
#include <Black/Script.h>
#include <Black/Setup.h>
#include <Black/Stream.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace
{
const float STREAM_UNITS_PER_METRE = MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL;

const int STREAM_POINT_LOAD_LINE = 244;

// Length in metres of the river mesh, which is stretched along each segment of a stream.
const float RIVER_MESH_LENGTH = 30.0f;

const char* const RIVER_MESH_PATH = "data\\river.l3d";
const char* const RIVER_BANK_MESH_PATH = "data\\river2.l3d";

// Index of the next stream to be saved, so that the script can refer back to it.
uint32_t SavedStreamIndex;

// Paints the river onto the landscape, a pair of footprints for every segment of the stream.
// BW1W120 007341e0 BW1M119 0115c1c0
void CreateRiver(LHPoint* points, int count)
{
	static LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
	static LH3DMesh*   river = LH3DMesh::CreateFromHD((char*)RIVER_MESH_PATH, false);
	static LH3DMesh*   river_bank = LH3DMesh::CreateFromHD((char*)RIVER_BANK_MESH_PATH, false);

	for (int segment = 0; segment < count - 1; segment++)
	{
		LHPoint* from = &points[segment];
		LHPoint* to = &points[segment + 1];
		float    y_angle = LH3DMath::GetYAngle(from, to);
		float    dx = to->x - from->x;
		float    dy = to->y - from->y;
		float    dz = to->z - from->z;

		object->SetMesh(river, NULL, NULL);
		object->LH3DObject::SetPosition(*from, y_angle, 1.0f);
		float stretch = sqrtf(dx * dx + dy * dy + dz * dz) / RIVER_MESH_LENGTH;
		object->matrix._11 *= stretch;
		object->matrix._12 *= stretch;
		object->matrix._13 *= stretch;
		LH3DJustFootPrint* foot_print = LH3DJustFootPrint::Create(object);
		if (foot_print != NULL)
		{
			foot_print->UseAlpha = true;
		}
		object->SetMesh(river_bank, NULL, NULL);
		LH3DJustFootPrint::Create(object);
	}
}
} // namespace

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

// BW1W120 00733c90 BW1M119 0115cc60
void GStream::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	uint32_t count = 0;
	for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
	{
		count++;
	}
	SegmentCount = count - 1;
	LHPoint* points = (LHPoint*)malloc(count * sizeof(LHPoint));
	LHPoint* copy = points;
	for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
	{
		*copy++ = point->Pos;
	}
	CreateRiver(points, count);
}

// BW1W120 00733ff0 BW1M119 0115c920
void GStream::CreateAll()
{
	MapCoords unused;
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->CallVirtualFunctionsForCreation(unused);
	}
}

// BW1W120 00734640 BW1M119 0115b830
void GStream::ResolveLoad()
{
	MapCoords unused;
	CallVirtualFunctionsForCreation(unused);
}

// BW1W120 00733fb0 BW1M119 0115c9b0
void GStream::SaveAll(LHOSFile& file)
{
	SavedStreamIndex = 0;
	MapCoords origin(0L, 0L, 0.0f);
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->SaveObject(file, origin);
	}
}

// BW1W120 00734010 BW1M119 0115c790
uint32_t GStream::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char     text[200];
	char     coord_text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM), SavedStreamIndex);
		GSetup::WriteToFile(this, file, text, strlen(text));
		for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
		{
			MapCoords pos = MapCoords(point->Pos) - coords;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM_POINT), SavedStreamIndex,
			        pos.ConvertToText(coord_text));
			GSetup::WriteToFile(this, file, text, strlen(text));
		}
		SavedStreamIndex++;
	}
	return saved;
}

// Each point is stored with the x86 link that followed it in memory, which means nothing once loaded.
// BW1W120 00734380 BW1M119 0115be60
bool32_t GStream::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	uint32_t count = Points.count;
	file.WriteIt(count);
	uint32_t written = 0;
	for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
	{
		written++;
		if (written > count)
		{
			break;
		}
		uint32_t link = 0;
		file.WriteIt(point->Pos);
		file.WriteIt(link);
	}
	file.WriteIt(ID);
	file.WriteIt(SegmentCount);
	return true;
}

// BW1W120 007344e0 BW1M119 0115b8a0
bool32_t GStream::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	int count = 0;
	file.ReadIt(count);
	for (; count > 0; count--)
	{
		LHPoint  pos;
		uint32_t link;
		file.ReadIt(pos);
		file.ReadIt(link);
		Points.AddToLast(NEW(STREAM_POINT_LOAD_LINE) GStreamPoint(pos));
	}
	file.ReadIt(ID);
	file.ReadIt(SegmentCount);
	return true;
}
