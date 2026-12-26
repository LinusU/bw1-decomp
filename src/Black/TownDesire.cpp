#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "TownDesire.h"
#include "TownDesireFlags.h"
#include "TownDesireInfo.h"
#include "Abode.h"
#include "AlignmentHistory.h"
#include "Artifact.h"
#include "Creche.h"
#include "DesireFunctions.h"
#include "Game.h"
#include "GameInfo.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameStats.h"
#include "InterfaceStatus.h"
#include "GameReturns.h"
#include "Landscape.h"
#include "PlannedMultiMapFixed.h"
#include "Pot.h"
#include "Player.h"
#include "PrayerSiteInfo.h"
#include "Setup.h"
#include "SoundGuidance.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownCentre.h"
#include "TownInfo.h"
#include "TownSpellIcon.h"
#include "TribeInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerInfo.h"
#include "VillagerStates.h"
#include "WorshipSite.h"
#include <stdlib.h>   /* For qsort */
#include <stdio.h>    /* For sprintf */
#include <string.h>   /* For _stricmp, strlen */
#include "SafeDisc.h" /* For SafeDiscMarker, SafeDiscRecord */

#include <windows.h> /* For max, min */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/Zoomer.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>

#include "AbodeInfo.h"
#include "Alignment.h"
#include "BuildingSite.h"
#include "Creature3D.h"
#include "Football.h"
#include "Global.h"

#define TOWN_DESIRE_FLAG_SNOW_LEVEL           45
#define TOWN_DESIRE_FLAG_MAX_DESIRE           1.0f
#define TOWN_DESIRE_FLAG_ZOOM_TIME            1.0f
#define TOWN_DESIRE_FLAG_ZOOM_SPEED           0.0f
#define TOWN_DESIRE_FLAG_ZOOM_TIME_PER_TICK   0.001f
#define TOWN_DESIRE_FLAG_RISE_PER_ZOOM_METRES 4.4f
#define TOWN_DESIRE_FLAG_SHRINK_FRACTION      0.2f
#define TOWN_DESIRE_FLAG_FACE_CAMERA_ANGLE    1.5707964f
#define TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT  (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)

#define TEMPORARY_RESOURCE_STORE_POT_COUNT 2
#define WORSHIPPER_ASSIGN_TURNS            10
#define MINIMUM_VILLAGER_DESIRE_TRIGGER    0.001f
#define TOWN_SHUFFLE_ID_SPREAD             20
#define DESIRE_RATIO_EPSILON               0.001f
#define ABODE_RATIO_EPSILON                0.00001f
#define RESOURCE_RATIO_EPSILON             0.0001f
#define LOW_RESOURCE_WARNING_DESIRE        0.95f
#define LOW_RESOURCE_MAXIMUM_STRENGTH      2.0f
#define LOW_FOOD_STRENGTH_OFFSET           0.9f
#define LOW_WOOD_STRENGTH_OFFSET           1.0f
#define BUILDING_WOOD_NEED_MAXIMUM         3.0f
#define ABODE_OCCUPANCY_MAXIMUM            1.5f
#define ABODE_BUILD_DESIRE_POWER           4
#define HOMELESS_SHARE_FOR_CIVIC_BUILDING  0.2f
#define CIVIC_BUILDING_DESIRE_WEIGHT       0.5f

