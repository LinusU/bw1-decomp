// Native, non-matching implementations of Morphable functions that upstream has not decompiled yet.
#include <stdio.h>  /* For fprintf, snprintf, sprintf */
#include <string.h> /* For strcat, strcpy */

#include <Lionhead/LH3DLib/development/CAnim.h>             /* For struct CAnim */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>          /* For struct LH3DAnim, struct LH3DAnimSet */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For struct LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DHair.h>          /* For struct LH3DHair */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>    /* For struct LH3DObjectHair */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>     /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>       /* For struct LH3DSubMesh */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/LHMatrix.h>          /* For struct LHMatrix */
#include <Lionhead/LHFile/ver3.0/LHFile.h>                  /* For class LHFile */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>                 /* For LHResetFPU */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include <Black/CreatureAnimInfo.h> /* For struct AnimInfo */
#include <Black/HairGroup.h>        /* For struct HairGroup */
#include <Black/Morphable.h>

// BW1W120 00d3f008
LH3DMaterial* HairMaterial;

namespace
{
// BW1W120 00d3f004
LH3DTexture* HairTexture;
// BW1W120 00d3eefc
char MorphableError[0x100];

// What the files of the meshes and animations are named by
const char CREATURE_MESH_PATH[] = "data\\creaturemesh\\";
const char CREATURE_MESH_EXTENSION[] = ".L3D";

// The animation data of a file is read on demand: this moves to it.
void SeekToAnimData(LHFile& file, uint32_t offset)
{
	if (file.FileMode == LH_FILE_READ_ONLY && file.SegmentOpenFlag && offset < file.SegmentSize)
	{
		file.SetLHFilePointer(file.SegmentName, offset);
	}
}

void BuildMeshPath(char* path, const char* name)
{
	strcpy(path, CREATURE_MESH_PATH);
	strcat(path, name);
	strcat(path, CREATURE_MESH_EXTENSION);
}

// Lays the bones of the mesh out as the base pose and inverts them.
float SetBaseMatrices(Morphable* morphable, LH3DMesh* mesh)
{
	LHMatrix identity;
	identity.SetIdentity();
	float size = LH3DAnim::SetTransform(morphable->BaseMatrices, mesh, identity);
	for (int i = 0; i < morphable->NumBoneMatrices; i++)
	{
		morphable->InverseBaseMatrices[i].SetInverse(morphable->BaseMatrices[i]);
	}
	return size;
}
} // namespace

// BW1W120 00617140 BW1M119 01112840
void morphable_error(char* message, char* detail)
{
	snprintf(MorphableError, sizeof(MorphableError), "%s%s", message, detail);
	fprintf(stderr, "morphable_error: %s\n", MorphableError);
}

// BW1W120 006177e0 BW1M119 01112010
void Morphable::SetActive()
{
	Inactive = false;
	if (field_0x88 == 1)
	{
		LHSys::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, false);
	}
}

// BW1W120 006170e0 BW1M119 01112980
LH3DAnimSet::LH3DAnimSet()
{
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		anims[i] = NULL;
		loaded[i] = LH3D_ANIM_LOAD_STATE_NONE;
		offset[i] = 0;
	}
}

// BW1W120 00617310 BW1M119 01112440
void Morphable::MorphInit(LHPoint& point, long param_3, void* param_4)
{
	DynamicShadow = (LH3DComplexObject*)LH3DObject::Create(LH3DObject::COMPLEX);
	DynamicShadow->SetDynamicLighting(true);
	field_0x4 = (uintptr_t)param_4;
	L3dHairGroup = NEW(110) LH3DObjectHair();
	L3dHairGroup->Init(0, NULL);
	DynamicShadow->hair = L3dHairGroup;
	NumBoneMatrices = 0;
	position = point;
	field_0x88 = param_3;
	Inactive = true;
	Heading = 0;
	field_0xa0 = 0;
	EvilGood = 0;
	field_0xa8 = 0;
	ThinFat = 0;
	field_0xb0 = 0;
	WeakStrong = 0;
	MeshSize = 0;
	field_0x4824 = 1;
	HairGroupCount = 0;
	Size1 = 1.0f;
	CurrentMesh = -1;
	frame = NULL;
	InverseBaseMatrices = NULL;
	BaseMatrices = NULL;
	TransformedMatrices = NULL;
	for (size_t i = 0; i < sizeof(meshes) / sizeof(meshes[0]); i++)
	{
		meshes[i] = NULL;
	}
	for (int i = 0; i < 4; i++)
	{
		CycleAnim[i] = NULL;
		CycleTime[i] = 0;
		CycleWeight[i] = 0;
	}
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		AnimEvents[i] = NULL;
	}
	NumSoundEffects = 0;
	field_0x4830 = 0;
	CycleWeight[0] = 1.0f;
}

// BW1W120 00617470 BW1M119 01112360
uint32_t Morphable::AddHairGroup()
{
	if (HairGroupCount >= 8)
	{
		return 0;
	}
	HairGroups[HairGroupCount] = NEW(155) HairGroup;
	HairGroups[HairGroupCount]->Init(20);
	HairGroupCount++;
	L3dHairGroup->Init(HairGroupCount, HairGroups);
	DynamicShadow->hair = L3dHairGroup;
	return 1;
}

