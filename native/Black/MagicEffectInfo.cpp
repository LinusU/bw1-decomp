// Native, non-matching implementations of the GMagicEffectInfo functions that upstream has not decompiled yet.
#include <Black/MagicEffectInfo.h>

#include <Black/Player.h>

// The tribal power a player needs before a spell counts as using it.
#define MAGIC_EFFECT_INFO_MIN_TRIBAL_POWER 1.5f

// BW1W120 005fb710 BW1M119 013b5a30
TRIBE_TYPE GMagicEffectInfo::GetTribalPowerTribe(GPlayer* player) const
{
	if (player == NULL)
	{
		return TRIBE_TYPE_NONE;
	}
	for (int tribe = TRIBE_TYPE_FIRST; tribe < TRIBE_TYPE_LAST; tribe++)
	{
		if (UsesTribalPower[tribe] && player->TribalPower[tribe] > MAGIC_EFFECT_INFO_MIN_TRIBAL_POWER)
		{
			return (TRIBE_TYPE)tribe;
		}
	}
	return TRIBE_TYPE_NONE;
}
