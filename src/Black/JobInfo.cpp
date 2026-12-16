#include "GameTimeConstants.h"
#include "JobInfo.h"

// BW1W120 00d19cc8
GJobInfo GJobInfo::InfoList[JOB_INFO_LAST];

// BW1W120 005e16c0 BW1M119 011083e0
GBaseInfo* GJobInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = JOB_INFO_LAST;
	return InfoList;
}

// BW1W120 005e1720 BW1M119 011082e0
GJobInfo::~GJobInfo() {}