// BW1W120 00617620 BW1M119 01112090
void Morphable::SelectMesh(int param_1)
{
	if (meshes[param_1] != NULL)
	{
		CurrentMesh = param_1;
	}
	if (CurrentMesh != 0)
	{
		SetBaseMatrices(this, meshes[CurrentMesh]);
		CAnim* anim = GetAnim(0, 0);
		if (anim != NULL)
		{
			frame = anim->frames[0];
		}
		return;
	}
	MorphAnims();
	if (DynamicShadow != NULL)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		matrix._41 = position.x;
		matrix._42 = position.y;
		matrix._43 = position.z;
		DynamicShadow->SetMesh(meshes[CurrentMesh], NULL, NULL);
		DynamicShadow->matrix = matrix;
		DynamicShadow->BoneMatrices = TransformedMatrices;
	}
}

// BW1W120 00617dc0 BW1M119 011115b0
void Morphable::LoadAllAndClose()
{
	for (int set = 1; set < MORPHABLE_ANIM_SET_COUNT; set++)
	{
		LH3DAnimSet& anim_set = AnimSets[set];
		for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
		{
			if (anim_set.loaded[i] == LH3D_ANIM_LOAD_STATE_IN_FILE)
			{
				SeekToAnimData(file, anim_set.offset[i]);
				anim_set.anims[i] = NEW(541) CAnim;
				anim_set.anims[i]->ReadBinary(&file);
				anim_set.loaded[i] = LH3D_ANIM_LOAD_STATE_LOADED;
			}
		}
	}
	file.CloseSegment();
	file.Close();
}

// BW1W120 00617ae0 BW1M119 011116d0
uint32_t Morphable::ReadBinary(LHFile* file, AnimInfo* info_1, AnimInfo* info_2)
{
	int32_t version;
	char    name[0x20];

	file->GetSegmentData(&version, sizeof(version), -1);
	if (version < 4)
	{
		file->GetSegmentData(name, sizeof(name), -1);
		if (!LoadBase(name))
		{
			return 0;
		}
		if (!AnimSets[1].ReadBinaryOld(file, info_1, info_2))
		{
			return 0;
		}
		for (int mesh = 2; mesh < 6; mesh++)
		{
			file->GetSegmentData(name, sizeof(name), -1);
			if (name[0] != '\0')
			{
				if (!LoadMesh(name, mesh))
				{
					return 0;
				}
				if (!AnimSets[mesh].ReadBinaryOld(file, info_1, info_2))
				{
					return 0;
				}
			}
		}
		if (version > 1)
		{
			for (int mesh = 6; mesh < 8; mesh++)
			{
				file->GetSegmentData(name, sizeof(name), -1);
				if (name[0] != '\0')
				{
					if (!LoadMesh(name, mesh))
					{
						return 0;
					}
				}
			}
		}
		if (version > 0)
		{
			int32_t hair_group_count;
			file->GetSegmentData(&hair_group_count, sizeof(hair_group_count), -1);
			for (int i = 0; i < hair_group_count; i++)
			{
				AddHairGroup();
				HairGroups[i]->ReadBinary(file);
			}
		}
		ReadExtraDataBinary(file, info_1, info_2, version);
		if (version > 2)
		{
			file->GetSegmentData(name, sizeof(name), -1);
		}
	}
	else
	{
		file->GetSegmentData(name, sizeof(name), -1);
		if (!LoadBase(name))
		{
			return 0;
		}
		for (int mesh = 2; mesh < 8; mesh++)
		{
			file->GetSegmentData(name, sizeof(name), -1);
			if (name[0] != '\0')
			{
				if (!LoadMesh(name, mesh))
				{
					return 0;
				}
			}
		}
		if (!AnimSets[1].ReadBinaryNew(file, info_1, info_2))
		{
			return 0;
		}
		for (int mesh = 2; mesh < 6; mesh++)
		{
			if (meshes[mesh] != NULL)
			{
				if (!AnimSets[mesh].ReadBinaryNew(file, info_1, info_2))
				{
					return 0;
				}
			}
		}
		if (version > 4)
		{
			int32_t value;
			file->GetSegmentData(&value, sizeof(value), -1);
			field_0x4830 = value;
		}
		int32_t hair_group_count;
		file->GetSegmentData(&hair_group_count, sizeof(hair_group_count), -1);
		for (int i = 0; i < hair_group_count; i++)
		{
			AddHairGroup();
			HairGroups[i]->ReadBinary(file);
		}
		ReadExtraDataBinary(file, info_1, info_2, version);
		if (version < 6)
		{
			file->GetSegmentData(name, sizeof(name), -1);
		}
	}
	LoadExtraTexture();
	return 1;
}

