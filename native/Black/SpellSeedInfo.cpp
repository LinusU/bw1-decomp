// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <chlasm/Enum.h> /* For SPELL_SYSTEM_INFO_LAST */

#include <Black/MagicInfo.h> /* For GMagicInfo::Infos */
#include <Black/SpellSeedInfo.h>
#include <Black/SpellSystemInfo.h>

#include <string.h> /* For _stricmp */

// BW1W120 00da0560
GSpellSystemInfo GSpellSystemInfo::Infos[SPELL_SYSTEM_INFO_LAST];

// BW1W120 0072ae60 BW1M119 015367a0
MESH_LIST GSpellSeedInfo::GetMesh() const
{
	return Mesh;
}

// BW1W120 0072af10 BW1M119 01536360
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

// BW1W120 0072af50 BW1M119 015362b0
GMagicInfo* GSpellSeedInfo::GetMagicInfo(GESTURE_TYPE gesture) const
{
	return GMagicInfo::Infos[GetMagicType(gesture)];
}

// BW1W120 0072af70 BW1M119 01536200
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

// BW1W120 0072afc0 BW1M119 01536110
MAGIC_TYPE GSpellSeedInfo::GetMagicTypeFromPULevel(POWER_UP_TYPE power_type) const
{
	if (power_type == POWER_UP_TYPE_NONE)
		return MagicTypes[0];
	return MagicTypes[power_type + 1];
}

// BW1W120 0072afe0 BW1M119 01536070
GMagicInfo* GSpellSeedInfo::GetMagicInfoFromPULevel(POWER_UP_TYPE power_type) const
{
	MAGIC_TYPE type = GetMagicTypeFromPULevel(power_type);
	if (type == MAGIC_TYPE_NONE)
	{
		type = MagicTypes[0];
	}
	return GMagicInfo::Infos[type];
}

// BW1W120 0072b010 BW1M119 01535fa0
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

// BW1W120 0072b060 BW1M119 inlined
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

// BW1W120 0072b090 BW1M119 01535e30
SPELL_SEED_TYPE GSpellSeedInfo::GetFirstSpellSeedForMagicType(MAGIC_TYPE magic_type)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_NONE;
}

// BW1W120 0072b100 BW1M119 01535bf0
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

// BW1W120 0072b170 BW1M119 01535af0
SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromText(char* text)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (_stricmp(text, Infos[i].DebugString) == 0)
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_LAST;
}

// BW1W120 0072b1c0 BW1M119 01535980
SPELL_SEED_TYPE GSpellSeedInfo::GetInfoFromMagicType(MAGIC_TYPE magic_type)
{
	for (int i = 0; i < SPELL_SEED_TYPE_LAST; i++)
	{
		if (Infos[i].SpellSeedIsOfMagicType(magic_type))
			return (SPELL_SEED_TYPE)i;
	}
	return SPELL_SEED_TYPE_LAST;
}

// BW1W120 0072b200 BW1M119 01535660
SPELL_SEED_TYPE GSpellSeedInfo::GetTypeFromInfo(const GSpellSeedInfo* info)
{
	if (info < Infos)
		return SPELL_SEED_TYPE_NONE;
	ptrdiff_t index = info - Infos;
	if (index >= SPELL_SEED_TYPE_LAST)
		return SPELL_SEED_TYPE_NONE;
	return (SPELL_SEED_TYPE)index;
}
