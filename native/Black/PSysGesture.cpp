// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 00689ff0 BW1M119 014109f0
ZR_ChainGesture::ZR_ChainGesture(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	AdjustInitialScale = NULL;
	MinEmitDist = 0.0f;
	InTestMode = false;
	PredictNextPosition = true;
	DieAge = 1.0f;
	DrawOnFirstUpdate = true;
}
