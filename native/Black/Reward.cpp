// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Reward.h>
#include <Black/RewardInfo.h>
#include <Black/Game.h>

// BW1W120 00d50bf8
GRewardInfo GRewardInfo::Infos[REWARD_OBJECT_INFO_LAST];
// BW1W120 00d55468
GRewardProgress GRewardProgress::InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];
// BW1W120 00d506c8
GRewardProgress GRewardProgress::InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];

// BW1W120 00d559a0
Reward* Reward::FirstDrawn;

// BW1W120 006e6890 BW1M119 01090310
void Reward::ProcessList()
{
	LHLinkedList<Reward*>& rewards = GGame::g_game->GameLists.rewards;
	Reward*                reward = rewards.GetHead();
	while (reward != NULL)
	{
		Reward* next = rewards.FindNext(reward);
		reward->Process();
		reward = next;
	}
}

// BW1W120 006e6770 BW1M119 01019ed0
void Reward::DrawAll()
{
	for (Reward* reward = FirstDrawn; reward != NULL; reward = reward->NextDrawn)
	{
		if (!reward->DrawingSuspended)
		{
			reward->ProcessDrawing();
		}
	}
}
