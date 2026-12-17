#include "PSysGeom.h"
#include <math.h>
#include <string>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include "GJPrimitive.h"
#ifndef VERSION_BW1WCI
#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#endif
#include "PSysAtomCore.h"
#include "PSysRules.h"
#include "PSysGesture.h"

float DisplayGestures::Fade = 1.0f;
float DisplayGestures::FadeInSpeed = 2.0f;
float DisplayGestures::FadeOutSpeed = 2.0f;

#define RING_SPIN_PERCENT_SCALE 0.01f
#define RING_SPIN_TWO_PI        6.2831855f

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

// BW1W120 00687660 BW1M119 0140aa10
bool UR_RingSpin::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	long count = collection->Atoms.Count;
	if (data->FirstUpdate)
	{
		float step = 1.0f / (float)count;
		data->FirstUpdate = false;
		long index = 0;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			LHMatrix matrix;
			matrix.SetIdentity();
			matrix.RotateY((float)index * step * 3.14159265f);
			atom->SetRotationMatrix(matrix);
			index++;
		}
	}

	float indexScale = 1.0f / (float)(count - 1);
	float period = (float)NRevols * AngularVelocity;
	float phase = (float)fmod(collection->GetAge(), period);
	float used = PercentToUse * RING_SPIN_PERCENT_SCALE;
	if (used <= 0.0f)
	{
		used = 0.0f;
	}
	else if (used >= 1.0f)
	{
		used = 1.0f;
	}
	phase /= period;

	long index = 0;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		float bend = ((float)index * used * indexScale + 1.0f) * 0.5f;
		float eased;
		if (phase < 0.5f)
		{
			float exponent = (float)log(1.0f - bend) * OneOverLogHalf;
			eased = (float)pow(phase * 2.0f, exponent) * 0.5f;
		}
		else
		{
			float exponent = (float)log(1.0f - bend) * OneOverLogHalf;
			eased = 1.0f - (float)pow((1.0f - phase) * 2.0f, exponent) * 0.5f;
		}
		matrix.PostRotateY((float)NRevols * eased * RING_SPIN_TWO_PI);
		atom->SetRotationMatrix(matrix);
		index++;
	}
	return true;
}

void TestDisk::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = 0.0f;
}

void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v)
{
	for (long i = 0; i < uvs->Size; i++)
	{
		uvs->Data[i].U = scale_u * uvs->Data[i].U;
		uvs->Data[i].V = scale_v * uvs->Data[i].V;
	}
}

void ZR_SurfRevol::OffsetUVs(const GJVector<UVCoord>& base_uvs, long num_u, long num_v, GJVector<UVCoord>* uvs,
                             float phase) const
{
	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float remaining = 1.0f - (float)row / ((float)num_v - 1.0f);
		float shift = remaining * remaining;
		for (column = 0; column < num_u; column++)
		{
			uvs->Data[index].U = shift * MaxUVChange * phase + base_uvs.Data[index].U;
			index++;
		}
	}
}

ZR_SurfRevol::CollectionData::~CollectionData()
{
	if (Material != NULL)
	{
		Material->Release();
	}
}

ZR_SurfRevol::~ZR_SurfRevol() {}

UR_RingSpin::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}
