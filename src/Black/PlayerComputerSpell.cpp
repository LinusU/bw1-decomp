#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "PlayerComputer.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Player.h"
#include "Utils.h"
#include "WorshipSpellIcon.h"
#include <windows.h> /* For min */

#define COMPUTER_PLAYER_SPELL_MAX_TURNS_TO_CREATE 2000.0f

// BW1W120 00665b90 BW1M119 014c8de0
bool32_t GComputerSpellCast::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WritePtr(field_0x14);
	file.WriteSafe(field_0x18);
	return true;
}

// BW1W120 00665c00 BW1M119 014c8cf0
bool32_t GComputerSpellCast::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadPtr(&field_0x14);
	file.ReadSafe(field_0x18);
	return true;
}

// BW1W120 00665c70 BW1M119 null
void GComputerPlayer::RemoveFinishedSpellCasts()
{
	LHLinkedNode<GComputerSpellCast*>* node = SpellCasts.GetStart();
	while (node != NULL)
	{
		GComputerSpellCast*                cast = node->payload;
		LHLinkedNode<GComputerSpellCast*>* next = node->next.Get();
		if ((cast->field_0x14->Flags & GAME_THING_FLAG_UNAVAILABLE) == GAME_THING_FLAG_UNAVAILABLE)
		{
			SpellCasts.Remove(cast);
			delete cast;
		}
		node = next;
	}
}

// BW1W120 00666820 BW1M119 014c7870
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type, const MapCoords& pos)
{
	WorshipSpellIcon* icon = NULL;
	float             desire = FindSpellIconAndReturnDesireToCast(type, pos, &icon);
	if (icon != NULL)
	{
		node.RelevantObject = icon;
	}
	return desire;
}

// BW1W120 00666850 BW1M119 014c7700
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(BestSpellToCastFunction best_spell, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	WorshipSpellIcon* bestIcon = NULL;
	float             bestDesire = 0.0f;
	for (int type = MAGIC_TYPE_NONE + 1; type < MAGIC_TYPE_LAST; type++)
	{
		float amount = (this->*best_spell)((MAGIC_TYPE)type, pos);
		if (amount != 0.0f)
		{
			WorshipSpellIcon* found = NULL;
			float             desire = FindSpellIconAndReturnDesireToCast((MAGIC_TYPE)type, pos, &found) * amount;
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestIcon = found;
			}
		}
	}
	*icon = bestIcon;
	return bestDesire;
}

// BW1W120 006668f0 BW1M119 014c7550
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(MAGIC_TYPE type, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	if (!GetPlayer()->IsMagicTypeEnabled(type))
	{
		return 0.0f;
	}
	WorshipSpellIcon* found;
	float             charge = min(GetSpellAvailableTimeDesireAndIcon(type, &found), 1.0f);
	if (found == NULL)
	{
		return 0.0f;
	}
	float turns = found->GetNumGameTurnsToCreate();
	if (turns < 0.0f)
	{
		return 0.0f;
	}
	float       modifier = GUtils::GetDistanceModifier(turns, COMPUTER_PLAYER_SPELL_MAX_TURNS_TO_CREATE);
	float       effectiveness = 1.0f;
	const void* position = &pos;
	if (position != NULL)
	{
		effectiveness = CastEffectivenessAtPos(pos, type);
	}
	*icon = found;
	return min(effectiveness * modifier * charge, 1.0f);
}
