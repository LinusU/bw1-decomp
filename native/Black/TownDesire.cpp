// Native, non-matching implementations of the Town functions that upstream has not decompiled yet.
#include <Black/BuildingSite.h>
#include <Black/DesireFunctions.h>
#include <Black/Football.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/Player.h>
#include <Black/Pot.h>
#include <Black/StoragePit.h>
#include <Black/Alignment.h>
#include <Black/AbodeInfo.h>
#include <Black/InterfaceStatus.h>
#include <Black/SoundGuidance.h>
#include <Black/Utils.h>
#include <Black/Town.h>
#include <Black/TownInfo.h>
#include <Black/TownDesireFlags.h>
#include <Black/TownDesireInfo.h>
#include <Black/Villager.h>
#include <Black/Game3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/Zoomer.h>

// How many pots a town keeps for resources waiting to be stored.
static const int TEMPORARY_RESOURCE_STORE_POT_COUNT = 2;
// How often, in game turns, the town reassigns its worshippers.
static const uint32_t WORSHIPPER_ASSIGN_TURNS = 10;

// A desire trigger of zero stands for this one.
static const float MINIMUM_VILLAGER_DESIRE_TRIGGER = 0.001f;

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

// Added to every ratio so that a town with nothing yet does not divide by zero.
static const float DESIRE_RATIO_EPSILON = 0.001f;
static const float ABODE_RATIO_EPSILON = 0.00001f;
static const float RESOURCE_RATIO_EPSILON = 0.0001f;

// Desire at which the help sprites start to warn the player.
static const float LOW_RESOURCE_WARNING_DESIRE = 0.95f;
static const float LOW_RESOURCE_MAXIMUM_STRENGTH = 2.0f;
static const float LOW_FOOD_STRENGTH_OFFSET = 0.9f;
static const float LOW_WOOD_STRENGTH_OFFSET = 1.0f;

// Most of the weight the buildings the town still wants can add to the wood desire.
static const float BUILDING_WOOD_NEED_MAXIMUM = 3.0f;

// Occupancy of the abodes beyond which the town counts as full.
static const float ABODE_OCCUPANCY_MAXIMUM = 1.5f;
static const int   ABODE_BUILD_DESIRE_POWER = 4;

// Share of the town that may be homeless before an abode that needs a population is wanted.
static const float HOMELESS_SHARE_FOR_CIVIC_BUILDING = 0.2f;
static const float CIVIC_BUILDING_DESIRE_WEIGHT = 0.5f;

// BW1W120 00747f00 BW1M119 01067940
float Town::CalculateDesireForFood()
{
	float actual = (float)(uint32_t)CalculateActualAmountOfFood() + RESOURCE_RATIO_EPSILON;
	float need = 1.0f - actual / (CalculateFoodNeededForWholeTown() + RESOURCE_RATIO_EPSILON);
	if (need >= LOW_RESOURCE_WARNING_DESIRE)
	{
		GPlayer* player = GetPlayer();
		if (player != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			if (player->IsMemberOfThisPlayer(status))
			{
				status->guidance->HelpSpritesLowOnFood(*this, min(need, LOW_RESOURCE_MAXIMUM_STRENGTH) -
				                                                  LOW_FOOD_STRENGTH_OFFSET);
			}
		}
	}
	if (need < 0.0f)
	{
		return 0.0f;
	}
	if (need > 1.0f)
	{
		return 1.0f;
	}
	return need;
}

// BW1W120 00747b00 BW1M119 null
uint32_t Town::CalculateActualAmountOfWood()
{
	uint32_t    wood = (uint32_t)(stats.TotalBuildingSiteCost + stats.TotalWood);
	StoragePit* storage_pit = GetStoragePit();
	if (storage_pit != NULL)
	{
		return wood + storage_pit->GetResource(RESOURCE_TYPE_WOOD);
	}
	if (TemporaryResourceStorePots[RESOURCE_TYPE_WOOD] != NULL)
	{
		wood += TemporaryResourceStorePots[RESOURCE_TYPE_WOOD]->GetResource(RESOURCE_TYPE_WOOD);
	}
	return wood;
}