// BW1W120 00617ee0 BW1M119 01111220
void Morphable::ReadExtraDataBinary(LHFile* param_1, AnimInfo* param_2, AnimInfo* param_3, long param_4)
{
	int index = 0;
	for (int category = 0; category < param_3->CategoryCount; category++)
	{
		for (int i = 0; i < param_3->Categories[category].AnimationCount; i++, index++)
		{
			if (category >= param_2->CategoryCount || i >= param_2->Categories[category].AnimationCount ||
			    AnimSets[1].loaded[index] == LH3D_ANIM_LOAD_STATE_NONE)
			{
				continue;
			}
			int32_t more;
			param_1->GetSegmentData(&more, sizeof(more), -1);
			while (more != 0)
			{
				int32_t type = 0;
				int32_t time;
				int32_t event_index;
				int32_t event_param;
				if (param_4 != 0)
				{
					param_1->GetSegmentData(&type, sizeof(type), -1);
				}
				param_1->GetSegmentData(&time, sizeof(time), -1);
				param_1->GetSegmentData(&event_index, sizeof(event_index), -1);
				param_1->GetSegmentData(&event_param, sizeof(event_param), -1);
				param_1->GetSegmentData(&more, sizeof(more), -1);
				if (param_4 > 4)
				{
					MorphableAnimEvent* event = NEW(634) MorphableAnimEvent;
					event->Type = type;
					event->Time = time;
					event->Index = event_index;
					event->Param = event_param;
					event->Next = AnimEvents[index];
					AnimEvents[index] = event;
				}
			}
			if (param_3->Categories[category].AnimationType[i] & AnimInfoType_D)
			{
				for (int set = 1; set < MORPHABLE_ANIM_SET_COUNT; set++)
				{
					LH3DAnimSet& anim_set = AnimSets[set];
					if (anim_set.loaded[index] == LH3D_ANIM_LOAD_STATE_IN_FILE)
					{
						anim_set.loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
					}
					else if (anim_set.loaded[index] == LH3D_ANIM_LOAD_STATE_LOADED)
					{
						anim_set.loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
						delete anim_set.anims[index];
						anim_set.anims[index] = NULL;
					}
				}
				MorphableAnimEvent* event = AnimEvents[index];
				while (event != NULL)
				{
					MorphableAnimEvent* next = event->Next;
					delete event;
					event = next;
				}
				AnimEvents[index] = NULL;
			}
		}
	}
}

// BW1W120 00618360 BW1M119 01110b70
uint32_t Morphable::LoadBase(char* param_1)
{
	char     path[0x100];
	uint32_t length;

	BuildMeshPath(path, param_1);
	if (LHFileLength(path, &length) != LH_FILE_RESULT_OK)
	{
		morphable_error("Can't open town : ", path);
		return 0;
	}
	void* buffer = LH3DMem::Alloc(length);
	LHLoadData(path, buffer, length, &length);
	for (int i = 0; i < 2; i++)
	{
		LH3DMesh* mesh = LH3DMesh::Create(buffer, false);
		if (mesh == NULL)
		{
			morphable_error("Mesh file invalid : ", path);
			LH3DMem::Free(buffer);
			return 0;
		}
		if (mesh->SubmeshCount != 1)
		{
			morphable_error("House count not 1 : ", path);
			LH3DMem::Free(buffer);
			mesh->Release();
			return 0;
		}
		if (meshes[i] != NULL)
		{
			meshes[i]->Release();
		}
		meshes[i] = mesh;
		strcpy(names[1].string, param_1);
	}
	LH3DMem::Free(buffer);
	NumBoneMatrices = meshes[1]->submeshes[0]->NumBones;
	delete TransformedMatrices;
	delete BaseMatrices;
	delete InverseBaseMatrices;
	TransformedMatrices = (LHMatrix*)NEW(787) char[NumBoneMatrices * sizeof(LHMatrix)];
	BaseMatrices = (LHMatrix*)NEW(788) char[NumBoneMatrices * sizeof(LHMatrix)];
	InverseBaseMatrices = (LHMatrix*)NEW(789) char[NumBoneMatrices * sizeof(LHMatrix)];
	MeshSize = SetBaseMatrices(this, meshes[1]);
	return 1;
}

// BW1W120 006186b0 BW1M119 011109f0
uint32_t Morphable::LoadExtraTexture()
{
	if (HairTexture != NULL)
	{
		return 0;
	}
	HairTexture = LH3DTexture::Create((void*)"data\\c_ape_hair.raw", 0x41, 0xffffffff, NULL);
	if (HairTexture == NULL)
	{
		return 0;
	}
	if (HairMaterial != NULL)
	{
		delete HairMaterial;
	}
	HairMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, HairTexture);
	if (HairMaterial == NULL)
	{
		return 0;
	}
	HairMaterial->AlphaReference = 0x32;
	return 1;
}