#if defined(VERSION_BW1W100)
static SafeDiscRecord Record = {
	/* Seed */ {{0x17, 0x33, 0x5f, 0x7a, 0x5f, 0x6d, 0x2b, 0x7a, 0x1e, 0x15, 0xca, 0xf4,
                 0xf5, 0x0a, 0x70, 0x6f, 0x5d, 0xcc, 0x7c, 0xe9, 0x73, 0xff, 0xdb, 0x63}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa4, // runtime value
	/* Unk1 */ {0x65, 0x9a, 0x58, 0xb9, 0x98, 0xf9, 0xd2, 0xce, 0xdb, 0x48, 0x4d, 0xe7, 0xfe, 0xb7, 0xc7, 0xfd,
                0x31, 0x17, 0x42, 0xa4, 0xf6, 0x5b, 0xbc, 0xfa, 0x98, 0xd5, 0x36, 0x62, 0x9b, 0x7b, 0xb1},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x75, 0xda, 0xeb, 0x9c, 0xec, 0xb7, 0x85, 0x62, 0x76, 0xc7, 0x7d, 0x6a, 0x5e, 0x94, 0x03, 0xb5},
	/* ANext */ 0x097b43d3,    // runtime value
	/* BWrapVA */ 0x8443f04a,  // runtime value
	/* CDesc */ 0xfe02c731,    // runtime value
	/* DRuntime */ 0x7997a578, // runtime value
	/* EStatic */ 0xf34bfd3f,
	/* FStatic */ 0x6dab3056,
	/* Cookie */ {0x65, 0x18, 0xbc, 0x2f, 0x7c}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord Record = {
	/* Seed */ {{0x24, 0x69, 0x72, 0x3c, 0x34, 0x76, 0xf3, 0x3c, 0x48, 0xe7, 0x65, 0x78,
                 0x8c, 0x81, 0x24, 0xb5, 0x91, 0xa4, 0xc9, 0xf1, 0xb4, 0x0d, 0x3c, 0x2e}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xf9, // runtime value
	/* Unk1 */ {0xdf, 0x20, 0xa7, 0x21, 0x49, 0x93, 0xe3, 0x45, 0xa2, 0x15, 0x20, 0x69, 0x1b, 0x78, 0x5c, 0x8c,
                0x84, 0xea, 0x98, 0x50, 0x57, 0x6f, 0xd5, 0x05, 0x56, 0xcf, 0x11, 0x02, 0xf0, 0x1a, 0x4e},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x72, 0x12, 0x21, 0x3e, 0xc3, 0x6b, 0x67, 0xe0, 0x58, 0xc8, 0x72, 0xf8, 0x70, 0x1e, 0x45, 0xe1},
	/* ANext */ 0xe0022488,    // runtime value
	/* BWrapVA */ 0x31143c18,  // runtime value
	/* CDesc */ 0x6e34c8dc,    // runtime value
	/* DRuntime */ 0xaa22949a, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x216624a8,
	/* Cookie */ {0xcc, 0x16, 0x11, 0x60, 0xf0}, // runtime value
	/* Unk3 */ {0x7f, 0x83, 0x9c, 0x1a, 0xad, 0x7a, 0x0c, 0xf1},
};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord Record = {
	/* Seed */ {{0x8b, 0x44, 0x97, 0xff, 0x3a, 0x5a, 0xb3, 0xa8, 0xb9, 0x74, 0x24, 0x57,
                 0x71, 0xe9, 0x5d, 0x51, 0x29, 0x5e, 0x78, 0xfa, 0xe7, 0xd2, 0x84, 0xa3}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x9c,
	/* Unk1 */ {0x47, 0xa3, 0x4c, 0x57, 0xbc, 0xcf, 0xf5, 0x0d, 0x21, 0xfa, 0x9e, 0xca, 0xa5, 0x36, 0x46, 0x82,
                0x1a, 0x5d, 0xef, 0x00, 0x00, 0x00, 0x00, 0x79, 0x1e, 0xbd, 0x9b, 0xf0, 0x03, 0x84, 0x41, 0xaf,
                0x78, 0xa0, 0xea, 0x00, 0xb2, 0xc6, 0x03, 0xee, 0xa9, 0x0e, 0x93, 0x1d, 0x62, 0xab, 0x3c, 0xd4,
                0xd6, 0x77, 0xe4, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf7, 0x7b, 0xdf, 0x80, 0x59,
                0x31, 0xb6, 0x50, 0x1f, 0x9f, 0xff, 0x41, 0x5e, 0x54, 0xa4, 0xc6, 0x2e, 0x93, 0xe8, 0xda, 0x2e,
                0x93, 0xe8, 0xda, 0xe5, 0x07, 0x37, 0x82, 0x9c, 0x7c, 0x53, 0x2b},
};
#endif

GTownDesireInfo GTownDesireInfo::InfoList[TOWN_DESIRE_INFO_LAST];

bool TownDesireFlags::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t TownDesireFlags::CreatureMustAvoid(Creature*)
{
	return false;
}

GBaseInfo* GTownDesireInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TOWN_DESIRE_INFO_LAST;
	return InfoList;
}

TownDesire::~TownDesire() {}

void TownDesire::Init(Town* town)
{
	this->town = town;
}

void TownDesire::ProcessDesire(unsigned long desire)
{
	if (VillagerStateAmount[desire] < 0.0f)
	{
		VillagerStateAmount[desire] = 0.0f;
	}
	PreviousVillagerStateAmount[desire] = VillagerStateAmount[desire];
	PreviousVillagerStateCount[desire] = VillagerStateCount[desire];

	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	if (functions->CalculateActualAmount != NULL)
	{
		Town&          receiver = *town;
		const uint32_t actualAmount = (receiver.*functions->CalculateActualAmount)();
		DesireFunctionMinimum[desire] = static_cast<float>(actualAmount);
	}
	if (functions->CalculateDesiredAmount != NULL)
	{
		Town&          receiver = *town;
		const uint32_t desiredAmount = (receiver.*functions->CalculateDesiredAmount)();
		DesireFunctionMaximum[desire] = static_cast<float>(desiredAmount);
	}
	const float calculatedDesire = CallDesireFunction(desire);
	Desire[desire] = calculatedDesire;
	const int previousChecksum = static_cast<int>(Town::CheckSum);
	const int updatedChecksum = static_cast<int>(previousChecksum + calculatedDesire);
	Town::CheckSum = static_cast<uint32_t>(updatedChecksum);
}

float TownDesire::CallDesireFunction(uint32_t desire)
{
	static_cast<void>(GetInfo(desire));
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	if (functions->CalculateDesire != NULL)
	{
		Town&           receiver = *town;
		const float     baseDesire = (receiver.*functions->CalculateDesire)();
		const ptrdiff_t tribeIndex = town->GetTribe() - GTribeInfo::GetInfo();
		float           rawDesire = GetInfo(desire)->TribeMultiplier[tribeIndex];
		rawDesire *= baseDesire;
		RawDesire[desire] = rawDesire;
		float adjustedDesire = rawDesire * GetDesireVillagerModification(static_cast<TOWN_DESIRE_INFO>(desire));
		CLAMP(adjustedDesire, -1.0f, 1.0f);
		return adjustedDesire;
	}
	return 0.0f;
}

TOWN_DESIRE_INFO TownDesire::GetMostDesired() const
{
	TOWN_DESIRE_INFO mostDesired = TOWN_DESIRE_INFO_NONE;
	float            best = 0.0f;
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (Desire[i] > best)
		{
			best = Desire[i];
			mostDesired = (TOWN_DESIRE_INFO)i;
		}
	}
	return mostDesired;
}

TOWN_DESIRE_INFO TownDesire::GetMostSignificantRawDesire(float minimum)
{
	if (sorts2[0].Desire >= minimum)
	{
		return sorts2[0].Type;
	}
	return TOWN_DESIRE_INFO_NONE;
}

