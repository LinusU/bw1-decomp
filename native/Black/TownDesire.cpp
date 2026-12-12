// Native, non-matching implementations of the Town functions that upstream has not decompiled yet.
#include <Black/BuildingSite.h>
#include <Black/DesireFunctions.h>
#include <Black/Football.h>
#include <Black/Game.h>
#include <Black/Player.h>
#include <Black/Pot.h>
#include <Black/StoragePit.h>
#include <Black/Alignment.h>
#include <Black/Town.h>
#include <Black/TownInfo.h>
#include <Black/Villager.h>

// How many pots a town keeps for resources waiting to be stored.
static const int TEMPORARY_RESOURCE_STORE_POT_COUNT = 2;
// How often, in game turns, the town reassigns its worshippers.
static const uint32_t WORSHIPPER_ASSIGN_TURNS = 10;

// Game turns between shuffles of one town are offset by this many per town ID.
static const uint32_t TOWN_SHUFFLE_ID_SPREAD = 20;

// BW1W120 007489f0 BW1M119 inlined
void Town::AssignWorshippers()
{
	int worshippers_needed = GetWorshipersNeeded(true, false, NULL);
	if (worshippers_needed > 0)
	{
		AdjustWorshipersWorshipping(worshippers_needed, true, false);
	}
}

// BW1W120 00747380 BW1M119 01058050
uint32_t Town::Process()
{
	BuildingRequested = false;
	BuildingSite::CheckBuildingSites(BuildingSiteList);
	influence = GetBaseInfluence();
	ProcessAbodes();
	if (GetPlayer())
	{
		influence *= GGame::g_game->TownInfluenceMultiplier;
	}
	desire.Process();
	ProcessTownArtifacts();
	if (GGame::g_game->data.GetGameTurn() % WORSHIPPER_ASSIGN_TURNS == 0)
	{
		AssignWorshippers();
	}
	ProcessDying();
	if (FootballPitch != NULL && GGame::FootballEnabled)
	{
		static_cast<Football*>(FootballPitch)->Process();
	}
	ProcessSpellIcons();
	ProcessDesireFlags();
	ProcessPlayerInteract();
	ProcessTownRepairs();
	ProcessTownEmergency();
	UpdateAttitudeToCreature();

	for (int i = 0; i < TEMPORARY_RESOURCE_STORE_POT_COUNT; i++)
	{
		Pot* pot = TemporaryResourceStorePots[i];
		if (pot == NULL)
		{
			continue;
		}
		if (pot->IsAvailable() == 1)
		{
			StoragePit* storage_pit = GetStoragePit();
			if (pot->ResourceAmount != 0 || storage_pit == NULL || !storage_pit->IsFunctional())
			{
				continue;
			}
			pot->ToBeDeleted(false);
		}
		TemporaryResourceStorePots[i] = NULL;
	}

	MissionaryControl* next_missionary;
	for (MissionaryControl* missionary = MissionaryList.head; missionary != NULL; missionary = next_missionary)
	{
		next_missionary = missionary->next.Get();
		missionary->Process();
		if (missionary->IsAvailable() != 1)
		{
			MissionaryList.Remove(missionary);
		}
	}

	belief.Update(this);
	if (GetPlayer())
	{
		GetPlayer()->GetAlignment()->Update(*this);
	}
	if (DesireDirtyTimer)
	{
		DesireDirty = false;
	}
	DesireDirtyTimer = DesireDirty;
	if (EmptyTownTimer)
	{
		EmptyTownTimer--;
		if (EmptyTownTimer == 0)
		{
			SetTownEmpty();
		}
		else if (GetPopulation() != 0)
		{
			EmptyTownTimer = 0;
		}
	}
	if (!GetPlayer()->IsNeutral())
	{
		GGame::g_game->CheckNeedUpdateInfluence(influence, LastAddedInfluence);
	}
	if ((ID * TOWN_SHUFFLE_ID_SPREAD + GGame::g_game->data.GetGameTurn()) % GetInfo()->field_0x168 == 0)
	{
		ShuffleVillagersAroundAbodes();
	}
	return true;
}

// BW1W120 00745710 BW1M119 01567e10
TownDesire::TownDesire()
{
	for (int i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		DesireFunctionMaximum[i] = 0.0f;
		DesireFunctionMinimum[i] = 0.0f;
		DesireCheat[i] = 0.0f;
		DesireBoost[i] = 0.0f;
		Desire[i] = 0.0f;
		AlignmentChangeCount[i] = 0;
	}
}

// BW1W120 00da32c8 BW1M119 null
DesireFunctions DesireFunctions::Infos[TOWN_DESIRE_INFO_LAST] = {
	{"Food",
	 {},
	 &Town::CalculateDesireForFood,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyFoodDesire,
	 &Town::FoodGetDesireVillagerModification,
	 false,
	 1},
	{"Wood",
	 {},
	 &Town::CalculateDesireForWood,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyWoodDesire,
	 &Town::WoodGetDesireVillagerModification,
	 false,
	 1},
	{"Playtime",
	 {},
	 &Town::CalculateDesireForPlaytime,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyPlaytimeDesire,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0},
	{"Protection",
	 {},
	 &Town::CalculateDesireForProtection,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0},
	{"Mercy",
	 {},
	 &Town::CalculateDesireForMercy,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0},
	{"Abodes",
	 {},
	 &Town::CalculateDesireForAbodes,
	 &Town::CalculateActualNumberOfAbodes,
	 &Town::CalculateDesiredNumberOfAbodes,
	 &Villager::CheckSatisfyAbodesDesire,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"Civic_Buildings",
	 {},
	 &Town::CalculateDesireForCivicBuildings,
	 &Town::CalculateActualNumberOfCivicBuildings,
	 &Town::CalculateDesiredNumberOfCivicBuildings,
	 &Villager::CheckSatisfyCivicBuildings,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"Supply_Worship",
	 {},
	 &Town::CalculateDesireForSupplyWorship,
	 &Town::CalculateActualAmountForSupplyWorship,
	 &Town::CalculateDesiredAmountForSupplyWorship,
	 &Villager::CheckSatisfySuppyWorship,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"For_Children",
	 {},
	 &Town::CalculateDesireForChildren,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 1},
	{"To_Build",
	 {},
	 &Town::CalculateDesireToBuild,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyToBuild,
	 &Town::BuildGetDesireVillagerModification,
	 false,
	 1},
	{"For_Rain",
	 {},
	 &Town::CalculateDesireForRain,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"For_Sun",
	 {},
	 &Town::CalculateDesireForSun,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"Repair_Town",
	 {},
	 &Town::CalculateDesireToRepair,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyToRepair,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 1},
	{"Suppy_Workshop",
	 {},
	 &Town::CalculateDesireToSupplyWorkshop,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfySupplyWorkshop,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"For_Wonder",
	 {},
	 &Town::CalculateDesireForWonder,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0},
	{"Relaxation",
	 {},
	 &Town::CalculateDesireForRelaxation,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyRelaxation,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0},
	{"Sleep",
	 {},
	 &Town::CalculateDesireForSleep,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfySleep,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0},
};