// BW1W120 00618720 BW1M119 01110510
uint32_t Morphable::LoadMesh(char* param_2, int param_3)
{
	char     path[0x100];
	char     message[0x100];
	uint32_t length;

	BuildMeshPath(path, param_2);
	if (LHFileLength(path, &length) != LH_FILE_RESULT_OK)
	{
		morphable_error("Can't open town : ", path);
		return 0;
	}
	void* buffer = LH3DMem::Alloc(length);
	LHLoadData(path, buffer, length, &length);
	bool32_t  dont_care_about_textures = param_3 >= 4 && param_3 <= 7;
	LH3DMesh* mesh = LH3DMesh::Create(buffer, dont_care_about_textures);
	if (mesh == NULL)
	{
		morphable_error("Mesh file invalid : ", path);
		LH3DMem::Free(buffer);
		return 0;
	}
	const char* failure = NULL;
	if (mesh->SubmeshCount != 1)
	{
		failure = "House count not 1 : ";
	}
	else if (mesh->submeshes[0]->NumBones != meshes[1]->submeshes[0]->NumBones)
	{
		failure = "Bone count does not match base bone count : ";
	}
	else if (mesh->submeshes[0]->NumPrimitives != meshes[1]->submeshes[0]->NumPrimitives)
	{
		failure = "Room count does not match base room count : ";
	}
	else
	{
		LH3DSubMesh* base_submesh = meshes[1]->submeshes[0];
		LH3DSubMesh* submesh = mesh->submeshes[0];
		for (int i = 0; i < submesh->NumPrimitives; i++)
		{
			LH3DPrimitive* base_primitive = base_submesh->primitives_[i];
			LH3DPrimitive* primitive = submesh->primitives_[i];
			if (dont_care_about_textures)
			{
				primitive->Material.texture = base_primitive->Material.texture;
			}
			if (primitive->NumVertices != base_primitive->NumVertices)
			{
				sprintf(message, "Vertex count is %d but base mesh has count of %d : ", primitive->NumVertices,
				        base_primitive->NumVertices);
				failure = message;
				break;
			}
			if (primitive->NumTriangles != base_primitive->NumTriangles)
			{
				failure = "Triangle count does not match base triangle count : ";
				break;
			}
		}
	}
	if (failure != NULL)
	{
		morphable_error((char*)failure, path);
		LH3DMem::Free(buffer);
		mesh->Release();
		return 0;
	}
	if (meshes[param_3] != NULL)
	{
		meshes[param_3]->Release();
	}
	meshes[param_3] = mesh;
	strcpy(names[param_3].string, param_2);
	LH3DMem::Free(buffer);
	SetBaseMatrices(this, meshes[param_3]);
	return 1;
}

namespace
{
// The texture of the mesh blends between the neutral mesh and the good or evil one, in 256ths.
const float MORPH_TEXTURE_BLEND_SCALE = 256.0f;
const int   MORPH_MESH_NEUTRAL = 1;
const int   MORPH_MESH_EVIL = 2;
const int   MORPH_MESH_GOOD = 3;
// How far to either side the creature has to be before its hair changes to the extreme style.
const double HAIR_EXTREME_EVIL_GOOD = 0.95;
enum
{
	HAIR_STYLE_NORMAL = 0,
	HAIR_STYLE_EVIL = 1,
	HAIR_STYLE_GOOD = 2,
};
} // namespace

