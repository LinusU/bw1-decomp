// Native, non-matching implementations of the TownSpellIcon functions that upstream has not decompiled yet.
#include <Black/TownSpellIcon.h>

#include <Black/GameOSFile.h>
#include <Black/TownCentre.h>

// BW1W120 007490e0 BW1M119 01569b20
bool32_t TownCentreSpellIcon::Load(GameOSFile& file)
{
	if (!TownSpellIcon::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&Centre);
	file.ReadArray(PowerUpEnabled);
	return true;
}

// BW1W120 00748ff0 BW1M119 01569dd0
bool32_t TownCentreSpellIcon::Save(GameOSFile& file)
{
	if (!TownSpellIcon::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)Centre.Get());
	file.WriteArray(PowerUpEnabled, POWER_UP_TYPE_LAST);
	return true;
}

// BW1W120 00748c80 BW1M119 0156a780
void TownCentreSpellIcon::ToBeDeleted(int delete_now)
{
	if (Centre.Get() != NULL)
	{
		Centre->RemoveSpellFromArray(this);
		Centre = NULL;
	}
	TownSpellIcon::ToBeDeleted(delete_now);
}
