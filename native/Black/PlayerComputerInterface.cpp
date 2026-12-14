// Native, non-matching implementations of the GComputerPlayer functions that upstream has not decompiled yet.
#include <Black/PlayerComputer.h>

#include <Black/Citadel.h>
#include <Black/Player.h>
#include <Black/WorshipSite.h>
#include <Black/WorshipSpellIcon.h>

// BW1W120 00664a50 BW1M119 014c7170
float GComputerPlayer::GetSpellAvailableTimeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	*icon = NULL;
	Citadel* citadel = GetPlayer()->citadel.Get();
	if (citadel == NULL)
	{
		return 0.0f;
	}
	SpellIcon* spellIcon = citadel->FindSpellIcon(type);
	if (spellIcon == NULL)
	{
		return 0.0f;
	}
	WorshipSpellIcon* found = spellIcon->GetWorshipSpellIcon();
	WorshipSite*      site = found->GetWorshipSite();
	float             desire = found->GetChargeUpSpeedDesire();
	SetCastRequested(type);
	if (desire < 1.0f)
	{
		if (site == NULL || !site->IsBuilt() || !site->IsRepaired() || site->GetNumberVillagersWorshipping() == 0)
		{
			return 0.0f;
		}
	}
	*icon = found;
	return desire;
}