// BW1W120 00619500 BW1M119 0110f960
void Morphable::MorphTexture()
{
	int   target_mesh;
	float evil_good_amount;
	if (EvilGood < 0.0f)
	{
		target_mesh = meshes[MORPH_MESH_EVIL] != NULL ? MORPH_MESH_EVIL : MORPH_MESH_NEUTRAL;
		evil_good_amount = -EvilGood;
	}
	else
	{
		target_mesh = meshes[MORPH_MESH_GOOD] != NULL ? MORPH_MESH_GOOD : MORPH_MESH_NEUTRAL;
		evil_good_amount = EvilGood;
	}

	LH3DMesh* mesh = meshes[0];
	if (mesh->SkinCount > 0)
	{
		unsigned long blend = (unsigned long)(int)(evil_good_amount * MORPH_TEXTURE_BLEND_SCALE);
		for (int skin = 0; skin < mesh->SkinCount; skin = skin + 1, mesh = meshes[0])
		{
			LH3DTexture* texture = mesh->skins[skin];
			LH3DSRAMTex* dest = texture->GetSRamTex();
			LH3DSRAMTex* from = meshes[MORPH_MESH_NEUTRAL]->skins[skin]->GetSRamTex();
			LH3DSRAMTex* to = meshes[target_mesh]->skins[skin]->GetSRamTex();
			dest->Blend(blend, from, to);
			uint32_t type = texture->Flags & LH3D_TEXTURE_FLAGS_TYPE_MASK;
			if (type == LH3D_TEXTURE_TYPE_NAMED || type == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
			{
				texture->ReloadPending = true;
			}
		}
	}

	for (int group = 0; group < HairGroupCount; group++)
	{
		HairGroup* hair_group = HairGroups[group];
		hair_group->EvilGood = EvilGood;
		if (EvilGood < -HAIR_EXTREME_EVIL_GOOD)
		{
			hair_group->Style = HAIR_STYLE_EVIL;
		}
		else if (EvilGood > HAIR_EXTREME_EVIL_GOOD)
		{
			hair_group->Style = HAIR_STYLE_GOOD;
		}
		else
		{
			hair_group->Style = HAIR_STYLE_NORMAL;
		}
	}
}

// BW1W120 00619100 BW1M119 0110fba0
void Morphable::MorphAnims()
{
	LHMatrix identity;
	identity.SetIdentity();

	int   evil_good_set;
	int   thin_fat_set;
	float evil_good_weight;
	float thin_fat_weight;
	if (field_0xa0 < 0.0f)
	{
		evil_good_set = meshes[2] != NULL ? 2 : 1;
		evil_good_weight = -field_0xa0;
	}
	else
	{
		evil_good_set = meshes[3] != NULL ? 3 : 1;
		evil_good_weight = field_0xa0;
	}
	if (field_0xa8 < 0.0f)
	{
		thin_fat_set = meshes[4] != NULL ? 4 : 1;
		thin_fat_weight = -field_0xa8;
	}
	else
	{
		thin_fat_set = meshes[5] != NULL ? 5 : 1;
		thin_fat_weight = field_0xa8;
	}
	// The base matrices and the inverse base matrices hold the poses of the two meshes that are blended in
	LH3DAnim::SetTransform(TransformedMatrices, meshes[1], identity);
	LH3DAnim::SetTransform(BaseMatrices, meshes[evil_good_set], identity);
	LH3DAnim::SetTransform(InverseBaseMatrices, meshes[thin_fat_set], identity);
	for (int i = 0; i < NumBoneMatrices; i++)
	{
		for (int j = 0; j < 12; j++)
		{
			float current = TransformedMatrices[i].m[j];
			TransformedMatrices[i].m[j] = (InverseBaseMatrices[i].m[j] - current) * thin_fat_weight +
			                              (BaseMatrices[i].m[j] - current) * evil_good_weight + current;
		}
	}
	LH3DAnim::UnFinishTransform(TransformedMatrices, meshes[0], identity);
	for (int i = 0; i < meshes[0]->SubmeshCount; i++)
	{
		LH3DBone* bones = meshes[0]->submeshes[i]->Bones;
		for (int j = 0; j < NumBoneMatrices; j++)
		{
			bones[j].Matrix = TransformedMatrices[j];
		}
	}
	if (CurrentMesh == 0)
	{
		SetBaseMatrices(this, meshes[0]);
	}
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		if (AnimSets[0].anims[i] != NULL)
		{
			delete AnimSets[0].anims[i];
			AnimSets[0].anims[i] = NULL;
		}
	}
	CAnim* anim = GetAnim(0, 0);
	if (anim != NULL)
	{
		frame = anim->frames[0];
	}
}

// BW1W120 00619650 BW1M119 01086c40
CAnim* Morphable::GetAnim(long anim_index, long param_3)
{
	if (CurrentMesh == 6 || CurrentMesh == 7)
	{
		return GetSetAnim(anim_index, 1, param_3);
	}
	return GetSetAnim(anim_index, CurrentMesh, param_3);
}

#define MORPHABLE_SOUND_EFFECT_COUNT 16

enum MORPHABLE_ANIM_EVENT_TYPE
{
	MORPHABLE_ANIM_EVENT_SOUND = 0,
	MORPHABLE_ANIM_EVENT_HAIR_GROUP = 1,
	MORPHABLE_ANIM_EVENT_SOUND_FLAGGED = 2,
};

// BW1W120 006178c0 BW1M119 inlined
void Morphable::AddSoundEvent(float fraction, int sound, int param, bool flag)
{
	if (NumSoundEffects == MORPHABLE_SOUND_EFFECT_COUNT)
	{
		return;
	}
	int index = 0;
	while (index < NumSoundEffects && fraction > SoundEffects[index].Fraction)
	{
		index++;
	}
	for (int i = NumSoundEffects; i > index; i--)
	{
		SoundEffects[i] = SoundEffects[i - 1];
	}
	SoundEffects[index].Fraction = fraction;
	SoundEffects[index].Sound = sound;
	SoundEffects[index].Param = param;
	SoundEffects[index].Flag = flag;
	NumSoundEffects++;
}

// BW1W120 00617970 BW1M119 01111d40
void Morphable::CheckSounds(long anim_index, long from_time, long to_time)
{
	if (from_time == to_time)
	{
		return;
	}
	for (MorphableAnimEvent* event = AnimEvents[anim_index]; event != NULL; event = event->Next)
	{
		if (event->Time < from_time || event->Time >= to_time)
		{
			continue;
		}
		switch (event->Type)
		{
		case MORPHABLE_ANIM_EVENT_SOUND:
		case MORPHABLE_ANIM_EVENT_SOUND_FLAGGED:
			AddSoundEvent((float)(event->Time - from_time) / (float)(to_time - from_time), event->Index, event->Param,
			              event->Type == MORPHABLE_ANIM_EVENT_SOUND_FLAGGED);
			break;
		case MORPHABLE_ANIM_EVENT_HAIR_GROUP:
			HairGroups[event->Index]->field_0x0 = event->Param == 0;
			break;
		}
	}
}

