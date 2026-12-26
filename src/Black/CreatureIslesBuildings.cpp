#ifdef VERSION_BW1WCI

#include "CreatureIslesBuilding.h"

CreatureIslesBuilding* CreatureIslesBuilding::First;
LH3DObject*            CreatureIslesBuilding::Totem;

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h>
#include <Lionhead/LH3DLib/development/LH3DStaticMorphableObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "CameraExclusion.h"
#include "CreatureIslesBuildingInfo.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "Setup.h"

MESH_LIST CreatureIslesBuilding::TotemMeshes[DOJO_TOTEM_COUNT] = {
	MSH_B_DOJO_COW,        //
	MSH_B_DOJO_WOLF,       //
	MSH_B_DOJO_GORILLA,    //
	MSH_B_DOJO_POLAR_BEAR, //
	MSH_B_DOJO_CHICK,      //
	MSH_B_DOJO_LION,       //
	MSH_B_DOJO_SHEEP,      //
	MSH_B_DOJO_APE,        //
	MSH_B_DOJO_TIGER,      //
	MSH_B_DOJO_TORTOISE,   //
	MSH_B_DOJO_RHINO,      //
	MSH_B_DOJO_MANDRILL,   //
	MSH_B_DOJO_ZEBRA,      //
	MSH_B_DOJO_CROC,       //
	MSH_B_DOJO_BEAR,       //
	MSH_B_DOJO_LEOPARD,    //
	MSH_B_DOJO_CHIMP,      //
	MSH_B_DOJO_HORSE,      //
};

GCreatureIslesBuldingsInfo GCreatureIslesBuldingsInfo::Infos[CREATURE_ISLES_BUILDINGS_INFO_LAST];

CreatureIslesBuilding::CreatureIslesBuilding()
{
	memset(TotemHeight, 0, sizeof(TotemHeight));
	Next = First;
	First = this;
}

CreatureIslesBuilding::CreatureIslesBuilding(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info,
                                             float y_angle, float scale)
	: Feature(coords, info, y_angle, scale, 1.0f, false)
{
	memset(TotemHeight, 0, sizeof(TotemHeight));
	Next = First;
	First = this;
}

CreatureIslesBuilding::~CreatureIslesBuilding()
{
	CreatureIslesBuilding* previous = NULL;
	CreatureIslesBuilding* building = First;
	while (building != NULL && building != this)
	{
		previous = building;
		building = building->Next;
	}
	if (building != NULL)
	{
		if (previous == NULL)
		{
			First = Next;
		}
		else
		{
			previous->Next = Next;
		}
	}
}

CreatureIslesBuilding* CreatureIslesBuilding::Create(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info,
                                                     float y_angle, float scale)
{
	CreatureIslesBuilding* building = NEW(86) CreatureIslesBuilding(coords, info, y_angle, scale);
	building->CallVirtualFunctionsForCreation(coords);
	return building;
}

void CreatureIslesBuilding::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Feature::CallVirtualFunctionsForCreation(coords);
	Game3dObject->UpdateMelting();
	if (IsStadium())
	{
		LH3DStaticMorphableObject* stadium = (LH3DStaticMorphableObject*)Game3dObject;
		memset(stadium->LandAltitudes, 0, stadium->GetMesh()->GetVerticesCount() * sizeof(float));
	}
	Game3dObject->importance = CREATURE_ISLES_BUILDING_IMPORTANCE;
	Game3dObject->SetDisappear(false);
	if (IsStadium())
	{
		Exclusion = CameraExclusion::CreateDome(CAMERA_EXCLUSION_ID_STADIUM, *(LHPoint*)&Game3dObject->matrix._41,
		                                        STADIUM_EXCLUSION_RADIUS, STADIUM_EXCLUSION_HEIGHT);
	}
	else
	{
		LHPoint centre(0.0f, 0.0f, DOJO_EXCLUSION_DISTANCE);
		Game3dObject->matrix.TransformPoint(centre);
		Exclusion =
			CameraExclusion::CreateDome(CAMERA_EXCLUSION_ID_DOJO, centre, DOJO_EXCLUSION_RADIUS, DOJO_EXCLUSION_HEIGHT);
	}
	if (Exclusion != NULL)
	{
		Exclusion->Saved = false;
	}
}

uint32_t CreatureIslesBuilding::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	const bool32_t shouldSave = CheckAndSetSaved();
	if (shouldSave)
	{
		char        commandText[200];
		char        coordText[100];
		char        infoText[100];
		MapCoords   relativePos = origin != NULL ? Pos - *origin : Pos;
		const float scale = GetScale();
		const float yAngle = GetYAngle();
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_CREATURE_ISLES_BUILDING),
		        relativePos.ConvertToText(coordText), GetInfoText(infoText), (int)(yAngle * SCRIPT_SAVE_FLOAT_SCALE),
		        (int)(scale * SCRIPT_SAVE_FLOAT_SCALE));
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return shouldSave;
}

