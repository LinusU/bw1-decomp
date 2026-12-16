#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "TribeInfo.h"

#include <string.h>

#include <re_common.h> /* For ARRAY_SIZE */

GTribeInfo GTribeInfo::Infos[TRIBE_TYPE_LAST];

char* GTribeInfo::TribeTextArray[TRIBE_TYPE_LAST + 1] = {
	"CELTIC", "AFRICAN", "AZTEC", "JAPANESE", "INDIAN", "EGYPTIAN", "GREEK", "NORSE", "TIBETAN", "LAST_ERROR",
};

GBaseInfo* GTribeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}

GTribeInfo::~GTribeInfo() {}

GTribeInfo* GTribeInfo::GetTribeFromText(const char* str)
{
	for (uint32_t tribe = 0; tribe < ARRAY_SIZE(TribeTextArray); tribe++)
	{
		if (_stricmp(str, TribeTextArray[tribe]) == 0)
		{
			return &Infos[tribe];
		}
	}
	return NULL;
}
