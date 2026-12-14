// Native, non-matching implementations of the GMagicEffectInfo functions that upstream has not decompiled yet.
#include <Black/MagicEffectInfo.h>

#include <Black/Player.h>

// The tribal power a player needs before a spell counts as using it.
#define MAGIC_EFFECT_INFO_MIN_TRIBAL_POWER 1.5f
// Bounds of the multiplier applied to a spell by the casting player's tribal power.
#define MAGIC_EFFECT_INFO_NO_PLAYER_POWER 1.0f
#define MAGIC_EFFECT_INFO_MIN_POWER       0.5f
#define MAGIC_EFFECT_INFO_MAX_POWER       100.0f

// BW1W120 005fb6a0 BW1M119 013b5b30
float GMagicEffectInfo::GetTribalPower(GPlayer* player) const
{
	if (player == NULL)
	{
		return MAGIC_EFFECT_INFO_NO_PLAYER_POWER;
	}
	float power = 1.0f;
	for (int tribe = TRIBE_TYPE_FIRST; tribe < TRIBE_TYPE_LAST; tribe++)
	{
		if (UsesTribalPower[tribe] != 0)
		{
			power *= player->TribalPower[tribe];
		}
	}
	if (power < 0.0f)
	{
		return MAGIC_EFFECT_INFO_MIN_POWER;
	}
	if (power > MAGIC_EFFECT_INFO_MAX_POWER)
	{
		return MAGIC_EFFECT_INFO_MAX_POWER;
	}
	return power > MAGIC_EFFECT_INFO_MIN_POWER ? power : MAGIC_EFFECT_INFO_MIN_POWER;
}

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
