#include "GameTimeConstants.h"
#include "JobInfo.h"
#include "Game.h"
#include "MapCoords.h" /* For struct JustMapXZ */

GBaseInfo* GJobInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = JOB_INFO_LAST;
	return InfoList;
}

// BW1W120 005e1720 BW1M119 011082e0
GJobInfo::~GJobInfo() {}

// BW1W120 005e17c0 BW1M119 01108810
JustMapXZ::JustMapXZ(const MapCoords& coords)
{
	x = coords.CellX;
	z = coords.CellZ;
}

// BW1W120 005e1860 BW1M119 01024c60
bool32_t JustMapXZ::InBounds()
{
	return (uint32_t)x < GGame::g_game->map.CellExtentZx[1] && (uint32_t)z < GGame::g_game->map.CellExtentZx[0];
}

// BW1W120 005e1890 BW1M119 011086b0
bool32_t JustMapXZ::InExplorationMapBounds()
{
	return x >= 0 && z >= 0 && (uint16_t)x < 0x40 && (uint16_t)z < 0x40;
}

// BW1W120 005e18e0 BW1M119 01108620
void JustMapXZ::Init(const MapCoords& coords)
{
	x = coords.CellX;
	z = coords.CellZ;
}

// BW1W120 005e1900 BW1M119 011085d0
void JustWholeMapXZ::Init(const MapCoords& coords)
{
	x = coords.x;
	z = coords.z;
}

// BW1W120 005e1920 BW1M119 01108550
void JustMapXZ::Init(MapCell* cell)
{
	x = cell->GetX();
	z = cell->GetZ();
}

// BW1W120 005e1950 BW1M119 0102d000
MapCell* JustMapXZ::ToMap() const
{
	return GGame::g_game->map.ToMap(x, z);
}
