#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "PlayerComputer.h"
#include "Citadel.h"
#include "Player.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

GComputerPlayerQueue::~GComputerPlayerQueue() {}

// BW1W120 006644d0 BW1M119 01070f80
void GComputerPlayerQueue::ValidateAll(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	while (queue != NULL)
	{
		GComputerPlayerQueue* next = queue->next.Get();
		bool                  invalid = false;
		if (queue->Target != NULL && !queue->Target->IsAvailable())
		{
			invalid = true;
		}
		if ((queue->Target2 != NULL && !queue->Target2->IsAvailable()) || invalid)
		{
			queue->Destroy(player);
		}
		queue = next;
	}
}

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
