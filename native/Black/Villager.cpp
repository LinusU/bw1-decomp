// Native, non-matching implementations of the Villager functions that upstream has not decompiled yet.
#include <Black/Villager.h>

#include <Black/Creature.h>
#include <Black/Football.h>
#include <Black/VillagerInfo.h>
#include <Black/VillagerStateTableInfo.h>
#include <Black/VillagerStates.h>

// BW1W120 0055c9c0
MESH_LIST Villager::GetMesh() const
{
	return ((const GVillagerInfo*)info)->StdDetail;
}

// BW1W120 0055c9d0
int Villager::GetDetailMesh(int detail) const
{
	return (&((const GVillagerInfo*)info)->HighDetail)[detail];
}

// BW1W120 0055c9f0
bool32_t Villager::IsScriptState(unsigned long state) const
{
	return GVillagerStateTableInfo::Infos[state].isScriptState;
}

// BW1W120 0055ca10
bool32_t Villager::IsScriptInterruptableState(unsigned long state) const
{
	return GVillagerStateTableInfo::Infos[state].isScriptInterruptableState;
}

// BW1W120 0055cac0
bool32_t Villager::IsMaleVillager()
{
	return ((const GVillagerInfo*)info)->sex == SEX_MALE;
}

// BW1W120 0055cae0
bool32_t Villager::IsFemaleVillager()
{
	return ((const GVillagerInfo*)info)->sex == SEX_FEMALE;
}

// BW1W120 00532db0
bool32_t Villager::IsPlayingFootball(Creature* creature)
{
	return VillagerStateTableEntry::StateTable[GetFinalState()].ExitState == &Villager::ExitFootball;
}

// BW1W120 00532e00
bool32_t Villager::IsPlayingFootballAndMySideHasJustScored(Creature* creature)
{
	if (!IsPlayingFootball(creature))
		return false;
	Football* football = GetFootball();
	return football != NULL && football->PlayState == Football::FOOTBALL_STATES_3 &&
	       football->ScoringSide == creature->IsOnHomeTeam();
}

// BW1W120 00532e50
bool32_t Villager::IsPlayingFootballAndOtherSideHasJustScored(Creature* creature)
{
	if (!IsPlayingFootball(creature))
		return false;
	Football* football = GetFootball();
	return football != NULL && football->PlayState == Football::FOOTBALL_STATES_3 &&
	       football->ScoringSide == !creature->IsOnHomeTeam();
}
