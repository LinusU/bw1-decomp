#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For class UR_GesturingRecognised */
#include "AnimatedGesture.h"

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 12)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

LHRegionF UR_GesturingRecognised::TransformedRegion;

ZR_ChainGesture::ParentCollectionData::ParentCollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Active(false)
{
}

AnimatedGesture::AnimatedGesture()
{
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxZ = 1.0f;
	MaxX = 1.0f;
	MinZ = 0.0f;
	MinX = 0.0f;
}

AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(2039) AnimatedGesture();
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}