// BW1W120 00747ff0 BW1M119 01061f00
float Town::CalculateDesireForWood()
{
	float building_need =
		desire.RawDesire[TOWN_DESIRE_INFO_TO_REPAIR] + desire.RawDesire[TOWN_DESIRE_INFO_TO_BUILD] +
		desire.RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] + desire.RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] +
		desire.DesireBoost[TOWN_DESIRE_INFO_TO_REPAIR] + desire.DesireBoost[TOWN_DESIRE_INFO_TO_BUILD] +
		desire.DesireBoost[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] + desire.DesireBoost[TOWN_DESIRE_INFO_FOR_ABODES] +
		desire.DesireCheat[TOWN_DESIRE_INFO_TO_REPAIR] + desire.DesireCheat[TOWN_DESIRE_INFO_TO_BUILD] +
		desire.DesireCheat[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] + desire.DesireCheat[TOWN_DESIRE_INFO_FOR_ABODES];
	if (building_need > BUILDING_WOOD_NEED_MAXIMUM)
	{
		building_need = BUILDING_WOOD_NEED_MAXIMUM;
	}
	float craftsmen = (float)stats.NumDisciples[VILLAGER_DISCIPLE_CRAFTSMAN] + DESIRE_RATIO_EPSILON;
	float need = craftsmen / ((float)stats.NumAdults + DESIRE_RATIO_EPSILON) + building_need;
	float actual = (float)CalculateActualAmountOfWood();
	float minimum_share = min(actual / CalculateMinimumWoodNeededForWholeTown(), 1.0f);
	float maximum_share = min(actual / CalculateMaximumWoodNeededForWholeTown(), 1.0f);
	need = (1.0f - maximum_share) * ((1.0f - minimum_share) + need);
	if (need >= LOW_RESOURCE_WARNING_DESIRE)
	{
		GPlayer* player = GetPlayer();
		if (player != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			if (player->IsMemberOfThisPlayer(status))
			{
				status->guidance->HelpSpritesLowOnWood(*this, min(need, LOW_RESOURCE_MAXIMUM_STRENGTH) -
				                                                  LOW_WOOD_STRENGTH_OFFSET);
			}
		}
	}
	if (need < 0.0f)
	{
		return 0.0f;
	}
	if (need > 1.0f)
	{
		return 1.0f;
	}
	return need;
}

// BW1W120 00748210 BW1M119 01064480
float Town::CalculateDesireForAbodes()
{
	float adult_occupancy = min((float)stats.NumAdults / ((float)stats.MaxVillagersInAbodes + ABODE_RATIO_EPSILON),
	                            ABODE_OCCUPANCY_MAXIMUM);
	float child_occupancy = min((float)stats.NumChildren / ((float)stats.MaxChildrenInAbodes + ABODE_RATIO_EPSILON),
	                            ABODE_OCCUPANCY_MAXIMUM);
	float occupancy = max(adult_occupancy, child_occupancy);
	float need = (1.0f - GetRawDesire(TOWN_DESIRE_INFO_TO_BUILD)) * POWER(occupancy, ABODE_BUILD_DESIRE_POWER);
	need = (1.0f - GetDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING)) * need;
	CLAMP(need, 0.0f, 1.0f);
	return need;
}

// BW1W120 00748330 BW1M119 01071f50
float Town::CalculateDesireForCivicBuildings()
{
	uint32_t population = stats.NumChildren + stats.NumAdults;
	float    need = 0.0f;
	for (uint32_t number = 0; number < ABODE_NUMBER_LAST; number++)
	{
		if (stats.NumAbodesOfNumber[number] != 0)
		{
			continue;
		}
		int population_when_needed = GAbodeInfo::Find(tribe_type, (ABODE_NUMBER)number)->PopulationWhenNeeded;
		if (population_when_needed <= -1)
		{
			continue;
		}
		if (population_when_needed != 0 &&
		    !((float)HomelessList.count / (float)population < HOMELESS_SHARE_FOR_CIVIC_BUILDING))
		{
			continue;
		}
		if (population_when_needed > (int)population)
		{
			continue;
		}
		need = (((float)(int)(population - population_when_needed) + DESIRE_RATIO_EPSILON) /
		        ((float)population_when_needed + DESIRE_RATIO_EPSILON)) *
		           CIVIC_BUILDING_DESIRE_WEIGHT +
		       need + CIVIC_BUILDING_DESIRE_WEIGHT;
	}
	if (need < 1.0f)
	{
		return need;
	}
	return 1.0f;
}

// BW1W120 00746190 BW1M119 inlined
void TownDesire::SortRawDesires()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		sorts2[i].Modifier = DesireCheat[i];
		sorts2[i].Desire = RawDesire[i] + DesireBoost[i] + DesireCheat[i];
		sorts2[i].Type = (TOWN_DESIRE_INFO)i;
	}
	qsort(sorts2, TOWN_DESIRE_INFO_LAST, sizeof(DesireSort), QSortCompare);
}

// BW1W120 007457c0 BW1M119 010732f0
void TownDesire::LogDesiresForNetworkDebug()
{
	if (!GGlobal::Global.debug.LogTownDesire)
	{
		return;
	}
	BW1_UNIMPLEMENTED("logging the town desires for network debugging");
}

