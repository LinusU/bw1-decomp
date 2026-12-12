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

// BW1W120 006883e0 BW1M119 014127e0
UR_GesturingRecognised::UR_GesturingRecognised(PersistentOwner* owner) : AtomCreateRule(owner)
{
	LightSheetHeightScale = 1.0f;
	WiggleFreq = 1.0f;
	WiggleMag = 0.1f;
	WiggleSpeed = 0.1f;
	WigglePhaseSpeed = 1.0f;
	WiggleMagY = 0.1f;
	HeightOffset = 0.0f;
	DoTransition = false;
	SpriteCreator = NULL;
	field_0x80 = 0;
	SparkleGroup = -1;
	TimeToIdeal = 8.0f;
	GoToIdeal = true;
	InterpGain = 0.5f;
	DieAge = 3.0f;
	LightSheetDieAge = 2.0f;
	NumAtoms = 20;
	MaxAlpha = 100.0f;
	DispersalTime = 3.0f;
	ExplodePause = 0.2f;
	ExplodeFactor = 10.0f;
	CollectionAlphaPulse = 255;
	CollectionAlphaInit = 50;
	ShrinkTimeAfterDispersal = 2.0f;
	HandPulseDuration = 0.5f;
	field_0x84 = 50;
	field_0x88 = 255;
}

// BW1W120 inlined BW1M119 01413180
UR_GesturingRecognised::~UR_GesturingRecognised() {}
