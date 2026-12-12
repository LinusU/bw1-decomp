// Native, non-matching implementations of the integer and floating point screen regions that upstream has
// not decompiled yet.
#include <windows.h>

#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LH3DLib/development/LHRegionF.h>

// BW1W120 007deab0 BW1M119 0114cbe0 (LHCombined Release)
int LHRegion::CoordInRegion(const LHCoord& coord) const
{
	return coord.x >= start.x && coord.x <= end.x && coord.y >= start.y && coord.y <= end.y;
}

// BW1W120 007deae0 BW1M119 0114cb00 (LHCombined Release)
void LHRegion::CentreCoord(LHCoord* out) const
{
	out->x = start.x + (end.x - start.x + 1) / 2;
	out->y = start.y + (end.y - start.y + 1) / 2;
}

// BW1W120 007deb20 BW1M119 0114ca60 (LHCombined Release)
void LHRegion::BoundWithRegion(LHRegion* other)
{
	int left = start.x < other->start.x ? start.x : other->start.x;
	int right = end.x > other->end.x ? end.x : other->end.x;
	int top = start.y < other->start.y ? start.y : other->start.y;
	int bottom = end.y > other->end.y ? end.y : other->end.y;
	start.y = top;
	start.x = left;
	end.x = right;
	end.y = bottom;
}

// BW1W120 007ded80 BW1M119 0114c340 (LHCombined Release)
void LHRegion::GetRect(tagRECT* out) const
{
	out->top = start.y;
	out->bottom = end.y + 1;
	out->left = start.x;
	out->right = end.x + 1;
}

// BW1W120 007debc0 BW1M119 0114c870 (LHCombined Release)
void LHRegionF::CentreCoord(LHCoordF* out) const
{
	out->x = (end.x - start.x + 1.0f) * 0.5f + start.x;
	out->y = (end.y - start.y + 1.0f) * 0.5f + start.y;
}
