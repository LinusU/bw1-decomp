// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the functions upstream has not decompiled yet.
#include <string.h>

#include <re_common.h> /* For ARRAY_SIZE */

#include <Black/TribeInfo.h>

// BW1W120 00da57a8
GTribeInfo GTribeInfo::Infos[TRIBE_TYPE_LAST];

// BW1W120 0074c940 BW1M119 01161e10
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
