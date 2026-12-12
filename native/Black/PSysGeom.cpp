// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 00686200 BW1M119 0140b900
ZR_SurfRevol::ZR_SurfRevol(PersistentOwner* owner) : AtomCreateRule(owner)
{
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x3f = 1;
	MaterialUseTextureAlpha = true;
	ColorB = 255;
	ColorG = 255;
	ColorR = 255;
	ColorA = 255;
	TextureHeight = 256;
	TextureWidth = 256;
	SpeedU = 0.1f;
	SpeedV = 0.1f;
	UseLighting = true;
	NumU = 10;
	NumV = 10;
	UseSphere = true;
	ChangeSpecColor = true;
	FunctionIndex = 0;
	SpecColorB = 0;
	SpecColorG = 0;
	SpecColorR = 0;
	FadeAlphas = false;
	ClampToLandscape = false;
	DoRaiseAboveLandscape = false;
	HeightAboveLandscape = 0.0f;
	RaiseAboveLandscapeRadius = 0.0f;
	MaxUVChange = 1.0f;
	MaxVertexChange = 1.0f;
	field_0x68 = 1.0f;
	AlphaFadeIn = 0.4f;
	AlphaFadeOut = 0.4f;
	field_0x80 = 10.0f;
	Scale = 1.0f;
}
