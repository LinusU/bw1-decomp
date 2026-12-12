// Native implementation of the land texture change requests that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include <Black/Game3DObject.h>
#include <Black/LandFeature.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>

namespace
{
const float UNIT_SCALE = 1.0f;
const float NO_ROTATION = 0.0f;
const float METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;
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