GTownDesireInfo* TownDesire::GetInfo(unsigned long desire) const
{
	return &GTownDesireInfo::GetInfo()[desire];
}

int TownDesire::QSortCompare(const void* a, const void* b)
{
	const DesireSort* first = (const DesireSort*)a;
	const DesireSort* second = (const DesireSort*)b;
	if (first->Desire < second->Desire)
	{
		return 1;
	}
	if (first->Desire == second->Desire)
	{
		return 0;
	}
	return -1;
}

void TownDesire::Process()
{
	const uint32_t villagersOutsideWorship =
		town->GetPopulation() - town->NumVillagersOnWayToWorshipSite - town->WorshipCount;
	OverallDesire = static_cast<float>(villagersOutsideWorship);
	for (unsigned long i = 0; i < TOWN_DESIRE_INFO_LAST; ++i)
	{
		ProcessDesire(i);
	}
	SortDesires();
	SortRawDesires();
	LogDesiresForNetworkDebug();

	const uint32_t satisfactionSampleInterval = 50;
	if (GGame::g_game->data.GetGameTurn() % satisfactionSampleInterval != 0 || town == NULL)
	{
		return;
	}

	Town*    currentTown = town;
	GPlayer* player = currentTown->GetPlayer();
	if (player == NULL)
	{
		return;
	}

	const float housingNeed =
		max(RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] + DesireBoost[TOWN_DESIRE_INFO_FOR_ABODES] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_ABODES],
	        RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] + DesireBoost[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING]);
	const float dangerNeed =
		max(RawDesire[TOWN_DESIRE_INFO_FOR_MERCY] + DesireBoost[TOWN_DESIRE_INFO_FOR_MERCY] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_MERCY],
	        RawDesire[TOWN_DESIRE_INFO_FOR_PROTECTION] + DesireBoost[TOWN_DESIRE_INFO_FOR_PROTECTION] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_PROTECTION]);
	const float foodNeed = RawDesire[TOWN_DESIRE_INFO_FOR_FOOD] + DesireBoost[TOWN_DESIRE_INFO_FOR_FOOD] +
	                       DesireCheat[TOWN_DESIRE_INFO_FOR_FOOD];
	const float foodNeedWeight = 2.0f;
	const float dissatisfaction =
		(foodNeed * foodNeedWeight + RawDesire[TOWN_DESIRE_INFO_FOR_WOOD] + DesireBoost[TOWN_DESIRE_INFO_FOR_WOOD] +
	     DesireCheat[TOWN_DESIRE_INFO_FOR_WOOD] + housingNeed + dangerNeed) /
		currentTown->GetInfo()->VillagerDissatisfactionDivisor;
	GameStats* stats = player->GetStats();
	++stats->NumVillagerSatisfactionSamples;
	stats->TotalVillagerSatisfaction += 1.0f - dissatisfaction;
	const bool exceedsGuidanceThreshold = dissatisfaction > currentTown->GetInfo()->VillagerUnhappyGuidanceThreshold;
	if (!exceedsGuidanceThreshold)
	{
		return;
	}

	GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
	if (player->IsMemberOfThisPlayer(status))
	{
		const float guidanceStrengthOffset = 0.6f;
		status->guidance->HelpSpritesVillagerUnhappy(*town, dissatisfaction - guidanceStrengthOffset);
	}
}

void TownDesire::SortDesires()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		sorts[i].Modifier = DesireCheat[i] + DesireBoost[i];
		sorts[i].Desire = Desire[i] + DesireCheat[i] + DesireBoost[i];
		sorts[i].Type = (TOWN_DESIRE_INFO)i;
	}
	qsort(sorts, TOWN_DESIRE_INFO_LAST, sizeof(DesireSort), QSortCompare);
}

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

GTownDesireInfo* DesireSort::GetInfo() const
{
	return &GTownDesireInfo::GetInfo()[Type];
}

DesireFunctions DesireFunctions::Infos[TOWN_DESIRE_INFO_LAST] = {
	{"Food",
     {0},
     &Town::CalculateDesireForFood,
     NULL,
     NULL,
     &Villager::CheckSatisfyFoodDesire,
     &Town::FoodGetDesireVillagerModification,
     false,
     1},
	{"Wood",
     {0},
     &Town::CalculateDesireForWood,
     NULL,
     NULL,
     &Villager::CheckSatisfyWoodDesire,
     &Town::WoodGetDesireVillagerModification,
     false,
     1},
	{"Playtime",
     {0},
     &Town::CalculateDesireForPlaytime,
     NULL,
     NULL,
     &Villager::CheckSatisfyPlaytimeDesire,
     &Town::DefaultGetDesireVillagerModification,
     true,
     0},
	{"Protection",
     {0},
     &Town::CalculateDesireForProtection,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     true,
     0},
	{"Mercy",
     {0},
     &Town::CalculateDesireForMercy,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     true,
     0},
	{"Abodes",
     {0},
     &Town::CalculateDesireForAbodes,
     &Town::CalculateActualNumberOfAbodes,
     &Town::CalculateDesiredNumberOfAbodes,
     &Villager::CheckSatisfyAbodesDesire,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"Civic_Buildings",
     {0},
     &Town::CalculateDesireForCivicBuildings,
     &Town::CalculateActualNumberOfCivicBuildings,
     &Town::CalculateDesiredNumberOfCivicBuildings,
     &Villager::CheckSatisfyCivicBuildings,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"Supply_Worship",
     {0},
     &Town::CalculateDesireForSupplyWorship,
     &Town::CalculateActualAmountForSupplyWorship,
     &Town::CalculateDesiredAmountForSupplyWorship,
     &Villager::CheckSatisfySuppyWorship,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"For_Children",
     {0},
     &Town::CalculateDesireForChildren,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     false,
     1},
	{"To_Build",
     {0},
     &Town::CalculateDesireToBuild,
     NULL,
     NULL,
     &Villager::CheckSatisfyToBuild,
     &Town::BuildGetDesireVillagerModification,
     false,
     1},
	{"For_Rain",
     {0},
     &Town::CalculateDesireForRain,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"For_Sun",
     {0},
     &Town::CalculateDesireForSun,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"Repair_Town",
     {0},
     &Town::CalculateDesireToRepair,
     NULL,
     NULL,
     &Villager::CheckSatisfyToRepair,
     &Town::DefaultGetDesireVillagerModification,
     false,
     1},
	{"Suppy_Workshop",
     {0},
     &Town::CalculateDesireToSupplyWorkshop,
     NULL,
     NULL,
     &Villager::CheckSatisfySupplyWorkshop,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"For_Wonder",
     {0},
     &Town::CalculateDesireForWonder,
     NULL,
     NULL,
     NULL,
     &Town::DefaultGetDesireVillagerModification,
     false,
     0},
	{"Relaxation",
     {0},
     &Town::CalculateDesireForRelaxation,
     NULL,
     NULL,
     &Villager::CheckSatisfyRelaxation,
     &Town::DefaultGetDesireVillagerModification,
     true,
     0},
	{"Sleep",
     {0},
     &Town::CalculateDesireForSleep,
     NULL,
     NULL,
     &Villager::CheckSatisfySleep,
     &Town::DefaultGetDesireVillagerModification,
     true,
     0},
};

