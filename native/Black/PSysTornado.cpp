// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 006d4700 BW1M119 014917f0
UR_CloudGather::UR_CloudGather(PersistentOwner* owner) : AtomCreateRule(owner)
{
	CloudHeight = NULL;
	ScaleFloatProvider = NULL;
	RadiusFloatProvider = NULL;
	MinScaleFactor = 0.0f;
	CreateAllAtOnce = false;
	HeightVaryAmount = 0.0f;
	MaxRadius = 100.0f;
	NumAtoms = 20;
	MaxAngularSpeed = 0.3f;
	TimeToForm = 10.0f;
	FracToMaxSize = 0.5f;
	MaxColor = 255;
	MinColor = 50;
	MaxScaleFactor = 1.0f;
	MinAlpha = 100;
	MaxAlpha = 100;
	SpecLife = 0.2f;
	LightningLife = 0.5f;
	LightningDelay = 4.0f;
	SwitchLife = 0.5f;
	LightningGroup = -1;
	CloudRatioMaxCollection = 2.0f;
	CollectionRadiusInitialScale = 3.0f;
	MaxCloudRatio = 5.0f;
	MinCloudRatio = 1.0f;
	TornadoGroup = 10;
	MaxRadiusSmallSound = 25.0f;
	MaxRadiusMediumSound = 50.0f;
	WindMaxSpeed = 100.0f;
	WindMinSpeed = 40.0f;
	MagnitudeForWindMaxSpeed = 100.0f;
	MagnitudeForWindMinSpeed = 20.0f;
}

// BW1W120 006d4150 BW1M119 01491ef0
UR_CloudMoverNew::UR_CloudMoverNew(PersistentOwner* owner) : UpdateRule(owner)
{
	DelayBeforeMove = 0.0f;
	WindDamping = 0.06f;
	WindMagnification = 60.0f;
}
