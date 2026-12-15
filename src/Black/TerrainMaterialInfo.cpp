#include "GameTimeConstants.h"
#include "TerrainMaterialInfo.h"
#include "Terrain.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include <chlasm/Enum.h> /* For TERRAIN_MATERIAL_TYPE_* */

#include "Climate.h"
#include "MapCoords.h"

#define TERRAIN_SNOW_COVERAGE_THRESHOLD 27.0f

GTerrainMaterialInfo GTerrainMaterialInfo::Infos[TERRAIN_MATERIAL_TYPE_LAST];

GBaseInfo* GTerrainMaterialInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TERRAIN_MATERIAL_TYPE_LAST;
	return Infos;
}

ATMOS_TYPE Terrain::GetAtmosType(uint16_t x, uint16_t z)
{
	LandCell* cell = LH3DIsland::GetCell(x, z);
	if (cell != NULL)
	{
		return (ATMOS_TYPE)cell->GetSoundIndex();
	}
	return ATMOS_TYPE_SEA;
}

GTerrainMaterialInfo::~GTerrainMaterialInfo() {}

GTerrainMaterialInfo* Terrain::GetMaterialInfo(uint16_t x, uint16_t z)
{
	uint32_t material = GetTerrainMaterial(x, z);
	if (material >= TERRAIN_MATERIAL_TYPE_LAST)
	{
		material = TERRAIN_MATERIAL_TYPE_NONE;
	}
	return &GTerrainMaterialInfo::Infos[material];
}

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