DesireFunctions* GTownDesireInfo::GetDesireFunctions() const
{
	return &DesireFunctions::GetInfo()[this - GTownDesireInfo::GetInfo()];
}

DesireSort* TownDesire::GetSortedDesire(uint32_t index)
{
	return &sorts[index];
}

float TownDesire::GetDesireSignificanceToVillager(TOWN_DESIRE_INFO desire)
{
	float significance =
		Desire[desire] + DesireCheat[desire] + DesireBoost[desire] - GetInfo(desire)->DesireTriggersVillagerAction;
	return max(significance, 0.0f);
}

float TownDesire::CalculateAverageTownNeeds()
{
	float needs = (RawDesire[TOWN_DESIRE_INFO_FOR_FOOD] + RawDesire[TOWN_DESIRE_INFO_FOR_WOOD] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_PROTECTION] + RawDesire[TOWN_DESIRE_INFO_FOR_MERCY] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] + RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_SUPPLY_WORSHIP] + RawDesire[TOWN_DESIRE_INFO_TO_BUILD] +
	               RawDesire[TOWN_DESIRE_INFO_TO_REPAIR] + RawDesire[TOWN_DESIRE_INFO_TO_SUPPLY_WORKSHOP]) /
	              5.0f;
	if (needs < 0.0f)
	{
		return 0.0f;
	}
	if (needs > 1.0f)
	{
		return 1.0f;
	}
	return needs;
}

int TownDesire::GetDesireFromText(char* desireName)
{
	int desireIndex = 0;
	for (const DesireFunctions* entry = DesireFunctions::GetInfo();
	     entry < &DesireFunctions::GetInfo()[TOWN_DESIRE_INFO_LAST]; ++entry)
	{
		if (_stricmp(desireName, entry->Name) == 0)
		{
			return desireIndex;
		}
		++desireIndex;
	}
	return TOWN_DESIRE_INFO_NONE;
}

TownDesireFlags::~TownDesireFlags()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

void TownDesireFlags::ToBeDeleted(bool32_t delete_now)
{
	Object::ToBeDeleted(delete_now);
}

uint32_t TownDesireFlags::Process()
{
	Desire = 0.0f;
	return true;
}

GTownDesireInfo* TownDesireFlags::GetDesireInfo() const
{
	return &GTownDesireInfo::GetInfo()[DesireType];
}

void TownDesireFlags::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	Game3dObject->SetCastDynamicShadow(false);
}

HELP_TEXT TownDesireFlags::GetQueryFirstEnumText()
{
	return GetDesireInfo()->HelpStartEnum;
}

HELP_TEXT TownDesireFlags::GetQueryLastEnumText()
{
	return GetDesireInfo()->HelpEndEnum;
}

unsigned long TownDesireFlags::GetQueryStatEnumText()
{
	return GetDesireInfo()->HelpStatEnum;
}

uint32_t TownDesireFlags::GetFOVHelpMessageSet()
{
	return GetDesireInfo()->HelpMessage;
}

uint32_t TownDesireFlags::GetFOVHelpCondition()
{
	return GetDesireInfo()->HelpCondition;
}

HELP_TEXT TownDesireFlags::GetToolTipForFlagDesire()
{
	switch (DesireType)
	{
	case TOWN_DESIRE_INFO_FOR_FOOD:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_FOOD_DESIRE);
	case TOWN_DESIRE_INFO_FOR_WOOD:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_WOOD_DESIRE);
	case TOWN_DESIRE_INFO_FOR_ABODES:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_EXPANSION_DESIRE);
	case TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_CIVIC_BUILDING_DESIRE);
	case TOWN_DESIRE_INFO_FOR_PROTECTION:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_PROTECTION_DESIRE);
	case TOWN_DESIRE_INFO_FOR_MERCY:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_MERCY_DESIRE);
	case TOWN_DESIRE_INFO_FOR_CHILDREN:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_CHILDREN_DESIRE);
	}
	return HELP_TEXT_NONE;
}