void CreatureIslesBuilding::DrawAll()
{
	for (CreatureIslesBuilding* building = First; building != NULL; building = building->Next)
	{
		building->Draw2();
	}
}

void CreatureIslesBuilding::Draw2()
{
	if (IsDojo())
	{
		float    angle = 0.0f;
		LHMatrix matrix;
		GetWorldMatrix(&matrix);
		float scale = GetScale();
		for (int i = 0; i < DOJO_TOTEM_COUNT; ++i)
		{
			if (TotemHeight[i] != 0.0f)
			{
				TotemHeight[i] += (int)LH3DTech::g_game_time_inc / DOJO_TOTEM_RISE_TIME_MS;
				if (TotemHeight[i] >= 1.0f)
				{
					TotemHeight[i] = 1.0f;
				}
				if (Totem == NULL)
				{
					Totem = LH3DObject::Create(LH3DObject::STATIC);
					Totem->SetDynamicLighting(true);
				}
				Totem->SetMesh(LH3DMesh::GetPackedMesh(TotemMeshes[i]), NULL, NULL);

				LHPoint point(DOJO_TOTEM_RING_RADIUS * (float)cos(angle), 0.0f,
				              DOJO_TOTEM_RING_RADIUS * (float)sin(angle));
				matrix.TransformPoint(point);
				point.y = LH3DIsland::GetAltitude(point);
				point.y += (DOJO_TOTEM_HEIGHT - (1.0f - TotemHeight[i]) * DOJO_TOTEM_TRAVEL) * scale;
				Totem->SetPosition(point, angle + GetYAngle() - HALF_PI_F, scale);
				Totem->color = Game3dObject->color;
				Totem->specular = Game3dObject->specular;

				LH3DObject* object = Totem;
				int         snowLevel = object->SnowLevel;
				if (object->Flags2 & LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW)
				{
					object->SetSnowlevel(0);
				}
				else
				{
					if (!(object->Flags2 & LH3D_OBJECT_FLAGS2_OUT_OF_MAP))
					{
						object->SetSnowlevel(object->matrix.GetPos());
					}
					const int step = (int)LH3DTech::g_game_time_inc >> 4;
					if (object->SnowLevel > snowLevel + step)
					{
						object->SetSnowlevel(snowLevel + step);
					}
					if (object->SnowLevel < snowLevel - step)
					{
						object->SetSnowlevel(snowLevel - step);
					}
				}
				object->AddDrawing();
				if (LH3DObject::g_b_last_on_screen)
				{
					GGame::g_game->help_system->SendFOVObject(this, LH3DObject::g_last_distance);
					if (LH3DObject::g_last_selected_box)
					{
						GGame::g_game->MyInterface()->SendObjectDrawCollision(this, 0.0f, object);
					}
				}
			}
			angle += TWO_PI / DOJO_TOTEM_COUNT;
		}
	}
	Feature::Draw();
}

