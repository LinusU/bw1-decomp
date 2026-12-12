// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/MobileStatic.h>

#include <Black/MobileStaticInfo.h>

// BW1W120 00d3ee54
LHListHead<GBaseOnly> GBaseOnly::AllBases;

// BW1W120 00608710 BW1M119 013c8c20
MobileStatic::MobileStatic(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, float y_angle,
                           float scale)
	: MultiMapFixed(coords, (const GMultiMapFixedInfo*)info, y_angle, scale, 0.0f, 0), Parent(parent), XAngle(0.0f),
	  ZAngle(0.0f)
{
}
