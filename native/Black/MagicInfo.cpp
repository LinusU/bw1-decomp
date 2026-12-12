// Native, non-matching implementations of the GMagicInfo functions that upstream has not decompiled yet.
#include <Black/MagicInfo.h>

#include <Black/MagicEffectInfo.h>
#include <Black/SpellSeedInfo.h>

#include <string.h> /* For _stricmp */

// BW1W120 005fb680 BW1M119 013b5c30
GMagicEffectInfo* GMagicInfo::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[MagicType];
}

// BW1W120 005fb3f0 BW1M119 013b62c0
const char* GMagicInfo::GetMagicInfoText() const
{
	return GetMagicEffectInfo()->name;
}

// BW1W120 005fb3b0 BW1M119 013b6320
MAGIC_TYPE GMagicInfo::GetInfoFromText(const char* text)
{
	for (int type = 0; type < MAGIC_TYPE_LAST; type++)
	{
		if (_stricmp(text, Infos[type]->GetMagicInfoText()) == 0)
		{
			return (MAGIC_TYPE)type;
		}
	}
	return MAGIC_TYPE_LAST;
}

// BW1W120 005fb400 BW1M119 013b6250
GSpellSeedInfo* GMagicInfo::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SpellSeedType];
}
