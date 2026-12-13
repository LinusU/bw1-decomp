// Native implementation of the collide descriptor constructor that upstream has not decompiled yet.
#include <string.h> /* For memset */

#include <Black/Collide.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

static const float COLLIDE_CELL_RADIUS = 7.1f;
static const int   COLLIDE_CELL_CENTRE = 5;
static const int   COLLIDE_CELL_SIZE = 10;

// BW1W120 0046aad0 BW1M119 011ccb50
NewCollideDescriptor::NewCollideDescriptor(Game3DObject* obj)
{
	Init(obj);
}

// BW1W120 0046ab10 BW1M119 011cc710
void NewCollideDescriptor::Init(Game3DObject* obj)
{
	count = 0;
	array = NULL;

	NewCollide collide(obj);
	LH3DMesh*  mesh = obj->GetMesh();

	float radius = mesh->BoundingBox.DiagonalLength * obj->scale + 1.0f;

	MinX = (int)((collide.obj->position.x - radius) * 0.1f);
	MaxX = (int)((collide.obj->position.x + radius) * 0.1f);
	MinZ = (int)((collide.obj->position.z - radius) * 0.1f);
	MaxZ = (int)((collide.obj->position.z + radius) * 0.1f);

	if (MinX < 0)
	{
		MinX = 0;
		MaxX = max(0, MaxX);
	}
	if (MinZ < 0)
	{
		MinZ = 0;
		MaxZ = max(0, MaxZ);
	}

	ArrayIndex = 0;
	CurrentX = MinX;
	CurrentZ = MinZ;

	LHPoint centre;
	centre.SetNull();
	NewCollide::Obj cell_obj(COLLIDE_CELL_RADIUS, &centre);

	int      extent_x = MaxX - MinX + 1;
	int      extent_z = MaxZ - MinZ + 1;
	uint32_t size = (uint32_t)(extent_x * extent_z);
	array = (uint8_t*)LH3DMem::Alloc(size);
	memset(array, 0, size);

	uint32_t index = 0;
	for (int x = MinX; x <= MaxX; ++x)
	{
		cell_obj.position.x = (float)(COLLIDE_CELL_CENTRE + x * COLLIDE_CELL_SIZE);
		for (int z = MinZ; z <= MaxZ; ++z, ++index)
		{
			if ((uint32_t)x >= GGame::g_game->map.CellExtentZx[1] || (uint32_t)z >= GGame::g_game->map.CellExtentZx[0])
			{
				continue;
			}
			cell_obj.position.z = (float)(COLLIDE_CELL_CENTRE + z * COLLIDE_CELL_SIZE);
			if (cell_obj.Collide(collide.obj))
			{
				array[index] = 0xff;
				++count;
			}
		}
	}

	if (count == 0)
	{
		array[extent_x / 2 * extent_z + extent_z / 2] = 0xff;
		count = 1;
	}
}

// BW1W120 0046ad80 BW1M119 011cc550
MapCell* NewCollideDescriptor::GetNext()
{
	int extent = (MaxX - MinX + 1) * (MaxZ - MinZ + 1);
	while (ArrayIndex < extent)
	{
		if (array[ArrayIndex] != 0)
		{
			MapCell* cell = GGame::g_game->map.ToMap(CurrentX, CurrentZ);
			++ArrayIndex;
			if (++CurrentZ > MaxZ)
			{
				CurrentZ = MinZ;
				if (++CurrentX > MaxX)
				{
					CurrentX = MinX;
				}
			}
			return cell;
		}
		++ArrayIndex;
		if (++CurrentZ > MaxZ)
		{
			CurrentZ = MinZ;
			if (++CurrentX > MaxX)
			{
				CurrentX = MinX;
			}
		}
	}
	return NULL;
}
