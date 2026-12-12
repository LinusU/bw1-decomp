// Native implementation of the terrain atmosphere map that upstream has not decompiled yet.
#include <Black/TerrainMap.h>
#include <Black/TerrainMapInfo.h>

namespace
{
enum
{
	TERRAIN_MAP_CELLS_SHIFT = 4,
	TERRAIN_MAP_CELLS_PER_BLOCK = 1 << TERRAIN_MAP_CELLS_SHIFT,
	TERRAIN_MAP_BLOCKS_SIDE = 32,
	TERRAIN_MAP_BLOCK_MASK = TERRAIN_MAP_BLOCKS_SIDE - 1,
	TERRAIN_MAP_BLOCKS_SIDE_SHIFT = 5,
	TERRAIN_MAP_BLOCK_COUNT = TERRAIN_MAP_BLOCKS_SIDE * TERRAIN_MAP_BLOCKS_SIDE,
};

const float TERRAIN_MAP_CELL_WEIGHT = 1.0f;
} // namespace

// BW1W120 007354a0 BW1M119 0154b530
void TerrainMapInfo::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(type_info); i++)
	{
		type_info[i].Value = 0.0f;
	}
}

// BW1W120 00735440 BW1M119 0154b5a0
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

// BW1W120 00735570 BW1M119 0154b320
void GTerrainMap::Init(unsigned long index)
{
	list[index].Init((index >> TERRAIN_MAP_BLOCKS_SIDE_SHIFT) << TERRAIN_MAP_CELLS_SHIFT,
	                 (index & TERRAIN_MAP_BLOCK_MASK) << TERRAIN_MAP_CELLS_SHIFT);
}

// BW1W120 00735500 BW1M119 0154b430
void GTerrainMap::Init()
{
	for (unsigned long i = 0; i < TERRAIN_MAP_BLOCK_COUNT; i++)
	{
		Init(i);
	}
	MapInfo.Clear();
	MapInfo.GetInfo(ATMOS_TYPE_SEA)->Value += TERRAIN_MAP_CELL_WEIGHT;
}

// BW1W120 00735540 BW1M119 0154b390
void GTerrainMap::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(list); i++)
	{
		list[i].Clear();
	}
	MapInfo.Clear();
}
