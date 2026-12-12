// Native implementation of the town statistics bookkeeping that upstream has not decompiled yet.
#include <Black/Abode.h>
#include <Black/AbodeInfo.h>
#include <Black/BuildingSite.h>
#include <Black/PlannedMultiMapFixed.h>
#include <Black/TownStats.h>
#include <Black/Wonder.h>

// BW1W120 007498c0 BW1M119 0156b4c0
void TownStats::Add(Abode* abode)
{
	GAbodeInfo* info = abode->GetInfo();
	VillagerSpaceLeftInAbodes += info->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes += info->MaxChildrenInAbode;
	TotalSpaceLeftInAbodes += info->MaxVillagersInAbode + info->MaxChildrenInAbode;
	NumAbodesAdded++;
	if (dynamic_cast<Wonder*>(abode) != NULL)
	{
		NumWonders++;
	}
	if (info->MaxVillagersInAbode + info->MaxChildrenInAbode != 0)
	{
		NumAbodes++;
		MaxVillagersInAbodes += info->MaxVillagersInAbode;
		MaxChildrenInAbodes += info->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings++;
	}
	NumAbodesOfNumber[info->AbodeNumber]++;
}

// BW1W120 00749990 BW1M119 0156b320
void TownStats::Remove(Abode* abode)
{
	GAbodeInfo* info = abode->GetInfo();
	TotalSpaceLeftInAbodes -= info->MaxVillagersInAbode + info->MaxChildrenInAbode;
	VillagerSpaceLeftInAbodes -= info->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes -= info->MaxChildrenInAbode;
	if (dynamic_cast<Wonder*>(abode) != NULL)
	{
		NumWonders--;
	}
	if (info->MaxVillagersInAbode + info->MaxChildrenInAbode != 0)
	{
		NumAbodes--;
		MaxVillagersInAbodes -= info->MaxVillagersInAbode;
		MaxChildrenInAbodes -= info->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings--;
	}
	NumAbodesOfNumber[info->AbodeNumber]--;
}

// BW1W120 00749a60 BW1M119 0156b250
void TownStats::Add(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings++;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings++;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders++;
	}
}

// BW1W120 00749b10 BW1M119 0156b070
void TownStats::Remove(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings--;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings--;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders--;
	}
}

// BW1W120 00749aa0 BW1M119 0156b140
void TownStats::Add(BuildingSite* site)
{
	NumBuildingSites++;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites++;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites++;
	}
	TotalBuildingSiteCost += (float)site->GetWoodForStats();
}

// BW1W120 00749b50 BW1M119 0156af60
void TownStats::Remove(BuildingSite* site)
{
	NumBuildingSites--;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites--;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites--;
	}
	TotalBuildingSiteCost -= (float)site->GetWoodForStats();
}

// BW1W120 00749be0 BW1M119 010730b0
float TownStats::GetAverageAbodeSize()
{
	if (NumAbodes == 0)
	{
		return 0.0f;
	}
	return (float)(MaxChildrenInAbodes + MaxVillagersInAbodes) / (float)NumAbodes;
}
