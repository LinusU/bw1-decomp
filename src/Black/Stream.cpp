#include "Stream.h"
#include "Waterfall.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Game.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Script.h"
#include "Setup.h"
#include "Utils.h"

#define STREAM_UNITS_PER_METRE (MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL)

#define STREAM_POINT_LOAD_LINE 244

// Length in metres of the river mesh, which is stretched along each segment of a stream.
#define RIVER_MESH_LENGTH 30.0f

#define RIVER_MESH_PATH      "data\\river.l3d"
#define RIVER_BANK_MESH_PATH "data\\river2.l3d"

// Index of the next stream to be saved, so that the script can refer back to it.
static uint32_t SavedStreamIndex;

static void CreateRiver(LHPoint* points, int count)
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

void GWaterfall::ToBeDeleted(int delete_now) {}

uint32_t GWaterfall::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 1;
}

bool32_t GWaterfall::Save(GameOSFile& file)
{
	return true;
}

bool32_t GWaterfall::Load(GameOSFile& file)
{
	return true;
}

GWaterfall::~GWaterfall() {}

void GWaterfall::CallVirtualFunctionsForCreation(const MapCoords&) {}

GStream::GStream(unsigned long id)
{
	ID = id;
	next.Set(GGame::g_game->GameLists.streams.head);
	GGame::g_game->GameLists.streams.head = this;
	GGame::g_game->GameLists.streams.count++;
}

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
		while (previous != NULL && previous->next.Get() != this)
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
	for (GStreamPoint* source = Points.head; source != NULL; source = source->next)
	{
		*copy++ = source->Pos;
	}
	CreateRiver(points, count);
}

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

void GStream::SaveAll(LHOSFile& file)
{
	SavedStreamIndex = 0;
	MapCoords origin(0L, 0L, 0.0f);
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->SaveObject(file, origin);
	}
}

void GStream::CreateAll()
{
	MapCoords unused;
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->CallVirtualFunctionsForCreation(unused);
	}
}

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

void GStream::ResolveLoad()
{
	MapCoords unused;
	CallVirtualFunctionsForCreation(unused);
}