// BW1W120 00617a10 BW1M119 01111c30
long Morphable::AdvanceCyclic(long anim_index, long time, long delta)
{
	CAnim* anim = GetAnim(anim_index, 0);
	long   end_time = time + delta;
	if (delta == 0)
	{
		return time;
	}
	CheckSounds(anim_index, time, end_time);
	if (end_time >= anim->Duration)
	{
		end_time -= anim->Duration;
		if (end_time > 0)
		{
			CheckSounds(anim_index, time - anim->Duration, end_time);
		}
	}
	if (end_time >= anim->Duration)
	{
		end_time = anim->Duration - 1;
	}
	return end_time;
}

// BW1W120 00617a80 BW1M119 01111b50
long Morphable::AdvanceSimple(long anim_index, long time, long delta)
{
	CAnim* anim = GetAnim(anim_index, 0);
	long   end_time = time + delta;
	if (end_time > anim->Duration)
	{
		end_time = anim->Duration;
	}
	CheckSounds(anim_index, time, end_time);
	return end_time;
}

// BW1W120 00617860 BW1M119 null
void Morphable::SetCycleAnim(long anim_index)
{
	if (anim_index == -1)
	{
		CycleAnim[0] = NULL;
		return;
	}
	CycleAnim[0] = GetAnim(anim_index, 0);
	CycleWeight[0] = 1.0f;
}

// BW1W120 00617eb0 BW1M119 01111500
void Morphable::SetAnimTime(int anim_index, int duration)
{
	for (int anim_set = 0; anim_set < MORPHABLE_ANIM_SET_COUNT; anim_set++)
	{
		CAnim* anim = GetSetAnim(anim_index, anim_set, 0);
		if (anim != NULL)
		{
			anim->Duration = duration;
		}
	}
}

// BW1W120 00619690 BW1M119 01086830
CAnim* Morphable::GetSetAnim(long param_1, long param_2, long param_3)
{
	if (param_2 < 0 || param_2 >= MORPHABLE_ANIM_SET_COUNT)
	{
		return NULL;
	}
	LH3DAnimSet& anim_set = AnimSets[param_2];
	if (anim_set.anims[param_1] != NULL)
	{
		return anim_set.anims[param_1];
	}
	LHResetFPU();
	switch (param_2)
	{
	case 0: {
		int   evil_good_set;
		int   thin_fat_set;
		float evil_good_weight;
		float thin_fat_weight;
		if (field_0xa0 < 0.0f)
		{
			evil_good_set = meshes[2] != NULL ? 2 : 1;
			evil_good_weight = -field_0xa0;
		}
		else
		{
			evil_good_set = meshes[3] != NULL ? 3 : 1;
			evil_good_weight = field_0xa0;
		}
		if (field_0xa8 < 0.0f)
		{
			thin_fat_set = meshes[4] != NULL ? 4 : 1;
			thin_fat_weight = -field_0xa8;
		}
		else
		{
			thin_fat_set = meshes[5] != NULL ? 5 : 1;
			thin_fat_weight = field_0xa8;
		}
		CAnim* anim = GetSetAnim(param_1, 1, param_3);
		CAnim* evil_good_anim = GetSetAnim(param_1, evil_good_set, 0);
		CAnim* thin_fat_anim = GetSetAnim(param_1, thin_fat_set, 0);
		if (anim == NULL || evil_good_anim == NULL || thin_fat_anim == NULL)
		{
			return NULL;
		}
		CAnim* stand = GetSetAnim(0, 1, param_3);
		CAnim* evil_good_stand = GetSetAnim(0, evil_good_set, 0);
		CAnim* thin_fat_stand = GetSetAnim(0, thin_fat_set, 0);
		anim_set.anims[param_1] =
			NEW(1337) CAnim(anim, stand->frames[0], evil_good_anim, evil_good_stand->frames[0], evil_good_weight,
			                thin_fat_anim, thin_fat_stand->frames[0], thin_fat_weight);
		return anim_set.anims[param_1];
	}
	case 1:
		if (anim_set.loaded[param_1] != LH3D_ANIM_LOAD_STATE_IN_FILE || !file.OpenFlag)
		{
			return NULL;
		}
		SeekToAnimData(file, anim_set.offset[param_1]);
		anim_set.anims[param_1] = NEW(1355) CAnim;
		anim_set.anims[param_1]->ReadBinary(&file);
		anim_set.loaded[param_1] = LH3D_ANIM_LOAD_STATE_LOADED;
		return anim_set.anims[param_1];
	default:
		if (anim_set.loaded[param_1] == LH3D_ANIM_LOAD_STATE_IN_FILE)
		{
			if (!file.OpenFlag)
			{
				return NULL;
			}
			SeekToAnimData(file, anim_set.offset[param_1]);
			anim_set.anims[param_1] = NEW(1425) CAnim;
			anim_set.anims[param_1]->ReadBinary(&file);
			anim_set.loaded[param_1] = LH3D_ANIM_LOAD_STATE_LOADED;
			return anim_set.anims[param_1];
		}
		CAnim* base_anim = GetSetAnim(param_1, 1, param_3);
		if (base_anim == NULL)
		{
			return NULL;
		}
		anim_set.anims[param_1] = NEW(1437) CAnim(base_anim);
		if (param_1 != 0)
		{
			anim_set.anims[param_1]->AdjustForNewBasedOnStand(AnimSets[1].anims[0], anim_set.anims[0]);
		}
		return anim_set.anims[param_1];
	}
}