bool32_t TownDesireFlags::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WritePtr((GameThing*)ParentTown.Get());
		file.WriteIt(Slot);
		file.WriteIt(Desire);
		file.WriteIt(DesireType);
		file.WriteIt(Mesh);
		return true;
	}
	return false;
}

bool32_t TownDesireFlags::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadPtr((GameThing**)&ParentTown);
		file.ReadIt(Slot);
		file.ReadIt(Desire);
		file.ReadIt(DesireType);
		file.ReadIt(Mesh);
		return true;
	}
	return false;
}

TownDesireFlags::TownDesireFlags(Town* town, const MapCoords& coords, TOWN_DESIRE_INFO type, unsigned long slot,
                                 MESH_LIST mesh)
	: Object(coords, GPrayerSiteInfo::GetInfo())
{
	DesireType = type;
	Slot = slot;
	Mesh = mesh;
	SetScale(GetDesireInfo()->WorshipSiteScale);
	ParentTown = town;
	HeightZoomer.SetPosition(0.0f);
}

TownDesireFlags* TownDesireFlags::Create(Town* town, TOWN_DESIRE_INFO type, unsigned long slot)
{
	MapCoords        coords = town->GetTownNeedsPos(slot);
	TownDesireFlags* flags =
		NEW(1017) TownDesireFlags(town, coords, type, slot, GTownDesireInfo::GetInfo()[type].WorshipSiteMesh);
	if (flags != NULL)
	{
		flags->CallVirtualFunctionsForCreation(coords);
		Game3DObject* object = flags->Game3dObject;
		LHPoint       point;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
		object->LH3DObject::SetPosition(point, 0.0f, 1.0f);
		return flags;
	}
	return NULL;
}

float TownDesire::GetDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	return (town->*functions->GetVillagerModification)(desire);
}

float Town::FoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const GVillagerInfo& farmerInfo = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE];
	const float          supplyBias = 0.0001f;
	float availableFood = farmerInfo.MaxFoodCarried * desire.VillagerStateAmount[desire_type] + supplyBias;
	availableFood +=
		GetStoragePit() != NULL ? static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD)) : 0.0f;
	float suppliedFraction = availableFood / (CalculateFoodNeededForWholeTown() + supplyBias);
	return 1.0f - min(1.0f, suppliedFraction);
}

float Town::WoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const GVillagerInfo& farmerInfo = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE];
	const float          supplyBias = 0.0001f;
	float availableWood = farmerInfo.MaxWoodCarried * desire.VillagerStateAmount[desire_type] + supplyBias;
	availableWood +=
		GetStoragePit() != NULL ? static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_WOOD)) : 0.0f;
	float suppliedFraction = availableWood / (CalculateMaximumWoodNeededForWholeTown() + supplyBias);
	return 1.0f - min(1.0f, suppliedFraction);
}

void Town::ProcessDying()
{
	Villager* villager = ExtraVillagerList.Get();
	while (villager != NULL)
	{
		Villager* next = villager->next.Get();
		if (villager->IsAvailable())
		{
			if (villager->CallState() == GAME_RETURNS_TO_BE_DELETED)
			{
				ExtraVillagerList.Remove(villager);
				villager->ToBeDeleted(false);
			}
		}
		else
		{
			ExtraVillagerList.Remove(villager);
		}
		villager = next;
	}
}

void Town::ProcessAbodes()
{
	if (GGame::g_game->data.GetGameTurn() % GetInfo()->AbodeProcessIntervalInTurns == 0)
	{
		FOREACH_LH_LIST_HEAD(Abode, abode, AbodeList)
		{
			abode->Process();
#ifndef VERSION_BW1W100
			if (ZeroBaseInfluence)
			{
				continue;
			}
#endif
			influence += abode->GetInfluence();
		}
	}
}

void Town::ProcessSpellIcons()
{
	FOREACH_LH_LIST_HEAD(TownSpellIcon, icon, SpellIconList)
	{
		icon->Process();
	}
}

void Town::Draw()
{
	DrawTownArtifacts();
}

void Town::DrawTownArtifacts()
{
	FOREACH_LH_LIST_HEAD(TownArtifact, artifact, ArtifactList)
	{
		artifact->Draw();
	}
}

void Town::ProcessTownArtifacts()
{
	FOREACH_LH_LIST_HEAD_SAFE(TownArtifact, artifact, ArtifactList)
	{
		artifact->Process();
	}
}

float Town::CalculateInfluence(const MapCoords& pos, int)
{
	float distance = Pos.GetDistance(pos);
	if (distance < GetInfluence())
	{
		return GetInfluence();
	}
	return 0.0f;
}

int Town::CalculateFoodSpareForWorship()
{
	int spareFood = 0;
	if (GetStoragePit() != NULL)
	{
		const float storedFood = static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD));
		spareFood = static_cast<int>(storedFood - stats.FoodReqiredForDinner);
		if (spareFood < 0)
		{
			spareFood = 0;
		}
	}
	return spareFood;
}

uint32_t Town::CalculateActualAmountOfFood()
{
	const int townFood = static_cast<int>(stats.TotalFood);
	uint32_t  availableFood = static_cast<uint32_t>(townFood);
	if (GetStoragePit() != NULL)
	{
		availableFood += GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD);
	}
	else if (TemporaryResourceStorePots[RESOURCE_TYPE_FOOD] != NULL)
	{
		availableFood += TemporaryResourceStorePots[RESOURCE_TYPE_FOOD]->GetResource(RESOURCE_TYPE_FOOD);
	}
	return availableFood;
}

