// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Reward.h>
#include <Black/RewardInfo.h>

// BW1W120 00d50bf8
GRewardInfo GRewardInfo::Infos[REWARD_OBJECT_INFO_LAST];
// BW1W120 00d55468
GRewardProgress GRewardProgress::InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];
// BW1W120 00d506c8
GRewardProgress GRewardProgress::InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];
