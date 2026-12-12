// Native, non-matching implementations of the special villager start-up code that upstream has not
// decompiled yet. The original adds the names of the player's mail contacts to the table of special
// villagers (LHMail is Windows MAPI); the native game has no mail client, so only the built-in ones remain.
#include <Black/SpecialVillager.h>

#include <Black/Game.h>
#include <Black/SpecialVillagerInfo.h>

#define SPECIAL_VILLAGER_INFO_CAPACITY 0x94

static uint32_t SpecialVillagerInfoCount = 0;

static uint32_t GetSpecialVillagerInfoCount()
{
	return GGame::g_game->IsMultiplayerGame() ? SPECIAL_VILLAGER_INFO_LAST : SpecialVillagerInfoCount;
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