uint32_t Town::CalculateActualAmountForSupplyWorship()
{
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL)
	{
		WorshipSite* site = GetWorshipSite();
		if (site != NULL)
		{
			static_cast<void>(site->GetWorshipSpeed());
			const float storedFood = static_cast<float>(storagePit->GetResource(RESOURCE_TYPE_FOOD));
			return static_cast<uint32_t>(storedFood);
		}
	}
	return 0;
}

uint32_t Town::CalculateDesiredAmountForSupplyWorship()
{
	return static_cast<uint32_t>(GetFoodNeededByWorshipSite());
}

float Town::CalculateFoodNeededForWholeTown()
{
	return GetInfo()->DinnerFoodReserveMultiplier * stats.FoodReqiredForDinner;
}

float Town::CalculateMaximumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MaximumWoodReserve;
}

float Town::CalculateMinimumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MinimumWoodReserve;
}

uint32_t Town::CalculateActualNumberOfBuildings()
{
	return AbodeList.count;
}

#if !defined(VERSION_BW1W100)
uint32_t Town::CalculateDesiredNumberOfBuildings()
{
	if (NearestTown != NULL)
	{
		uint32_t actualBuildings = CalculateActualNumberOfBuildings();
		uint32_t neighborBuildings = static_cast<Town*>(NearestTown)->CalculateActualNumberOfBuildings();
		if (neighborBuildings > actualBuildings)
		{
			return neighborBuildings;
		}
		return actualBuildings;
	}
	return CalculateActualNumberOfBuildings();
}
#endif

uint32_t Town::CalculateActualNumberOfAbodes()
{
	return stats.NumAbodes;
}

uint32_t Town::CalculateDesiredNumberOfAbodes()
{
	const float capacityBias = 0.001f;
	return static_cast<uint32_t>((stats.GetAverageAbodeSize() + static_cast<float>(stats.NumAbodes) + capacityBias) /
	                             (static_cast<float>(stats.TotalSpaceLeftInAbodes) + capacityBias));
}

uint32_t Town::CalculateActualNumberOfCivicBuildings()
{
	return stats.NumCivicBuildings;
}

uint32_t Town::CalculateDesiredNumberOfCivicBuildings()
{
	return stats.NumPlannedCivicBuildings;
}

float Town::CalculateDesireForFood()
{
	float actual = static_cast<float>(CalculateActualAmountOfFood()) + RESOURCE_RATIO_EPSILON;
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
	CLAMP(need, 0.0f, 1.0f);
	return need;
}

float Town::CalculateDesireToSupplyWorkshop()
{
	return 0.0f;
}

float Town::CalculateDesireForSun()
{
	return 0.0f;
}

float Town::CalculateDesireForRain()
{
	return 0.0f;
}

float Town::CalculateDesireForSupplyWorship()
{
	return 0.0f;
}

float Town::CalculateDesireForProtection()
{
	return OtherInteractionTotal;
}

float Town::CalculateDesireForMercy()
{
	return OwnerInteractionTotal;
}

float Town::CalculateDesireForPlaytime()
{
	const uint32_t playtimeStartTurn = 4000;
	const bool32_t needsBelowActionThresholds =
		GetDesire(TOWN_DESIRE_INFO_FOR_FOOD) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_FOOD)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_WOOD) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_WOOD)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_ABODES) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_ABODES)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_TO_BUILD) < desire.GetInfo(TOWN_DESIRE_INFO_TO_BUILD)->DesireTriggersVillagerAction;
	if (!needsBelowActionThresholds)
	{
		return 0.0f;
	}
	if (GGame::g_game->data.GetGameTurn() > playtimeStartTurn)
	{
		return 0.1f;
	}
	return 0.0f;
}

float Town::CalculateDesireForChildren()
{
	float childDesire = 1.0f;
	float foodNeed = min(GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD), 1.0f);
	if (foodNeed > 0.0f)
	{
		childDesire *= 1.0f - foodNeed;
	}
	const float childCapacityWeight = stats.NumChildren < stats.MaxChildrenInAbodes ? 1.0f : 0.0f;
	const float adultCapacityWeight = stats.NumAdults < stats.MaxVillagersInAbodes ? 1.0f : 0.5f;
	const float protectionDesire = max(GetDesire(TOWN_DESIRE_INFO_FOR_PROTECTION), 0.0f);
	const float mercyDesire = max(GetDesire(TOWN_DESIRE_INFO_FOR_MERCY), 0.0f);
	const float safetyWeight = (1.0f - mercyDesire) * (1.0f - protectionDesire);
	const float alignmentWeight = 0.5f;
	const float alignmentAdjustment =
		GetPlayer() != NULL ? POWER(GetPlayer()->GetAlignmentValue(), 3) * alignmentWeight : 0.0f;
	childDesire = (1.0f + alignmentAdjustment) * GetTribalPower(TRIBE_TYPE_INDIAN) * safetyWeight *
	              adultCapacityWeight * childCapacityWeight * childDesire;
	if (creche == NULL || creche->IsFunctional() != true)
	{
		const float nonfunctionalCrecheWeight = 0.5f;
		childDesire *= nonfunctionalCrecheWeight;
	}
	CLAMP(childDesire, 0.0f, 1.0f);
	return childDesire;
}

float Town::CalculateDesireForWonder()
{
	float belief = GetBeliefInPlayer(GetPlayer());
	float otherNeeds = GetDesire(TOWN_DESIRE_INFO_FOR_ABODES);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
	const float needPenalty = min(otherNeeds * 0.5f, 0.5f);
	return (1.0f - needPenalty) * belief;
}

