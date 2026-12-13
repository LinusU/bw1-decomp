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

MAGIC_TYPE GSpellSeedInfo::GetFirstMagicType() const
{
	return MagicTypes[0];
}
