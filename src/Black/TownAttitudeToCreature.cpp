#include "TownCreatureInfo.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Creature.h"
#include "Game.h"
#include "Town.h"

#ifndef BW1_UNIMPLEMENTED
#define BW1_UNIMPLEMENTED(what) \
	do                          \
	{                           \
		__asm { int 3}          \
	} while (0)
#endif

GBaseInfo* TownCreatureInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

TownCreatureInfo::TownCreatureInfo(Creature* creature)
{
	AboutCreature = creature;
	Attitude = 0;
	field_0x1c = GGame::g_game->data.GetGameTurn();
	field_0x18 = field_0x1c;
}

static TownCreatureInfo* FindCreatureInfo(LHLinkedList<TownCreatureInfo*>& list, Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = list.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->AboutCreature == creature)
		{
			return node->payload;
		}
	}
	return NULL;
}

uint32_t Town::GetTownAttitudeToCreature(Creature* creature)
{
	TownCreatureInfo* info = FindCreatureInfo(CreatureInfoList, creature);
	if (info == NULL)
	{
		return 0;
	}
	return info->Attitude;
}

void Town::CreateCreatureInfo(Creature* creature)
{
	if (FindCreatureInfo(CreatureInfoList, creature) != NULL)
	{
		return;
	}
	TownCreatureInfo* info = NEW(39) TownCreatureInfo(creature);
	if (info != NULL)
	{
		CreatureInfoList.Add(info);
	}
}

TownCreatureInfo::~TownCreatureInfo() {}

void Town::UpdateAttitudeToCreature()
{
	LHLinkedNode<TownCreatureInfo*>* next;
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		TownCreatureInfo* info = node->payload;
		if (info->AboutCreature->Flags & GAME_THING_FLAG_UNAVAILABLE)
		{
			CreatureInfoList.Remove(info);
			delete info;
			continue;
		}
		BW1_UNIMPLEMENTED("updating the attitude of a town towards a creature");
	}
}

