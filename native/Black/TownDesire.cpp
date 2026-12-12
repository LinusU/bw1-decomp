// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the functions upstream has not decompiled yet.
#include <Black/DesireFunctions.h>
#include <Black/TownDesire.h>
#include <Black/Town.h>
#include <Black/Villager.h>

// BW1W120 00da32c8
DesireFunctions DesireFunctions::Infos[TOWN_DESIRE_INFO_LAST] = {
	{"Food",
	 {},
	 &Town::CalculateDesireForFood,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyFoodDesire,
	 &Town::FoodGetDesireVillagerModification,
	 false,
	 1}, //
	{"Wood",
	 {},
	 &Town::CalculateDesireForWood,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyWoodDesire,
	 &Town::WoodGetDesireVillagerModification,
	 false,
	 1}, //
	{"Playtime",
	 {},
	 &Town::CalculateDesireForPlaytime,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyPlaytimeDesire,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0}, //
	{"Protection",
	 {},
	 &Town::CalculateDesireForProtection,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0}, //
	{"Mercy",
	 {},
	 &Town::CalculateDesireForMercy,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0}, //
	{"Abodes",
	 {},
	 &Town::CalculateDesireForAbodes,
	 &Town::CalculateActualNumberOfAbodes,
	 &Town::CalculateDesiredNumberOfAbodes,
	 &Villager::CheckSatisfyAbodesDesire,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"Civic_Buildings",
	 {},
	 &Town::CalculateDesireForCivicBuildings,
	 &Town::CalculateActualNumberOfCivicBuildings,
	 &Town::CalculateDesiredNumberOfCivicBuildings,
	 &Villager::CheckSatisfyCivicBuildings,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"Supply_Worship",
	 {},
	 &Town::CalculateDesireForSupplyWorship,
	 &Town::CalculateActualAmountForSupplyWorship,
	 &Town::CalculateDesiredAmountForSupplyWorship,
	 &Villager::CheckSatisfySuppyWorship,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"For_Children",
	 {},
	 &Town::CalculateDesireForChildren,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 1}, //
	{"To_Build",
	 {},
	 &Town::CalculateDesireToBuild,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyToBuild,
	 &Town::BuildGetDesireVillagerModification,
	 false,
	 1}, //
	{"For_Rain",
	 {},
	 &Town::CalculateDesireForRain,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"For_Sun",
	 {},
	 &Town::CalculateDesireForSun,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"Repair_Town",
	 {},
	 &Town::CalculateDesireToRepair,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyToRepair,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 1}, //
	{"Suppy_Workshop",
	 {},
	 &Town::CalculateDesireToSupplyWorkshop,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfySupplyWorkshop,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"For_Wonder",
	 {},
	 &Town::CalculateDesireForWonder,
	 NULL,
	 NULL,
	 NULL,
	 &Town::DefaultGetDesireVillagerModification,
	 false,
	 0}, //
	{"Relaxation",
	 {},
	 &Town::CalculateDesireForRelaxation,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfyRelaxation,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0}, //
	{"Sleep",
	 {},
	 &Town::CalculateDesireForSleep,
	 NULL,
	 NULL,
	 &Villager::CheckSatisfySleep,
	 &Town::DefaultGetDesireVillagerModification,
	 true,
	 0}, //
};

// BW1W120 00745710 BW1M119 01567e10
TownDesire::TownDesire()
{
	for (uint32_t desire = 0; desire < TOWN_DESIRE_INFO_LAST; desire++)
	{
		Desire[desire] = 0.0f;
		DesireCheat[desire] = 0.0f;
		DesireBoost[desire] = 0.0f;
		DesireFunctionMinimum[desire] = 0.0f;
		DesireFunctionMaximum[desire] = 0.0f;
		AlignmentChangeCount[desire] = 0;
	}
}
