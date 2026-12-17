#include <Lionhead/LH3DLib/development/LH3DHair.h>
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>
#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For class LHFile */
#include <string.h>                        /* For memcpy */
#include "Black/HairGroup.h"
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For LH3DLevelOfDetail::g_b_use_hair */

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

void HairGroup::Init(long param_1)
{
	hairs = NULL;
	HairCount = 0;
	Visible = true;
	NumSegments = 6;
	MappingIndex = 1;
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
	AlignmentType = HAIR_GROUP_ALIGNMENT_NEUTRAL;
	Alignment = 0;
}

void HairGroup::Update(LH3DMesh* mesh, float param_2, float param_3, LH3DMaterial* material)
{
	field_0x70 = (uint32_t)mesh;
	memcpy(&field_0x68, &param_3, sizeof(field_0x68));
	field_0x78 = (uint32_t)material;
	if (Visible)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Update(param_3);
		}
	}
}

void HairGroup::Draw()
{
	if (Visible && NumSegments != 0)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Draw();
		}
	}
}

void HairGroup::ReadBinary(LHFile* file)
{
	int32_t hair_param;
	file->GetSegmentData(&hair_param, sizeof(hair_param), -1);
	HairCount = file->ReadLong();
	NumSegments = file->ReadLong();
	MappingIndex = file->ReadLong();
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
	for (int hair_index = 0; hair_index < HairCount; hair_index++)
	{
		hairs[hair_index].ReadBinary(file, hair_param, NumSegments, this);
	}
	Visible = NumSegments != 0;
}

void LH3DObjectHair::Init(long param_2, HairGroup** param_3)
{
	HairCount = param_2;
	hairs = param_3;
}

void LH3DObjectHair::Update(LH3DMesh* mesh, float param_2, float param_3, LH3DMaterial* material)
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Update(mesh, param_2, param_3, material);
	}
}

void LH3DObjectHair::Draw() const
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Draw();
	}
}
