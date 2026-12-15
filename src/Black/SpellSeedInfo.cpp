#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include <string.h> /* For _stricmp */

#include "MagicInfo.h" /* For GMagicInfo::Infos */
#include "SpellSeedInfo.h"
#include "SpellSystemInfo.h"

GSpellSystemInfo GSpellSystemInfo::Infos[SPELL_SYSTEM_INFO_LAST];
GSpellSeedInfo GSpellSeedInfo::Infos[SPELL_SEED_TYPE_LAST];

GBaseInfo* GSpellSystemInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_SYSTEM_INFO_LAST;
	return Infos;
}

GBaseInfo* GSpellSeedInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_SEED_TYPE_LAST;
	return Infos;
}

MAGIC_TYPE GSpellSeedInfo::GetFirstMagicType() const
{
	return MagicTypes[POWER_UP_TYPE_ONE];
}

GSpellSystemInfo::~GSpellSystemInfo() {}

MESH_LIST GSpellSeedInfo::GetMesh() const
{
	return Mesh;
}

GSpellSeedInfo::~GSpellSeedInfo() {}

MAGIC_TYPE GSpellSeedInfo::GetMagicType(GESTURE_TYPE gesture) const
{
	if (gesture == GESTURE_TYPE_NONE)
		return MagicTypes[0];
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (PowerUpGestures[i] == gesture)
			return MagicTypes[i + 1];
	}
	return (MAGIC_TYPE)0;
}

GMagicInfo* GSpellSeedInfo::GetMagicInfo(GESTURE_TYPE gesture) const
{
	return GMagicInfo::Infos[GetMagicType(gesture)];
}

POWER_UP_TYPE GSpellSeedInfo::GetPowerUpFromMagicType(MAGIC_TYPE magic_type) const
{
	if (MagicTypes[0] == magic_type)
		return POWER_UP_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (MagicTypes[i + 1] == magic_type)
			return (POWER_UP_TYPE)i;
	}
	return POWER_UP_TYPE_NONE;
}

MAGIC_TYPE GSpellSeedInfo::GetMagicTypeFromPULevel(POWER_UP_TYPE power_type) const
{
	if (power_type == POWER_UP_TYPE_NONE)
		return MagicTypes[0];
	return MagicTypes[power_type + 1];
}

GMagicInfo* GSpellSeedInfo::GetMagicInfoFromPULevel(POWER_UP_TYPE power_type) const
{
	MAGIC_TYPE type = GetMagicTypeFromPULevel(power_type);
	if (type == MAGIC_TYPE_NONE)
	{
		type = MagicTypes[0];
	}
	return GMagicInfo::Infos[type];
}

GESTURE_TYPE GSpellSeedInfo::GetGestureForMagic(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up) const
{
	if (power_up != NULL)
		*power_up = POWER_UP_TYPE_NONE;
	if (MagicTypes[0] == magic_type)
		return GESTURE_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (MagicTypes[i + 1] == magic_type)
		{
			if (power_up != NULL)
				*power_up = (POWER_UP_TYPE)i;
			return PowerUpGestures[i];
		}
	}
	return GESTURE_TYPE_NONE;
}

bool GSpellSeedInfo::SpellSeedIsOfMagicType(MAGIC_TYPE type) const
{
	if (MagicTypes[0] == type)
		return true;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (MagicTypes[i + 1] == type)
			return true;
	}
	return false;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetFirstSpellSeedForMagicType(MAGIC_TYPE magic_type)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_NONE;
}

GESTURE_TYPE GSpellSeedInfo::GetFirstGestureForMagicType(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up)
{
	*power_up = POWER_UP_TYPE_NONE;
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return Infos[i].GetGestureForMagic(magic_type, power_up);
	}
	return GESTURE_TYPE_NONE;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromText(char* text)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (_stricmp(text, Infos[i].DebugString) == 0)
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_LAST;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromMagicType(MAGIC_TYPE magic_type)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_LAST;
}

SPELL_SEED_TYPE GSpellSeedInfo::GetTypeFromInfo(const GSpellSeedInfo* info)
{
	if (info < Infos)
		return SPELL_SEED_TYPE_NONE;
	ptrdiff_t index = info - Infos;
	if (index >= SPELL_SEED_TYPE_LAST)
		return SPELL_SEED_TYPE_NONE;
	return (SPELL_SEED_TYPE)index;
}
