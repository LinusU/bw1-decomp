#ifndef BW1_DECOMP_LH_REGION_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_REGION_INLINE_INCLUDED_H

#include "LHRegion.h"

inline void LHRegion::SetWidth(unsigned long width)
{
	end.x = start.x + width;
}

inline void LHRegion::SetHeight(unsigned long height)
{
	end.y = start.y + height;
}

#endif /* BW1_DECOMP_LH_REGION_INLINE_INCLUDED_H */
