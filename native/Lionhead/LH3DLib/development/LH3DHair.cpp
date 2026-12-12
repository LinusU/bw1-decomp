// Native, non-matching implementations of the hair objects that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>

// BW1W120 00848340 BW1M119 0104db10
void LH3DObjectHair::Init(long param_2, HairGroup** param_3)
{
	HairCount = param_2;
	hairs = param_3;
}
