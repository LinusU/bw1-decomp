#include "Rank.h"
#include "RankInfo.h"
#include "SquadInfo.h"

// BW1W120 00d4f658
GSquadInfo GSquadInfo::Infos[GSQUAD_INFO_COUNT];

// BW1W120 006e0750 BW1M119 0113cb70
GBaseInfo* GSquadInfo::GetBaseInfo(uint32_t& param_1)
{
	param_1 = GSQUAD_INFO_COUNT;
	return Infos;
}

// BW1W120 006e07b0 BW1M119 0113c920
GSquadInfo::~GSquadInfo() {}

// BW1W120 00d4f5c8
GRankInfo GRankInfo::Infos[GRANK_INFO_COUNT];

// BW1W120 006e0810 BW1M119 0113cc20
GBaseInfo* GRankInfo::GetBaseInfo(uint32_t& param_1)
{
	param_1 = GRANK_INFO_COUNT;
	return Infos;
}

// BW1W120 006e0870 BW1M119 0113c7b0
GRankInfo::~GRankInfo() {}
