// Native implementations of the terrain material lookups that upstream has not decompiled yet.
#include <chlasm/Enum.h> /* For TERRAIN_MATERIAL_TYPE_* */

#include <Black/Climate.h>
#include <Black/MapCoords.h>
#include <Black/Terrain.h>
#include <Black/TerrainMaterialInfo.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#define TERRAIN_SNOW_COVERAGE_THRESHOLD 27.0f

// BW1W120 00735380 BW1M119 01062200
uint32_t Terrain::GetTerrainMaterial(uint16_t x, uint16_t z)
{
	MapCoords coords(x, z);
	if (GClimate::GetSnow(coords.GetLHPoint()) >= TERRAIN_SNOW_COVERAGE_THRESHOLD)
	{
		return TERRAIN_MATERIAL_TYPE_SNOW;
	}
	uint32_t material = LH3DIsland::GetTerrainMaterial(x, z);
	if (material == TERRAIN_MATERIAL_TYPE_NONE)
	{
		material = TERRAIN_MATERIAL_TYPE_DEEP_WATER;
	}
	return material;
}

// BW1W120 00735330 BW1M119 0106a3b0
GTerrainMaterialInfo* Terrain::GetMaterialInfo(uint16_t x, uint16_t z)
{
	uint32_t material = GetTerrainMaterial(x, z);
	if (material >= TERRAIN_MATERIAL_TYPE_LAST)
	{
		material = TERRAIN_MATERIAL_TYPE_NONE;
	}
	return &GTerrainMaterialInfo::Infos[material];
}
