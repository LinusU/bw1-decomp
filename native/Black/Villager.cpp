// Native, non-matching implementations of the Villager functions that upstream has not decompiled yet.
#include <Black/Villager.h>

#include <Black/Abode.h>
#include <Black/Creature.h>
#include <Black/Football.h>
#include <Black/Town.h>
#include <Black/Rand.h>
#include <Black/Utils.h>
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

// BW1W120 00757f90
bool32_t Villager::CheckNeedNewAbode()
{
	if (IsChild())
		return false;
	Abode* current = GetAbode();
	if (current != NULL && !current->IsTooCrowded())
		return false;
	if (GetTown() == NULL)
	{
		VagrantStart();
		return true;
	}
	float  score = current != NULL ? current->CalculateScoreForAddingVillagerToAbode(this) : 0.0f;
	Abode* found = GetTown()->FindAbodeWithSpaceInTown(this, score);
	if (found != NULL)
	{
		MoveVillagerToAbode(found);
		if (GetAbode() == found)
		{
			if (IsVillagerAvailable())
				SetTopState(VILLAGER_STATE_GO_HOME);
			return true;
		}
	}
	if (!GetTown()->IsVillagerInHomelessList(this))
		MakeHomeless();
	return true;
}

#define VILLAGER_CHILD_FOLLOW_RADIUS_METRES   10.0f
#define VILLAGER_CHILD_FOLLOW_RADIUS_SCALE    0.5f
#define VILLAGER_HUNGRY_SPEED_RATIO_THRESHOLD 1.0f
#define VILLAGER_HUNGER_DEATH_LIFE            0.0f

// BW1W120 007578c0 BW1M119 0157c150
bool32_t Villager::ChildFollowsMother()
{
	if (CheckChild())
		return true;
	if (CheckChildTownDesires() == 1)
		return true;
	if (ChildGotoCreche())
		return true;
	MapCoords pos;
	if (mother != NULL && mother->IsAvailable())
	{
		pos = mother->Pos;
	}
	else if (GetAbode() != NULL)
	{
		pos = GetAbode()->Pos;
	}
	else
	{
		CheckNeedNewAbode();
		return true;
	}
	float angle = GAME_FLOAT_RAND(57, TWO_PI);
	pos += GUtils::GetPosFromAngle(angle, VILLAGER_CHILD_FOLLOW_RADIUS_METRES * VILLAGER_CHILD_FOLLOW_RADIUS_SCALE);
	if (pos.IsNavigable())
		SetupMoveToWithHug(pos, VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	return true;
}

// BW1W120 0075bcc0 BW1M119 0105a4c0
bool32_t Villager::CheckHungry()
{
	bool32_t changed_state = false;
	uint32_t turns = GetGameTurnsSinceLastChecked();
	if (turns == 0)
		return changed_state;
	const GVillagerInfo* villager_info = GetInfo();
	float                consumption = (float)turns * villager_info->GameTurnReducesFoodInBellyBy;
	float                speed_ratio = (float)speed / (float)villager_info->speed;
	// TODO(native): the original also divides the consumption by a per-player float (GPlayer + 0x74) when the
	// villager has a player; treated as 1.
	if (speed_ratio > VILLAGER_HUNGRY_SPEED_RATIO_THRESHOLD && IsMoving())
		consumption *= speed_ratio;
	food -= consumption;
	if (food < 0.0f)
		food = 0.0f;
	bool32_t hungry = food < villager_info->HungryForFood;
	if (hungry || IsPoisoned())
	{
		float hunger = 1.0f - food / villager_info->HungryForFood;
		if (hunger > 1.0f)
			hunger = 1.0f;
		ReduceLife(hunger * villager_info->HungerToLifeMultiplier, NULL);
		if (hungry)
		{
			const GVillagerStateTableInfo* state_info = &GVillagerStateTableInfo::GetInfo()[GetFinalState()];
			if (state_info->field_0xe0 != 0 &&
			    (!(Flags & VILLAGER_FLAG_DISCIPLE) ||
			     GVillagerInfo::DiscipleInfos[DiscipleType].UsesNothingToDoState != true))
			{
				changed_state = ChangeStateToFindFoodToEat();
			}
			if (food < villager_info->StarvingForFood && state_info->field_0xe4 != 0 && !changed_state)
				changed_state = ChangeStateToFindFoodToEat();
			if (GetLife() <= VILLAGER_HUNGER_DEATH_LIFE)
			{
				uint8_t      final_state = GetFinalState();
				DEATH_REASON reason = DEATH_REASON_STARVING;
				if (final_state == VILLAGER_STATE_GO_HOME_FROM_WORSHIP ||
				    final_state == VILLAGER_STATE_ARRIVES_HOME_FROM_WORSHIP ||
				    final_state == VILLAGER_STATE_SLEEP_IN_TENT_FROM_WORSHIP || (Flags & VILLAGER_FLAG_AT_WORSHIP_SITE))
				{
					reason = DEATH_REASON_CHANT;
				}
				VillagerDead(reason, GetPlayer(), GetLife(), true);
				changed_state = true;
			}
		}
	}
	SetGameTurnLastChecked();
	return changed_state;
}