void Town::ProcessTownEmergency()
{
	if (IsInStateOfEmergency())
	{
		if (LastAttackedTurn == GGame::g_game->data.GetGameTurn())
		{
			SetInStateOfEmergency();
		}
		if (worship_percentage != 0.0f)
		{
			WorshipPercentageBeforeEmergency = worship_percentage;
			SetWorshipPercentage(0.0f);
		}
		return;
	}

	StoragePit* storagePit = GetStoragePit();
	TownCentre* centre = GetTownCentre();
	if ((storagePit != NULL && storagePit->IsOnFire()) || (centre != NULL && centre->IsOnFire()))
	{
		SetInStateOfEmergency();
		return;
	}

	float previousWorship = WorshipPercentageBeforeEmergency;
	if (previousWorship != 0.0f && worship_percentage == 0.0f)
	{
		SetWorshipPercentage(previousWorship);
	}
	WorshipPercentageBeforeEmergency = 0.0f;
	EmergencyStartTurn = 0;
}

void Town::ProcessTownRepairs()
{
	float                 highestRepairDesire = 0.0f;
	Abode*                bestAbode = NULL;
	PlannedMultiMapFixed* bestPlanned = NULL;
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		if (!planned->WasConstructed)
		{
			continue;
		}
		float repairDesire = planned->GetDesireToBeRepaired();
		if (repairDesire > highestRepairDesire)
		{
			highestRepairDesire = repairDesire;
			bestPlanned = planned;
		}
	}
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		if (abode->GetBuildingSite() != NULL || abode->Damaged)
		{
			continue;
		}
		float repairDesire = abode->GetDesireToBeRepaired();
		if (repairDesire > highestRepairDesire)
		{
			highestRepairDesire = repairDesire;
			bestAbode = abode;
		}
	}
	if (bestAbode != NULL)
	{
		bestAbode->Damaged = true;
		AddBuildingSite(bestAbode);
		return;
	}
	if (bestPlanned != NULL)
	{
		AddBuildingSite(bestPlanned);
	}
}

BuildingSite* Town::GetBestRepairBuildingSite()
{
	float         bestDesire = 0.0f;
	BuildingSite* bestSite = NULL;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		BuildingSite* site = node->payload;
		if (!site->WasConstructed)
		{
			continue;
		}
		const float repairDesire = site->GetDesireToBeRepaired();
		if (repairDesire > bestDesire)
		{
			bestDesire = repairDesire;
			bestSite = site;
		}
	}
	return bestSite;
}

void Town::SetInStateOfEmergency()
{
	if (EmergencyStartTurn == 0)
	{
		CallAllVillagersToTownEmergency(*this);
	}
	EmergencyStartTurn = GGame::g_game->data.GetGameTurn();
}

bool32_t Town::IsInStateOfEmergency()
{
	return EmergencyStartTurn != 0 &&
	       GGame::g_game->data.GetGameTurn() - EmergencyStartTurn < GetInfo()->EmergencyDurationInTurns;
}

float Town::CalculateDesireToBuild()
{
	float need = 0.0f;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		need += node->payload->GetDesireForVillagers();
	}
	return min(1.0f, need);
}

float Town::CalculateDesireToRepair()
{
	float need = 0.0f;
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		need += abode->GetDesireToBeRepaired();
	}
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		need += planned->GetDesireToBeRepaired();
	}
	return min(1.0f, need);
}

float Town::BuildGetDesireVillagerModification(TOWN_DESIRE_INFO)
{
	const float workerCountBias = 0.0001f;
	float       workers = workerCountBias;
	float       maximumWorkers = workerCountBias;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		workers += static_cast<float>(node->payload->BuildingWorkerCount);
		maximumWorkers += static_cast<float>(node->payload->GetMaxVillagersNeededToBuild());
	}
	const float occupiedWorkerFraction = workers / maximumWorkers;
	return 1.0f - min(1.0f, occupiedWorkerFraction);
}

float Town::DefaultGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const double populationBias = 0.00001;
	const float  population = static_cast<float>(GetPopulation() + populationBias);
	float        ratio = desire.VillagerStateAmount[desire_type] / population;
	return 1.0f - min(1.0f, ratio);
}

float TownDesire::GetTemporaryDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	float population = town->stats.NumAdults + town->stats.NumChildren + 0.00001;
	float ratio = max(0.0f, VillagerStateAmount[desire] - PreviousVillagerStateAmount[desire]) / population;
	return 1.0f - min(1.0f, ratio);
}

float TownDesire::GetAlignmentChange()
{
	float alignmentChange = 0.0f;
	for (unsigned long desireIndex = 0; desireIndex < TOWN_DESIRE_INFO_LAST; ++desireIndex)
	{
		float combinedDesire = DesireCheat[desireIndex] + Desire[desireIndex] + DesireBoost[desireIndex];
		if (combinedDesire > GetInfo(desireIndex)->DesireAffectsAlignmentAfter)
		{
			++AlignmentChangeCount[desireIndex];
			float elapsedFraction = min(1.0f, static_cast<float>(AlignmentChangeCount[desireIndex]) /
			                                      static_cast<float>(GetInfo(desireIndex)->MaxTimeForAlignmentChange));
			float alignmentProgress = POWER(elapsedFraction, 3);
			unsigned long totalPopulation = 0;
			for (GPlayer* player = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); player != NULL;
			     player = GGame::g_game->GetNextActivePlayerAndNeutral(player))
			{
				totalPopulation += player->GetTotalPopulation();
			}
			if (totalPopulation == 0)
			{
				continue;
			}
			float populationShare =
				static_cast<float>(static_cast<double>(town->GetPopulation()) / static_cast<double>(totalPopulation));
			float desireAlignmentChange = alignmentProgress * GetInfo(desireIndex)->HowImportantDesireIsToAlignment *
			                              populationShare * combinedDesire;
			CAlignmentHistory::History.Add(town, static_cast<TOWN_DESIRE_INFO>(desireIndex), desireAlignmentChange);
			alignmentChange += desireAlignmentChange;
		}
		else if (AlignmentChangeCount[desireIndex] != 0)
		{
			--AlignmentChangeCount[desireIndex];
		}
	}
	CLAMP(alignmentChange, -1.0f, 1.0f);
	return alignmentChange * town->GetInfo()->DesireAlignmentScale;
}

