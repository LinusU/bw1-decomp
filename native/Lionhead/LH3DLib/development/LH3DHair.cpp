// Native, non-matching implementations of the hair objects that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DHair.h>
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>
#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For class LHFile */

#include <string.h> /* For memcpy */

#include <Black/HairGroup.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For LH3DLevelOfDetail::g_b_use_hair */

// BW1W120 00848340 BW1M119 0104db10
void LH3DObjectHair::Init(long param_2, HairGroup** param_3)
{
	HairCount = param_2;
	hairs = param_3;
}

// BW1W120 00846680 BW1M119 inlined
LH3DHair::LH3DHair()
{
	field_0x34 = NULL;
	for (int i = 0; i < 3; i++)
	{
		field_0x0[i].x = 0.0f;
		field_0x0[i].y = 0.0f;
		field_0x0[i].z = 0.0f;
	}
	field_0x24 = 0;
}

// BW1W120 00847890 BW1M119 01040b30
void LH3DHair::ReadBinary(LHFile* file, uint32_t param_3, uint32_t point_count, HairGroup* group)
{
	file->GetSegmentData(&field_0x24, sizeof(field_0x24), -1);
	intersect.ReadBinary(file);
	for (int component = 0; component < 3; component++)
	{
		for (int i = 0; i < 3; i++)
		{
			float* value = component == 0 ? &field_0x0[i].x : component == 1 ? &field_0x0[i].y : &field_0x0[i].z;
			file->GetSegmentData(value, sizeof(*value), -1);
		}
	}
	field_0x34 = new LH3DHairPoint[point_count]();
	hair_group = group;
}

// BW1W120 008479e0 BW1M119 01040980
void HairGroup::Init(long param_1)
{
	hairs = NULL;
	HairCount = 0;
	field_0x0 = true;
	Count0x5c = 6;
	field_0x60 = 1;
	for (int i = 0; i < 3; i++)
	{
		field_0x8[i] = 0x80;
		field_0x14[i] = 0x80;
		field_0x20[i] = 0x80;
		field_0x2c[i] = 0.5f;
		field_0x38[i] = 0.125f;
		field_0x44[i] = 0.5f;
		field_0x50[i] = 0.05f;
	}
	Style = 0;
	EvilGood = 0;
}

// BW1W120 00848180 BW1M119 01138420
void HairGroup::ReadBinary(LHFile* file)
{
	int32_t hair_param;
	file->GetSegmentData(&hair_param, sizeof(hair_param), -1);
	HairCount = file->ReadLong();
	Count0x5c = file->ReadLong();
	field_0x60 = file->ReadLong();
	for (int i = 0; i < 3; i++)
	{
		file->GetSegmentData(&field_0x8[i], sizeof(field_0x8[i]), -1);
		file->GetSegmentData(&field_0x14[i], sizeof(field_0x14[i]), -1);
		file->GetSegmentData(&field_0x20[i], sizeof(field_0x20[i]), -1);
		field_0x2c[i] = file->ReadFloat();
		field_0x38[i] = file->ReadFloat();
		field_0x44[i] = file->ReadFloat();
		field_0x50[i] = file->ReadFloat();
	}
	hairs = new LH3DHair[HairCount];
	for (int i = 0; i < HairCount; i++)
	{
		hairs[i].ReadBinary(file, hair_param, Count0x5c, this);
	}
	field_0x0 = Count0x5c != 0;
}

// BW1W120 00847ce0 BW1M119 inlined
void HairGroup::Draw()
{
	if (field_0x0 && Count0x5c != 0)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Draw();
		}
	}
}

// BW1W120 00848390 BW1M119 0103e910
void LH3DObjectHair::Draw() const
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Draw();
	}
}

// BW1W120 00848350 BW1M119 01146950
void LH3DObjectHair::Update(LH3DMesh* mesh, float param_2, float param_3, LH3DMaterial* material)
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Update(mesh, param_2, param_3, material);
	}
}

// BW1W120 00847c90 BW1M119 inlined
void HairGroup::Update(LH3DMesh* mesh, float param_2, float param_3, LH3DMaterial* material)
{
	field_0x70 = (uint32_t)(uintptr_t)mesh;
	memcpy(&field_0x68, &param_3, sizeof(field_0x68));
	field_0x78 = (uint32_t)(uintptr_t)material;
	if (field_0x0)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Update(param_3);
		}
	}
}

// BW1W120 008467c0 BW1M119 inlined
void LH3DHair::Update(float param_1)
{
	if (LH3DLevelOfDetail::g_b_use_hair)
	{
		BW1_UNIMPLEMENTED("hair strand simulation");
	}
}

// BW1W120 00847060 BW1M119 inlined
void LH3DHair::Draw()
{
	if (LH3DLevelOfDetail::g_b_use_hair)
	{
		BW1_UNIMPLEMENTED("hair strand drawing");
	}
}