// BW1W120 006199f0 BW1M119 0110f640
uint32_t LH3DAnimSet::ReadBinaryOld(LHFile* file, AnimInfo* info, AnimInfo* other_info)
{
	int index = 0;
	for (int category = 0; category < other_info->CategoryCount; category++)
	{
		for (int i = 0; i < other_info->Categories[category].AnimationCount; i++, index++)
		{
			anims[index] = NULL;
			loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
			offset[index] = 0;
			if (category >= info->CategoryCount || i >= info->Categories[category].AnimationCount)
			{
				continue;
			}
			int32_t present;
			file->GetSegmentData(&present, sizeof(present), -1);
			if (present == 0)
			{
				continue;
			}
			loaded[index] = LH3D_ANIM_LOAD_STATE_LOADED;
			anims[index] = NEW(1480) CAnim;
			anims[index]->ReadBinary(file);
			AnimInfoType type = other_info->Categories[category].AnimationType[i];
			if (type & AnimInfoType_C)
			{
				anims[index]->Cyclic = true;
			}
			if (type & AnimInfoType_N)
			{
				anims[index]->Cyclic = false;
			}
		}
	}
	return 1;
}

// BW1W120 00619b80 BW1M119 0110f440
uint32_t LH3DAnimSet::ReadBinaryNew(LHFile* param_2, AnimInfo* param_3, AnimInfo* param_4)
{
	int index = 0;
	for (int category = 0; category < param_4->CategoryCount; category++)
	{
		for (int i = 0; i < param_4->Categories[category].AnimationCount; i++, index++)
		{
			anims[index] = NULL;
			loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
			offset[index] = 0;
			if (category >= param_3->CategoryCount || i >= param_3->Categories[category].AnimationCount)
			{
				continue;
			}
			int32_t anim_offset;
			param_2->GetSegmentData(&anim_offset, sizeof(anim_offset), -1);
			if (anim_offset != 0)
			{
				loaded[index] = LH3D_ANIM_LOAD_STATE_IN_FILE;
				offset[index] = anim_offset;
			}
		}
	}
	int32_t end_offset;
	param_2->GetSegmentData(&end_offset, sizeof(end_offset), -1);
	SeekToAnimData(*param_2, end_offset);
	return 1;
}

#define MORPH_UPDATE_THRESHOLD 0.03f

namespace
{
enum MORPH_TARGET_MESH
{
	MORPH_TARGET_MESH_WORKING = 0,
	MORPH_TARGET_MESH_NEUTRAL = 1,
	MORPH_TARGET_MESH_EVIL = 2,
	MORPH_TARGET_MESH_GOOD = 3,
	MORPH_TARGET_MESH_THIN = 4,
	MORPH_TARGET_MESH_FAT = 5,
	MORPH_TARGET_MESH_WEAK = 6,
	MORPH_TARGET_MESH_STRONG = 7,
};

// The mesh that the value morphs towards, or the neutral one when the artist has not made it.
int PickMorphTarget(LH3DMesh* const* meshes, float value, MORPH_TARGET_MESH negative, MORPH_TARGET_MESH positive)
{
	MORPH_TARGET_MESH target = value < 0.0f ? negative : positive;
	return meshes[target] != NULL ? target : MORPH_TARGET_MESH_NEUTRAL;
}

float MorphVertexComponent(float base, float evil_good, float thin_fat, float weak_strong, float evil_good_weight,
                           float thin_fat_weight, float weak_strong_weight)
{
	return (evil_good - base) * evil_good_weight + (thin_fat - base) * thin_fat_weight +
	       (weak_strong - base) * weak_strong_weight + base;
}

void MorphVertex(LH3DVertex* out, const LH3DVertex* base, const LH3DVertex* evil_good, const LH3DVertex* thin_fat,
                 const LH3DVertex* weak_strong, float evil_good_weight, float thin_fat_weight, float weak_strong_weight)
{
	const float*     base_floats = &base->position.x;
	const float*     evil_good_floats = &evil_good->position.x;
	const float*     thin_fat_floats = &thin_fat->position.x;
	const float*     weak_strong_floats = &weak_strong->position.x;
	float*           out_floats = &out->position.x;
	static const int MORPHED_COMPONENTS[] = {0, 1, 2, 5, 6, 7};
	for (int i = 0; i < 6; i++)
	{
		int c = MORPHED_COMPONENTS[i];
		out_floats[c] =
			MorphVertexComponent(base_floats[c], evil_good_floats[c], thin_fat_floats[c], weak_strong_floats[c],
			                     evil_good_weight, thin_fat_weight, weak_strong_weight);
	}
	float length = sqrtf(out->normal.x * out->normal.x + out->normal.y * out->normal.y + out->normal.z * out->normal.z);
	float inverse_length = 1.0f / length;
	out->normal.x *= inverse_length;
	out->normal.y *= inverse_length;
	out->normal.z *= inverse_length;
}
} // namespace

