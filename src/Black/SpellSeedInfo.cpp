#include <string.h>
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "SpellSeedInfo.h"
#include "MagicInfo.h"
#include "SpellSystemInfo.h"

GSpellSystemInfo GSpellSystemInfo::Infos[SPELL_SYSTEM_INFO_LAST];

GBaseInfo* GSpellSystemInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_SYSTEM_INFO_LAST;
	return Infos;
}

GSpellSeedInfo GSpellSeedInfo::Infos[SPELL_SEED_TYPE_LAST];

GBaseInfo* GSpellSeedInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_SEED_TYPE_LAST;
	return Infos;
}

MAGIC_TYPE GSpellSeedInfo::GetMagicType(GESTURE_TYPE gesture) const
{
	MAGIC_TYPE type = MAGIC_TYPE_NONE;
	if (gesture == GESTURE_TYPE_NONE)
		type = MagicTypes[0];
	else
		for (int i = 0; i < POWER_UP_TYPE_LAST; ++i)
		{
			if (PowerUpGestures[i] == gesture)
			{
				type = MagicTypes[i + 1];
				break;
			}
		}
	return type;
}

GMagicInfo* GSpellSeedInfo::GetMagicInfo(GESTURE_TYPE gesture) const
{
	return GMagicInfo::GetInfo()[GetMagicType(gesture)];
}

POWER_UP_TYPE GSpellSeedInfo::GetPowerUpFromMagicType(MAGIC_TYPE magic_type) const
{
	if (magic_type == MagicTypes[0])
		return POWER_UP_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; ++i)
	{
		if (MagicTypes[i + 1] == magic_type)
			return (POWER_UP_TYPE)i;
	}
	return POWER_UP_TYPE_NONE;
}

int GSpellSeedInfo::GetNumMagicTypes() const
{
	int count = 1;
	for (int i = 0; i < POWER_UP_TYPE_LAST; ++i)
	{
		if (PowerUpGestures[i] != GESTURE_TYPE_NONE)
			++count;
	}
	return count;
}

MAGIC_TYPE GSpellSeedInfo::GetMagicTypeFromPULevel(POWER_UP_TYPE power_up) const
{
	if (power_up == POWER_UP_TYPE_NONE)
		return MagicTypes[0];
	return MagicTypes[power_up + 1];
}

GMagicInfo* GSpellSeedInfo::GetMagicInfoFromPULevel(POWER_UP_TYPE power_up) const
{
	MAGIC_TYPE type = GetMagicTypeFromPULevel(power_up);
	if (type != MAGIC_TYPE_NONE)
		return GMagicInfo::GetInfo()[type];
	return GMagicInfo::GetInfo()[MagicTypes[0]];
}

GESTURE_TYPE GSpellSeedInfo::GetGestureForMagic(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up) const
{
	if (power_up)
		*power_up = POWER_UP_TYPE_NONE;
	if (MagicTypes[0] == magic_type)
		return GESTURE_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; ++i)
	{
		if (MagicTypes[i + 1] == magic_type)
		{
			GESTURE_TYPE gesture = PowerUpGestures[i];
			if (power_up)
				*power_up = (POWER_UP_TYPE)i;
			return gesture;
		}
	}
	return GESTURE_TYPE_NONE;
}

bool32_t GSpellSeedInfo::SpellSeedIsOfMagicType(MAGIC_TYPE type) const
{
	if (MagicTypes[0] == type)
		return true;
	for (int i = 0; i < POWER_UP_TYPE_LAST; ++i)
	{
		if (MagicTypes[i + 1] == type)
			return true;
	}
	return false;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetFirstSpellSeedForMagicType(MAGIC_TYPE magic_type)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; ++i)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_NONE;
}

GESTURE_TYPE GSpellSeedInfo::GetFirstGestureForMagicType(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up)
{
	*power_up = POWER_UP_TYPE_NONE;
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; ++i)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return Infos[i].GetGestureForMagic(magic_type, power_up);
	}
	return GESTURE_TYPE_NONE;
}

const char* GSpellSeedInfo::GetInfoText() const
{
	return DebugString;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromText(char* text)
{
	for (uint32_t i = 0; i < SPELL_SEED_TYPE_LAST; ++i)
	{
		if (_stricmp(text, Infos[i].GetInfoText()) == 0)
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_LAST;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromMagicType(MAGIC_TYPE magic_type)
{
	for (uint32_t i = 0; i < SPELL_SEED_TYPE_LAST; ++i)
	{
		if (Infos[i].MagicTypes[0] == magic_type)
			return (SPELL_SEED_TYPE)i;
		for (uint32_t j = 0; j < POWER_UP_TYPE_LAST; ++j)
		{
			if (Infos[i].MagicTypes[j + 1] == magic_type)
				return (SPELL_SEED_TYPE)i;
		}
	}
	return SPELL_SEED_TYPE_LAST;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetTypeFromInfo(const GSpellSeedInfo* info)
{
	if (info >= Infos)
	{
		int index = info - Infos;
		if (index < SPELL_SEED_TYPE_LAST)
			return (SPELL_SEED_TYPE)index;
	}
	return SPELL_SEED_TYPE_NONE;
}

MAGIC_TYPE GSpellSeedInfo::GetFirstMagicType() const
{
	return MagicTypes[0];
}
