#include "TerrainMapInfo.h"

#include "TerrainMap.h"

#define TERRAIN_MAP_CELLS_SHIFT       4
#define TERRAIN_MAP_CELLS_PER_BLOCK   (1 << TERRAIN_MAP_CELLS_SHIFT)
#define TERRAIN_MAP_BLOCKS_SIDE       32
#define TERRAIN_MAP_BLOCK_MASK        (TERRAIN_MAP_BLOCKS_SIDE - 1)
#define TERRAIN_MAP_BLOCKS_SIDE_SHIFT 5
#define TERRAIN_MAP_BLOCK_COUNT       (TERRAIN_MAP_BLOCKS_SIDE * TERRAIN_MAP_BLOCKS_SIDE)

#define TERRAIN_MAP_CELL_WEIGHT 1.0f

void TerrainMapInfo::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(type_info); i++)
	{
		type_info[i].Value = 0.0f;
	}
}

void TerrainMapInfo::Init(uint32_t x, uint32_t z)
{
	Clear();
	for (uint32_t cell_x = x; cell_x < x + TERRAIN_MAP_CELLS_PER_BLOCK; cell_x++)
	{
		for (uint32_t cell_z = z; cell_z < z + TERRAIN_MAP_CELLS_PER_BLOCK; cell_z++)
		{
			ATMOS_TYPE type = Terrain::GetAtmosType((uint16_t)cell_x, (uint16_t)cell_z);
			GetInfo(type)->Value += TERRAIN_MAP_CELL_WEIGHT;
		}
	}
}

void GTerrainMap::Init(unsigned long index)
{
	list[index].Init((index >> TERRAIN_MAP_BLOCKS_SIDE_SHIFT) << TERRAIN_MAP_CELLS_SHIFT,
	                 (index & TERRAIN_MAP_BLOCK_MASK) << TERRAIN_MAP_CELLS_SHIFT);
}

void GTerrainMap::Init()
{
	for (unsigned long i = 0; i < TERRAIN_MAP_BLOCK_COUNT; i++)
	{
		Init(i);
	}
	MapInfo.Clear();
	MapInfo.GetInfo(ATMOS_TYPE_SEA)->Value += TERRAIN_MAP_CELL_WEIGHT;
}

void GTerrainMap::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(list); i++)
	{
		list[i].Clear();
	}
	MapInfo.Clear();
}