uint32_t TownDesire::SaveObject(LHOSFile& file, const MapCoords&)
{
	char           commandText[200];
	const uint32_t townId = town->ID;
	for (uint32_t desireIndex = 0; desireIndex < TOWN_DESIRE_INFO_LAST; desireIndex++)
	{
		if (DesireBoost[desireIndex] == 0.0f)
		{
			continue;
		}
		const char* desireName = DesireFunctions::GetInfo()[desireIndex].Name;
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_TOWN_DESIRE_BOOST), townId, desireName,
		        DesireBoost[desireIndex]);
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return true;
}

float Town::CalculateDesireForRelaxation()
{
	float       visualTime = GGameInfo::Info.GetVisualTime();
	float       skyType = LH3DSky::Time2SkyType(visualTime);
	float       beforeDusk = GGameInfo::Info.GetIndexBeforeDusk(GetInfo()->RelaxationTimeBeforeDusk * 0.5f,
	                                                            GetInfo()->RelaxationTimeBeforeDusk * 0.5f);
	const float daylightWeight = max(static_cast<float>(SKY_TYPE_DUSK) - skyType, 0.0f);
	float       relaxationDesire = beforeDusk * daylightWeight;
	CLAMP(relaxationDesire, 0.1f, 1.0f);
	return relaxationDesire;
}

float Town::CalculateDesireForSleep()
{
	float visualTime = GGameInfo::Info.GetVisualTime();
	float skyType = LH3DSky::Time2SkyType(visualTime);
	float beforeDusk = GGameInfo::Info.GetIndexBeforeDusk(1.0f, 0.0f);
	float sleepSignal = skyType + beforeDusk - GetInfo()->SleepDesireThreshold;
	float sleepDesire = max(sleepSignal, 0.0f);
	return POWER(sleepDesire, 2);
}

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

void TownDesire::LogDesiresForNetworkDebug()
{
	if (!GGlobal::Global.debug.LogTownDesire)
	{
		return;
	}
	fprintf(GGame::g_game->TownDesireLogFile,
	        LHSPrintf("DESIRES: on game turn %d\n", GGame::g_game->data.GetGameTurn()).Text);
#define LOG_DESIRE_ARRAY(prefix, name)                                                                                 \
	do                                                                                                                 \
	{                                                                                                                  \
		if (GGlobal::Global.debug.LogTownDesire)                                                                       \
		{                                                                                                              \
			fprintf(GGame::g_game->TownDesireLogFile, prefix #name ": ");                                              \
		}                                                                                                              \
		for (int i = 0; i < TOWN_DESIRE_INFO_LAST; ++i)                                                                \
		{                                                                                                              \
			if (GGlobal::Global.debug.LogTownDesire)                                                                   \
			{                                                                                                          \
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(name[i])).Text);                     \
			}                                                                                                          \
		}                                                                                                              \
	} while (0)
	LOG_DESIRE_ARRAY("", DesireCheat);
	LOG_DESIRE_ARRAY("\n", DesireBoost);
	LOG_DESIRE_ARRAY("\n", Desire);
	LOG_DESIRE_ARRAY("\n", RawDesire);
	LOG_DESIRE_ARRAY("\n", VillagerStateAmount);
	LOG_DESIRE_ARRAY("\n", VillagerStateCount);
#undef LOG_DESIRE_ARRAY
	if (GGlobal::Global.debug.LogTownDesire)
	{
		fprintf(GGame::g_game->TownDesireLogFile, "\n");
	}
}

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
	LHPoint position((float)raised.WholeX() * TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT,
	                 LH3DIsland::GetAltitude(raised) + raised.altitude,
	                 (float)raised.WholeZ() * TOWN_DESIRE_FLAG_METRES_PER_MAP_UNIT);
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
	ProcessTownNeeds();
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
		need += (((float)(int)(population - population_when_needed) + DESIRE_RATIO_EPSILON) /
		         ((float)population_when_needed + DESIRE_RATIO_EPSILON)) *
		        CIVIC_BUILDING_DESIRE_WEIGHT;
		need += CIVIC_BUILDING_DESIRE_WEIGHT;
	}
	if (need < 1.0f)
	{
		return need;
	}
	return 1.0f;
}

void Town::AssignWorshippers()
{
	int worshippers_needed = GetWorshipersNeeded(true, false, NULL);
	if (worshippers_needed > 0)
	{
		AdjustWorshipersWorshipping(worshippers_needed, true, false);
	}
}

void CallAllVillagersToTownEmergency(Town& town)
{
	for (Abode* abode = town.AbodeList.head; abode != NULL; abode = abode->next)
	{
		for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
		{
			if (VillagerStateTableEntry::StateTable[villager->GetFinalState()].ReactToTownEmergency != NULL)
			{
				if ((villager->*VillagerStateTableEntry::StateTable[villager->GetFinalState()].ReactToTownEmergency)())
				{
					villager->SetTopState(VILLAGER_STATE_GOTO_CONGREGATE_IN_TOWN_AFTER_EMERGENCY);
				}
			}
		}
	}
#if !defined(VERSION_BW1W130) && !defined(VERSION_BW1WCI)
	CHECK_PROTECTION_MARKER(Record);
#endif
}
