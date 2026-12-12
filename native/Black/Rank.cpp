// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/RankInfo.h>
#include <Black/SquadInfo.h>

// BW1W120 00d4f658
GSquadInfo GSquadInfo::Infos[GSQUAD_INFO_COUNT];
// BW1W120 00d4f5c8
GRankInfo GRankInfo::Infos[GRANK_INFO_COUNT];
