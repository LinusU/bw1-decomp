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

MAGIC_TYPE GSpellSeedInfo::GetFirstMagicType() const
{
	return MagicTypes[0];
}
