#include "GameTimeConstants.h"
#include "JobInfo.h"

GBaseInfo* GJobInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = JOB_INFO_LAST;
	return InfoList;
}

// BW1W120 005e1720 BW1M119 011082e0
GJobInfo::~GJobInfo() {}
