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
