// Native implementation of the land texture change requests that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/LandFeature.h>
#include <Black/MapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Black/Object.h>
#include <Black/Waterfall.h>
#include <chlasm/AllMeshes.h> /* For MSH_A_WORM, MSH_Z_APPLE_BARREL, ANM_A_WORM */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>

// BW1W120 00bf34e0
bool32_t GWaterfall::DesignedWaterFallNeedsReset = true;

#define DESIGNED_WATERFALL_NO_LAND_NUMBER 74
#define DESIGNED_WATERFALL_LAND_NUMBER_3  3
#define DESIGNED_WATERFALL_LAND_NUMBER_4  4

namespace
{
// BW1W120 00bf34e4
long DesignedWaterFallLandNumber = DESIGNED_WATERFALL_NO_LAND_NUMBER;

const float UNIT_SCALE = 1.0f;
const float NO_ROTATION = 0.0f;
const float METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;

// The camera may not see closer than this, and sees further the higher it is above the land.
const float MINIMUM_NEAR_CLIPPING = 0.1f;
const float UNDERGROUND_NEAR_CLIPPING = 0.4f;
const float HIGH_NEAR_CLIPPING = 3.5f;
const float NEAR_CLIPPING_PER_METRE = 0.05f * 3.2f;
const float NEAR_CLIPPING_GROWS_BELOW_HEIGHT = 20.0f;
const float FIXED_POINT_ONE = 65536.0f;
const float METRES_TO_MAP_UNITS_SCALE = 0.1f;
} // namespace

// BW1W120 005e2ff0 BW1M119 01380310
void RequestChangeTexture(Object* object)
{
	if (object == NULL || object->Game3dObject == NULL)
	{
		return;
	}
	Game3DObject* mesh_object = object->Game3dObject;
	LHMatrix      saved_matrix = mesh_object->matrix;
	float         scale = object->GetScale();
	float         y_angle = object->GetYAngle();
	LHPoint       position((float)object->Pos.x * METRES_PER_MAP_UNIT,
	                       LH3DIsland::GetAltitude(object->Pos) + object->Pos.altitude,
	                       (float)object->Pos.z * METRES_PER_MAP_UNIT);

	if (scale == UNIT_SCALE)
	{
		mesh_object->matrix.Translation(position);
	}
	else
	{
		mesh_object->matrix.SetScale(scale);
		mesh_object->matrix.PostTranslation(position);
	}
	if (y_angle != NO_ROTATION)
	{
		mesh_object->matrix.RotateY(y_angle);
	}
	mesh_object->scale = scale;
	mesh_object->y_angle = y_angle;
	RequestChangeTexture((LH3DObject*)mesh_object);
	mesh_object->matrix = saved_matrix;
}

// BW1W120 005e3260 BW1M119 0137fcc0
void RequestChangeTexture(LH3DObject* object)
{
	if (!LH3DIsland::g_b_already_drawn_island || object == NULL)
	{
		return;
	}
	BW1_UNIMPLEMENTED("RequestChangeTexture of an object once the island has been drawn");
}

// BW1W120 005e2f30 BW1M119 01024990
float LandFeature::GetNearClipping()
{
	if (ForceMinimumNearClipping)
	{
		return MINIMUM_NEAR_CLIPPING;
	}
	LH3DMapCoords below_camera;
	below_camera.x = (LH3DMapCoordsFull)(LH3DTech::g_camera.pos.x * FIXED_POINT_ONE * METRES_TO_MAP_UNITS_SCALE);
	below_camera.z = (LH3DMapCoordsFull)(LH3DTech::g_camera.pos.z * FIXED_POINT_ONE * METRES_TO_MAP_UNITS_SCALE);
	below_camera.altitude = 0.0f;
	float height_above_land = LH3DTech::g_camera.pos.y - LH3DIsland::GetAltitude(below_camera);
	if (height_above_land <= 0.0f)
	{
		return UNDERGROUND_NEAR_CLIPPING;
	}
	if (height_above_land > NEAR_CLIPPING_GROWS_BELOW_HEIGHT)
	{
		return HIGH_NEAR_CLIPPING;
	}
	return height_above_land * NEAR_CLIPPING_PER_METRE + UNDERGROUND_NEAR_CLIPPING;
}

// Only the lands without a designed waterfall are native so far.
// BW1W120 005e3770 BW1M119 01019300
void DesignedWaterFall()
{
	long land_number = GGame::g_game->LandNumber;
	GWaterfall::DesignedWaterFallNeedsReset = false;
	DesignedWaterFallLandNumber = land_number;
	if (land_number == DESIGNED_WATERFALL_LAND_NUMBER_3 || land_number == DESIGNED_WATERFALL_LAND_NUMBER_4)
	{
		BW1_UNIMPLEMENTED("DesignedWaterFall of lands 3 and 4");
	}
}

namespace
{
// The worm crawls out of this hole.
// BW1W120 00d1a2f4
LH3DObject* WormHole;
// BW1W120 00d1a2f0
LH3DObject* Worm;
// BW1W120 00d1a2e0
LHPoint WormPosition;

const float WORM_HOLE_SCALE = 1.0f;
const float WORM_ANGLE = 0.0f;
const float WORM_IMPORTANCE = 1.0f;
} // namespace

// BW1W120 005e2d10 BW1M119 01030de0
void __fastcall LandFeature::DrawWorm(LHPoint* pos)
{
	pos->y = LH3DIsland::GetAltitude(MapCoords((long)(pos->x * FIXED_POINT_ONE * METRES_TO_MAP_UNITS_SCALE),
	                                           (long)(pos->z * FIXED_POINT_ONE * METRES_TO_MAP_UNITS_SCALE), 0.0f));
	if (Worm == NULL)
	{
		WormHole = LH3DObject::Create(LH3DObject::STATIC);
		WormHole->SetMesh(LH3DMesh::GetPackedMesh(MSH_Z_APPLE_BARREL), NULL, NULL);
		WormHole->SetDynamicLighting(true);
		Worm = LH3DObject::Create(LH3DObject::ANIMATED);
		Worm->SetMesh(LH3DMesh::GetPackedMesh(MSH_A_WORM), NULL, NULL);
		Worm->SetDynamicLighting(true);
		Worm->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_A_WORM));
		Worm->importance = WORM_IMPORTANCE;
	}
	WormHole->SetPosition(*pos, WORM_ANGLE, WORM_HOLE_SCALE);
	WormHole->GetChimneyPos(&WormPosition);
	Worm->SetPosition(WormPosition, WORM_ANGLE, WORM_HOLE_SCALE);

	long      time_inc = GGame::g_game->TimeInc;
	long      cycle_time = Worm->GetCurrentCycleTime();
	LH3DAnim* anim = Worm->GetCurrentAnim();
	long      time = cycle_time + time_inc;
	if (anim->IsCyclic())
	{
		time %= anim->Duration;
	}
	else if (time > anim->Duration - 1)
	{
		time = anim->Duration - 1;
	}
	Worm->SetCurrentCycleTime(time);

	LH3DIsland::GetColorAndSpecularWithFog((const LHPoint*)&WormHole->matrix._41, &WormHole->color,
	                                       &WormHole->specular);
	Worm->color = WormHole->color;
	Worm->specular = WormHole->specular;
	WormHole->AddDrawing();
	Worm->AddDrawing();
}
