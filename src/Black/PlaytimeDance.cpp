#include "GameTimeConstants.h"
#include "PlaytimeDance.h"
#include "CellSize.h"
#include "PlaytimeInfo.h"
#include "CreatureInfo.h"

GPlaytimeInfo GPlaytimeInfo::Infos[PLAYTIME_INFO_LAST];

// BW1W120 0066c330 BW1M119 0111f7f0
GPlaytimeInfo::~GPlaytimeInfo() {}


Town* PlaytimeElement::GetTown()
{
	return town;
}

GBaseInfo* GPlaytimeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = PLAYTIME_INFO_LAST;
	return Infos;
}