void CreatureIslesBuilding::AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
                                           void(__cdecl* add_function)(intptr_t object_id, Point2D position,
                                                                       float radius, bool32_t update))
{
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	float          scale = GetScale();
	const intptr_t objectId = reinterpret_cast<intptr_t>(this);
	if (IsDojo())
	{
		float angle = 0.0f;
		float radius = DOJO_TOTEM_ROUTE_RADIUS * scale;
		for (int i = 0; i < DOJO_TOTEM_COUNT; ++i)
		{
			LHPoint totem(DOJO_TOTEM_RING_RADIUS * (float)cos(angle), 0.0f, DOJO_TOTEM_RING_RADIUS * (float)sin(angle));
			matrix.TransformPoint(totem);
			holder->AddObject(objectId, Point2D(totem.x, totem.z), radius, update);
			angle += TWO_PI / DOJO_TOTEM_COUNT;
		}
		LHPoint point;
		point.Set(-DOJO_GATE_HALF_WIDTH, 0.0f, -DOJO_GATE_DISTANCE);
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), radius, update);
		point.Set(DOJO_GATE_HALF_WIDTH, 0.0f, -DOJO_GATE_DISTANCE);
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), radius, update);
		point.x = 0.0f;
		point.y = 0.0f;
		point.z = DOJO_FRONT_DISTANCE;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), DOJO_FRONT_RADIUS * scale, update);
		point.x = 0.0f;
		point.y = 0.0f;
		point.z = DOJO_MIDDLE_DISTANCE;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), DOJO_BUILDING_RADIUS * scale, update);
		point.x = 0.0f;
		point.y = 0.0f;
		point.z = DOJO_REAR_DISTANCE;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), DOJO_BUILDING_RADIUS * scale, update);
	}
	else
	{
		float angle = TWO_PI / STADIUM_WALL_SEGMENTS;
		int   i;
		for (i = 0; i < STADIUM_WALL_SEGMENTS; ++i)
		{
			if (i != 5 && i != 9 && i != 6 && i != 7 && i != 8 && i != 21 && i != 22 && i != 23 && i != 24 && i != 25)
			{
				LHPoint wall(STADIUM_HALF_WIDTH * (float)cos(angle), 0.0f,
				             STADIUM_CENTRE_Z + STADIUM_HALF_LENGTH * (float)sin(angle));
				matrix.TransformPoint(wall);
				holder->AddObject(objectId, Point2D(wall.x, wall.z), STADIUM_WALL_RADIUS * scale, update);
			}
			angle += TWO_PI / STADIUM_WALL_SEGMENTS;
		}
		float   radius = STADIUM_DIVIDER_RADIUS * scale;
		float   distance = 0.0f;
		LHPoint direction(0.0f, 0.0f, 1.0f);
		for (i = 0; i < STADIUM_DIVIDER_SEGMENTS; ++i)
		{
			LHPoint divider = direction;
			divider *= distance;
			divider.z += STADIUM_DIVIDER_START_Z;
			distance += STADIUM_DIVIDER_STEP;
			matrix.TransformPoint(divider);
			holder->AddObject(objectId, Point2D(divider.x, divider.z), radius, update);
		}
		LHPoint point;
		point.x = 49.414f;
		point.y = 0.0f;
		point.z = -91.877f;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), STADIUM_ENTRANCE_RADIUS * scale, update);
		point.x = -49.094f;
		point.y = 0.0f;
		point.z = -91.85f;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), STADIUM_ENTRANCE_RADIUS * scale, update);
		point.x = -47.657f;
		point.y = 0.0f;
		point.z = 107.178f;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), STADIUM_ENTRANCE_RADIUS * scale, update);
		point.x = 50.169f;
		point.y = 0.0f;
		point.z = 106.056f;
		matrix.TransformPoint(point);
		holder->AddObject(objectId, Point2D(point.x, point.z), STADIUM_ENTRANCE_RADIUS * scale, update);
	}
}

CREATURE_ISLES_BUILDINGS_INFO CreatureIslesBuilding::GetInfoFromText(char* text)
{
	int index = 0;
	for (GCreatureIslesBuldingsInfo* info = GCreatureIslesBuldingsInfo::Infos;
	     info < &GCreatureIslesBuldingsInfo::Infos[CREATURE_ISLES_BUILDINGS_INFO_LAST]; ++info, ++index)
	{
		if (_stricmp(text, info->GetInfoText()) == 0)
		{
			return (CREATURE_ISLES_BUILDINGS_INFO)index;
		}
	}
	return CREATURE_ISLES_BUILDINGS_INFO_LAST;
}

bool32_t CreatureIslesBuilding::Load(GameOSFile& file)
{
	if (Feature::Load(file))
	{
		file.ReadArray(TotemHeight);
		return true;
	}
	return false;
}

bool32_t CreatureIslesBuilding::Save(GameOSFile& file)
{
	if (Feature::Save(file))
	{
		file.WriteArray(TotemHeight, ARRAY_SIZE(TotemHeight));
		return true;
	}
	return false;
}

LH3DObject::ObjectType CreatureIslesBuilding::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t CreatureIslesBuilding::IsDojo()
{
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh != NULL)
	{
		return mesh == LH3DMesh::GetPackedMesh(MSH_B_CREATURE_DOJO);
	}
	return false;
}

bool32_t CreatureIslesBuilding::IsStadium()
{
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh != NULL)
	{
		return mesh == LH3DMesh::GetPackedMesh(MSH_B_CREATURE_STADIUM_2_5);
	}
	return false;
}

void CreatureIslesBuilding::RaiseTotem(long index)
{
	if (index < 0)
	{
		index = 0;
	}
	else if (index >= DOJO_TOTEM_COUNT)
	{
		index = DOJO_TOTEM_COUNT - 1;
	}
	TotemHeight[index] = DOJO_TOTEM_START;
}

SCRIPT_OBJECT_TYPE CreatureIslesBuilding::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_CREATURE_ISLE_BUILDING;
}

void CreatureIslesBuilding::ToBeDeleted(bool32_t delete_now)
{
	if (Exclusion != NULL)
	{
		CameraExclusion::Remove(Exclusion);
		Exclusion = NULL;
	}
	Feature::ToBeDeleted(delete_now);
}

#endif