// A flag grows to its full size while the desire is shown, and tilts towards the camera.
#define TOWN_DESIRE_FLAG_SNOW_LEVEL           45
#define TOWN_DESIRE_FLAG_MAX_DESIRE           1.0f
#define TOWN_DESIRE_FLAG_ZOOM_TIME            1.0f
#define TOWN_DESIRE_FLAG_ZOOM_SPEED           0.0f
#define TOWN_DESIRE_FLAG_ZOOM_TIME_PER_TICK   0.001f
#define TOWN_DESIRE_FLAG_RISE_PER_ZOOM_METRES 4.4f
#define TOWN_DESIRE_FLAG_SHRINK_FRACTION      0.2f
#define TOWN_DESIRE_FLAG_FACE_CAMERA_ANGLE    1.5707964f
#define TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT  (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)

// BW1W120 00746d50 BW1M119 01038850
bool32_t TownDesireFlags::IsShowing()
{
	StoragePit* storage_pit = ParentTown.Get()->GetStoragePit();
	if (storage_pit != NULL && storage_pit->IsAvailable() && storage_pit->IsFunctional())
	{
		float shown = HeightZoomer.CurrentValue;
		return !(shown < GetDesireInfo()->ShowsAfterPercent);
	}
	return false;
}

// BW1W120 00746a30 BW1M119 01038e10
void TownDesireFlags::Draw()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->MaxSnowLevel = TOWN_DESIRE_FLAG_SNOW_LEVEL;
		Game3dObject->SnowLevelScale = TOWN_DESIRE_FLAG_SNOW_LEVEL;
	}
	bool32_t showing = IsShowing();
	if (!showing)
	{
		HeightZoomer.SetPosition(Desire);
		return;
	}
	if (!(Desire < TOWN_DESIRE_FLAG_MAX_DESIRE))
	{
		Desire = TOWN_DESIRE_FLAG_MAX_DESIRE;
	}
	HeightZoomer.SetDestinationWithSpeedAndTime(Desire, TOWN_DESIRE_FLAG_ZOOM_SPEED, TOWN_DESIRE_FLAG_ZOOM_TIME);
	HeightZoomer.Update(LH3DTech::g_game_time_inc * TOWN_DESIRE_FLAG_ZOOM_TIME_PER_TICK);
	float height = HeightZoomer.CurrentValue;

	MapCoords raised = Pos;
	raised.altitude = height * TOWN_DESIRE_FLAG_RISE_PER_ZOOM_METRES + Pos.altitude;
	LHPoint position((float)raised.x * TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT,
	                 LH3DIsland::GetAltitude(raised) + raised.altitude,
	                 (float)raised.z * TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT);
	float   to_camera_x = LH3DTech::g_camera.pos.x - position.x;
	float   to_camera_z = LH3DTech::g_camera.pos.z - position.z;
	((LH3DObject*)Game3dObject)
		->SetPosition(position, atan2f(to_camera_z, to_camera_x) + TOWN_DESIRE_FLAG_FACE_CAMERA_ANGLE, 1.0f);
	LH3DIsland::GetColorAndSpecularWithFog((const LHPoint*)&Game3dObject->matrix._41, &Game3dObject->color,
	                                       &Game3dObject->specular);

	float shows_after = GetDesireInfo()->ShowsAfterPercent;
	float shrink_below = (1.0f - shows_after) * TOWN_DESIRE_FLAG_SHRINK_FRACTION;
	if (height < shrink_below)
	{
		float    scale = (height - shows_after) / (shrink_below - shows_after);
		LHMatrix saved_matrix = Game3dObject->matrix;
		Game3dObject->matrix.ScaleMatrixOnly(scale);
		Game3dObject->AddForDrawing(this);
		Game3dObject->matrix = saved_matrix;
	}
	else
	{
		Game3dObject->AddForDrawing(this);
	}
}

// Whether the villager can do something that satisfies one of the town's desires that is strong enough. The
// desires are tried from the strongest, and the search stops at the first that is no longer above its trigger.
// BW1W120 00745ff0 BW1M119 010789f0
bool32_t TownDesire::CheckVillagerNeededForTownDesire(Villager* villager, float trigger)
{
	if (trigger == 0.0f)
	{
		trigger = MINIMUM_VILLAGER_DESIRE_TRIGGER;
	}
	bool32_t is_child = villager->IsChild();
	for (uint32_t desire = 0; desire < TOWN_DESIRE_INFO_LAST; desire++)
	{
		GTownDesireInfo* info = sorts[desire].GetInfo();
		float            threshold = trigger + info->DesireTriggersVillagerAction;
		if (threshold >= 1.0f)
		{
			threshold = 1.0f;
		}
		DesireFunctions* functions = info->GetDesireFunctions();
		if (is_child && !functions->AllowChildren)
		{
			continue;
		}
		if (functions->CheckSatisfyDesire == NULL)
		{
			continue;
		}
		if (GetTemporaryDesireVillagerModification((TOWN_DESIRE_INFO)desire) * sorts[desire].Desire <= threshold)
		{
			return false;
		}
		if ((villager->*functions->CheckSatisfyDesire)() == 1)
		{
			return true;
		}
	}
	return false;
}
