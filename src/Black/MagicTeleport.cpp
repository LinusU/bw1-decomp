#include "MagicTeleport.h"
#include "HalfLifeConstants.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Reaction.h"
#include "SpellTeleport.h"
#include "Player.h"
#include "Living.h"

bool32_t MagicTeleport::CanBePickedUpByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeSetOnFire(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeStompedOnByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeThrownByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBePutInAStoragePit(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeDestroyedByStoning(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeStonedAndEatenByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeExaminedByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanBeFoughtByCreature(Creature* param_1)
{
	return false;
}

bool32_t MagicTeleport::CanActAsAContainer(Creature* param_1)
{
	return false;
}

uint32_t MagicTeleport::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TELEPORT;
}

bool32_t MagicTeleport::IsSolidToNewAbode()
{
	return true;
}

bool MagicTeleport::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t MagicTeleport::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t MagicTeleport::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

char* MagicTeleport::GetDebugText()
{
	return "MagicTeleport:";
}

bool32_t MagicTeleport::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadPtr((GameThing**)&TeleportReaction);
		file.ReadPtr((GameThing**)&Spell);
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WritePtr(TeleportReaction);
		file.WritePtr(Spell);
		file.WritePtr(Player);
		return true;
	}
	return false;
}

GPlayer* MagicTeleport::GetPlayer()
{
	return Player;
}

MagicTeleport::~MagicTeleport() {}

// Forgets every pair that was recorded for the living thing.
static void RemovePairsOfLiving(LHLinkedList<LivingMapCoordsPair>& pairs, Living* living)
{
	LHLinkedNode<LivingMapCoordsPair>* previous = NULL;
	LHLinkedNode<LivingMapCoordsPair>* node = pairs.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<LivingMapCoordsPair>* next = node->next.Get();
		if (node->payload.LivingThing == living)
		{
			if (previous == NULL)
			{
				pairs.head.Set(next);
			}
			else
			{
				previous->next.Set(next);
			}
			pairs.count--;
			delete node;
		}
		else
		{
			previous = node;
		}
		node = next;
	}
}

// Drops the living things that are gone or no longer under this teleport's reaction.
// BW1W120 005fcba0 BW1M119 null
static void ForgetStaleLivings(MagicTeleport* teleport)
{
	LHLinkedList<LivingMapCoordsPair>& pairs = teleport->LivingMapCoordsPairs;
	LHLinkedNode<LivingMapCoordsPair>* node = pairs.GetStart();
	while (node != NULL)
	{
		Living* living = node->payload.LivingThing;
		if (living != NULL && living->IsAvailable() == 1 && living->GetReaction() == teleport->TeleportReaction)
		{
			node = node->next.Get();
			continue;
		}
		RemovePairsOfLiving(pairs, living);
		node = pairs.GetStart();
	}
}

// BW1W120 005fcc70 BW1M119 0102e210
void GPlayer::ProcessTeleports()
{
	for (MagicTeleport* teleport = teleports.head; teleport != NULL; teleport = teleport->next)
	{
		if (teleport->IsAvailable() == 1)
		{
			ForgetStaleLivings(teleport);
		}
	}
}

// BW1W120 005fc310 BW1M119 013b8630
void MagicTeleport::ToBeDeleted(int delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (TeleportReaction != NULL)
	{
		delete TeleportReaction;
		TeleportReaction = NULL;
	}
	if (!(Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		GPlayer* owner = GetPlayer();
		if (owner == NULL)
		{
			return;
		}
		owner->teleports.Remove(this);
		while (LivingMapCoordsPairs.GetStart() != NULL)
		{
			RemovePairsOfLiving(LivingMapCoordsPairs, LivingMapCoordsPairs.GetStart()->payload.LivingThing);
		}
	}
	MobileStatic::ToBeDeleted(delete_now);
}
