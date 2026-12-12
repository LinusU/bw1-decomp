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

// A big square is this many map cells across, and is looked at with a margin of a few cells around it.
const int BIG_SQUARE_CELLS = 16;
const int BIG_SQUARE_MARGIN = 4;
const int BIG_SQUARE_SPAN = BIG_SQUARE_CELLS + 2 * BIG_SQUARE_MARGIN;
const int BIG_SQUARE_COUNT_MASK = 0x1f;
const int LAST_MAP_CELL = 0x1ff;

enum BIG_SQUARE_ENUM_STATE
{
	BIG_SQUARE_ENUM_STATE_START_CELL,
	BIG_SQUARE_ENUM_STATE_FIXED,
	BIG_SQUARE_ENUM_STATE_MOBILE,
	BIG_SQUARE_ENUM_STATE_DONE,
};

// BW1W120 00bf34dc
BIG_SQUARE_ENUM_STATE BigSquareEnumState = BIG_SQUARE_ENUM_STATE_DONE;
// BW1W120 00d1a2d0
int BigSquareLastColumn;
// BW1W120 00d1a2d4
int BigSquareFirstColumn;
// BW1W120 00d1a2d8
int BigSquareLastRow;
// BW1W120 00d1a2dc
int BigSquareFirstRow;
// BW1W120 00d1a304
int BigSquareRow;
// BW1W120 00d1a308
int BigSquareColumn;
// BW1W120 00d1a314
MapCell* BigSquareCell;
// BW1W120 00d1a318
Object* BigSquareObject;

// Moves on to the next cell of the square, which is none after the last one.
// BW1W120 005e2ba0
void NextBigSquareCell()
{
	BigSquareColumn++;
	if (BigSquareColumn > BigSquareLastColumn)
	{
		BigSquareColumn = BigSquareFirstColumn;
		BigSquareRow++;
	}
	if (BigSquareRow > BigSquareLastRow)
	{
		BigSquareCell = NULL;
		return;
	}
	BigSquareObject = NULL;
	GMap& map = GGame::g_game->map;
	if ((uint32_t)BigSquareRow >= map.CellExtentZx[1] || (uint32_t)BigSquareColumn >= map.CellExtentZx[0])
	{
		BigSquareCell = NULL;
		return;
	}
	BigSquareCell = &map.cells[0][0] + (map.CellExtentZx[0] * BigSquareRow + BigSquareColumn);
}

// Hands out the 3D object of the object in the cell, and moves on to the next object of the cell.
LH3DObject* TakeObjectOfBigSquare()
{
	Object*     object = BigSquareObject;
	LH3DObject* result = object->Game3dObject;
	BigSquareObject = object->GetMapChild(*BigSquareCell);
	return result;
}
} // namespace

// Starts going through the 3D objects near a big square of the land. The objects start out as not yet enumerated.
// BW1W120 005e2a90 BW1M119 01380900
void __fastcall EnumLH3DObjectOnBigSquare::Init(unsigned long x, unsigned long z)
{
	int row = (int)(x & BIG_SQUARE_COUNT_MASK) * BIG_SQUARE_CELLS - BIG_SQUARE_MARGIN;
	int column = (int)(z & BIG_SQUARE_COUNT_MASK) * BIG_SQUARE_CELLS - BIG_SQUARE_MARGIN;
	BigSquareFirstColumn = column;
	BigSquareFirstRow = row;
	BigSquareLastColumn = column + BIG_SQUARE_SPAN;
	BigSquareLastRow = row + BIG_SQUARE_SPAN;
	if (column < 0)
	{
		column = BigSquareFirstColumn = 0;
	}
	if (row < 0)
	{
		row = BigSquareFirstRow = 0;
	}
	if (BigSquareLastColumn > LAST_MAP_CELL)
	{
		BigSquareLastColumn = LAST_MAP_CELL;
	}
	if (BigSquareLastRow > LAST_MAP_CELL)
	{
		BigSquareLastRow = LAST_MAP_CELL;
	}

	for (int pass = 0; pass < 2; pass++)
	{
		GMap& map = GGame::g_game->map;
		BigSquareEnumState = BIG_SQUARE_ENUM_STATE_START_CELL;
		BigSquareObject = NULL;
		BigSquareRow = row;
		BigSquareColumn = column;
		if ((uint32_t)row < map.CellExtentZx[1] && (uint32_t)column < map.CellExtentZx[0])
		{
			BigSquareCell = &map.cells[0][0] + (map.CellExtentZx[0] * row + column);
		}
		else
		{
			BigSquareCell = NULL;
		}
		if (pass == 0)
		{
			for (LH3DObject* object = GetNext(); object != NULL; object = GetNext())
			{
				object->SetEnumFlag(false);
			}
			row = BigSquareFirstRow;
			column = BigSquareFirstColumn;
		}
	}
}

// The next 3D object near the big square, going over the fixed and then the mobile objects of every cell.
// BW1W120 005e2c30 BW1M119 013805f0
LH3DObject* EnumLH3DObjectOnBigSquare::GetNext()
{
	for (;;)
	{
		switch (BigSquareEnumState)
		{
		case BIG_SQUARE_ENUM_STATE_START_CELL:
			if (BigSquareCell == NULL)
			{
				BigSquareEnumState = BIG_SQUARE_ENUM_STATE_DONE;
				break;
			}
			BigSquareObject = BigSquareCell->FirstObjectFixed;
			BigSquareEnumState = BIG_SQUARE_ENUM_STATE_FIXED;
			break;
		case BIG_SQUARE_ENUM_STATE_FIXED:
			if (BigSquareObject == NULL || (BigSquareObject->Flags & GAME_THING_FLAG_UNAVAILABLE) != 0)
			{
				BigSquareObject = BigSquareCell->FirstObjectMobile;
				BigSquareEnumState = BIG_SQUARE_ENUM_STATE_MOBILE;
			}
			else if (BigSquareObject->Game3dObject != NULL)
			{
				return TakeObjectOfBigSquare();
			}
			else
			{
				BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
			}
			break;
		case BIG_SQUARE_ENUM_STATE_MOBILE:
			if (BigSquareObject != NULL)
			{
				if (BigSquareObject->Game3dObject != NULL)
				{
					return TakeObjectOfBigSquare();
				}
				BigSquareObject = BigSquareObject->GetMapChild(*BigSquareCell);
			}
			else
			{
				NextBigSquareCell();
				BigSquareEnumState =
					BigSquareCell == NULL ? BIG_SQUARE_ENUM_STATE_DONE : BIG_SQUARE_ENUM_STATE_START_CELL;
			}
			break;
		default:
			return NULL;
		}
	}
}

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