// BW1W120 00618d10 BW1M119 01110080
void Morphable::MorphVertices()
{
	int       evil_good_mesh = PickMorphTarget(meshes, EvilGood, MORPH_TARGET_MESH_EVIL, MORPH_TARGET_MESH_GOOD);
	int       thin_fat_mesh = PickMorphTarget(meshes, ThinFat, MORPH_TARGET_MESH_THIN, MORPH_TARGET_MESH_FAT);
	int       weak_strong_mesh = PickMorphTarget(meshes, WeakStrong, MORPH_TARGET_MESH_WEAK, MORPH_TARGET_MESH_STRONG);
	float     evil_good_weight = fabsf(EvilGood);
	float     thin_fat_weight = fabsf(ThinFat);
	float     weak_strong_weight = fabsf(WeakStrong);
	LH3DMesh* working = meshes[MORPH_TARGET_MESH_WORKING];
	for (int i = 0; i < working->SubmeshCount; i++)
	{
		LH3DSubMesh* submesh = working->submeshes[i];
		LH3DSubMesh* base_submesh = meshes[MORPH_TARGET_MESH_NEUTRAL]->submeshes[i];
		LH3DSubMesh* evil_good_submesh = meshes[evil_good_mesh]->submeshes[i];
		LH3DSubMesh* thin_fat_submesh = meshes[thin_fat_mesh]->submeshes[i];
		LH3DSubMesh* weak_strong_submesh = meshes[weak_strong_mesh]->submeshes[i];
		for (int j = 0; j < submesh->NumPrimitives; j++)
		{
			LH3DPrimitive* primitive = submesh->primitives_[j];
			LH3DPrimitive* base = base_submesh->primitives_[j];
			LH3DPrimitive* evil_good_primitive = evil_good_submesh->primitives_[j];
			LH3DPrimitive* thin_fat_primitive = thin_fat_submesh->primitives_[j];
			LH3DPrimitive* weak_strong_primitive = weak_strong_submesh->primitives_[j];
			for (int k = 0; k < primitive->NumVertices; k++)
			{
				MorphVertex(&primitive->Vertices[k], &base->Vertices[k], &evil_good_primitive->Vertices[k],
				            &thin_fat_primitive->Vertices[k], &weak_strong_primitive->Vertices[k], evil_good_weight,
				            thin_fat_weight, weak_strong_weight);
			}
		}
	}
}

// BW1W120 00618c40 BW1M119 0107bcd0
void Morphable::UpdateMorphing()
{
	if (fabsf(EvilGood - field_0xa0) >= MORPH_UPDATE_THRESHOLD)
	{
		field_0xa0 = EvilGood;
		field_0xa8 = ThinFat;
		field_0xb0 = WeakStrong;
		MorphTexture();
		MorphAnims();
		MorphVertices();
	}
	else if (fabsf(ThinFat - field_0xa8) >= MORPH_UPDATE_THRESHOLD)
	{
		field_0xa8 = ThinFat;
		field_0xb0 = WeakStrong;
		MorphAnims();
		MorphVertices();
	}
	else if (fabsf(WeakStrong - field_0xb0) >= MORPH_UPDATE_THRESHOLD)
	{
		field_0xb0 = WeakStrong;
		MorphVertices();
	}
}

// BW1W120 006182f0 BW1M119 01110f20
void Morphable::SetPos(const LHPoint& pos)
{
	position = pos;
	position.y = LH3DIsland::GetAltitude(pos);
}

// Frees the hairs of a group together with their points.
// BW1W120 006172b4 BW1M119 inlined
static void ReleaseHairGroup(HairGroup* group)
{
	if (group->hairs != NULL)
	{
		for (int i = 0; i < group->HairCount; i++)
		{
			delete[] group->hairs[i].field_0x34;
		}
		delete[] group->hairs;
	}
	delete group;
}

// BW1W120 006171a0 BW1M119 01112650
Morphable::~Morphable()
{
	DynamicShadow->Release();
	delete L3dHairGroup;
	for (size_t i = 0; i < sizeof(meshes) / sizeof(meshes[0]); i++)
	{
		if (meshes[i] != NULL)
		{
			meshes[i]->Release();
			meshes[i] = NULL;
		}
	}
	delete TransformedMatrices;
	delete BaseMatrices;
	delete InverseBaseMatrices;
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		for (MorphableAnimEvent* event = AnimEvents[i]; event != NULL;)
		{
			MorphableAnimEvent* following = event->Next;
			delete event;
			event = following;
		}
	}
	for (int i = 0; i < HairGroupCount; i++)
	{
		if (HairGroups[i] != NULL)
		{
			ReleaseHairGroup(HairGroups[i]);
		}
		HairGroups[i] = NULL;
	}
	for (int set = MORPHABLE_ANIM_SET_COUNT - 1; set >= 0; set--)
	{
		for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
		{
			delete AnimSets[set].anims[i];
		}
	}
}
