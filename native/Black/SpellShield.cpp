// Native, non-matching implementations of the SpellShield functions that upstream has not decompiled yet.
#include <Black/SpellShield.h>

#include <Black/Game.h>
#include <Black/GameThingWithPos.h>
#include <Black/MapShield.h>
#include <Black/Utils.h>

// BW1W120 0072b990 BW1M119 0100f6e0
bool SpellShield::IsThingShieldedFromReactionInitiator(GameThingWithPos* thing, GameThingWithPos* initiator)
{
	for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL; shield = shield->next)
	{
		float distance = GUtils::GetDistanceInMetres(shield->Pos, thing->Pos);
		if (distance < shield->GetRadius() && !shield->IsPointDefinietlyWithinShieldVolume(initiator->Pos))
		{
			return true;
		}
	}
	return false;
}
