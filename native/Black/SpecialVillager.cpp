// Native, non-matching implementations of the special villager start-up code that upstream has not
// decompiled yet. The original adds the names of the player's mail contacts to the table of special
// villagers (LHMail is Windows MAPI); the native game has no mail client, so only the built-in ones remain.
#include <Black/SpecialVillager.h>

#include <Black/Rand.h>
#include <Black/VillagerInfo.h>

#include <Black/Game.h>
#include <Black/SpecialVillagerInfo.h>

#define SPECIAL_VILLAGER_INFO_CAPACITY 0x94

static uint32_t SpecialVillagerInfoCount = 0;

static uint32_t GetSpecialVillagerInfoCount()
{
	return GGame::g_game->IsMultiplayerGame() ? SPECIAL_VILLAGER_INFO_LAST : SpecialVillagerInfoCount;
}

// BW1W120 0071f4b0 BW1M119 0114f0c0
GSpecialVillagerInfo* GSpecialVillagerInfo::GetRandomName(int sex, int job, int param_3)
{
	uint32_t count = GetSpecialVillagerInfoCount();
	if (count == 0)
	{
		return NULL;
	}
	uint32_t index = GAME_RAND(249, count);
	for (uint32_t tried = 0; tried < count; tried++)
	{
		GSpecialVillagerInfo* candidate = &InfoList[index];
		bool                  sex_matches = sex == -1 || sex == (int)candidate->field_0x44;
		bool                  job_matches = job == 0 || job == (int)candidate->field_0x48 || candidate->field_0x48 == 0;
		if (sex_matches && job_matches && candidate->field_0x5c == 0 && candidate->name[0] != '\0')
		{
			return candidate;
		}
		index = (index + 1) % count;
	}
	return NULL;
}

// BW1W120 0071f0e0 BW1M119 inlined
SpecialVillager::SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                 bool32_t skeleton, GSpecialVillagerInfo* info)
	: Villager(coords, villager_info, age, skeleton)
{
	InfoIndex = (uint32_t)(info - GSpecialVillagerInfo::InfoList);
	GetSpecialInfo()->field_0x5c++;
	if (age != 1)
	{
		age = GetSpecialInfo()->field_0x40;
	}
	SetAge(age);
}

// BW1W120 0071f1a0 BW1M119 0114f3c0
SpecialVillager* SpecialVillager::Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                         bool32_t skeleton, GSpecialVillagerInfo* info)
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return NULL;
	}
	if (info == NULL)
	{
		info = GSpecialVillagerInfo::GetRandomName(villager_info->sex, 0, 1);
		if (info == NULL)
		{
			return NULL;
		}
	}
	SpecialVillager* villager = NEW(137) SpecialVillager(coords, villager_info, age, skeleton, info);
	if (villager != NULL)
	{
		villager->CallVirtualFunctionsForCreation(coords);
		info->field_0x5c++;
	}
	return villager;
}

// BW1W120 0071f8f0 BW1M119 0114e8e0
void SpecialVillager::InitOnStartup()
{
	SpecialVillagerInfoCount = SPECIAL_VILLAGER_INFO_LAST;
	GSpecialVillagerInfo::InfoList = NEW(388) GSpecialVillagerInfo[SPECIAL_VILLAGER_INFO_CAPACITY];
	for (uint32_t i = 0; i < SPECIAL_VILLAGER_INFO_LAST; i++)
		GSpecialVillagerInfo::InfoList[i] = GSpecialVillagerInfo::Infos[i];
}

// BW1W120 0071f930 BW1M119 0114e750
void GSpecialVillagerInfo::OnClearMap()
{
	for (uint32_t i = 0; i < GetSpecialVillagerInfoCount(); i++)
		InfoList[i].field_0x5c = 0;
}

// BW1W120 00d9b154
GSpecialVillagerInfo* GSpecialVillagerInfo::InfoList;
