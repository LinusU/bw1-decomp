// Native, non-matching implementations of the town attitudes to creatures that upstream has not decompiled yet.
#include <Black/Creature.h>
#include <Black/Game.h>
#include <Black/Town.h>
#include <Black/TownCreatureInfo.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 inlined BW1M119 inlined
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

// BW1W120 007436f0 BW1M119 01562d50
uint32_t Town::GetTownAttitudeToCreature(Creature* creature)
{
	TownCreatureInfo* info = FindCreatureInfo(CreatureInfoList, creature);
	if (info == NULL)
	{
		return 0;
	}
	return info->Attitude;
}

// BW1W120 00743720 BW1M119 01562b70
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

// BW1W120 007437f0 BW1M119 01073a90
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
