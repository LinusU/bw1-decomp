// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <Black/FireEffect.h>

#include <Black/Camera.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/GJUtils.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/Rand.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

// The burn sounds that are audible at the moment, together with the distance of the farthest one from the camera.
struct BurnSoundEntry
{
	FireEffect* Fire;
	float       Distance;
};

struct TBurnSounds
{
	float           MaxDistance;
	BurnSoundEntry* Entries;
	int32_t         Count;

	// BW1W120 inlined BW1M119 01091530
	void FindMaxDist()
	{
		MaxDistance = 0.0f;
		for (int32_t index = 0; index < Count; index++)
		{
			if (!(Entries[index].Distance < MaxDistance))
			{
				MaxDistance = Entries[index].Distance;
			}
		}
	}
};

// BW1W120 00da09c8 BW1M119 inlined
static TBurnSounds BurnSounds;
// BW1W120 00da09e4 BW1M119 inlined
uint8_t FireEffect::CurrentProcessSlot;
// BW1W120 00da09e5 BW1M119 inlined
uint8_t FireEffect::NextProcessSlot;

// BW1W120 00730760 BW1M119 01091670
void FireEffect::ProcessList()
{
	CurrentProcessSlot = 0;
	for (int32_t index = 0; index < BurnSounds.Count; index++)
	{
		BurnSoundEntry* entry = &BurnSounds.Entries[index];
		if (entry->Fire != NULL)
		{
			entry->Distance =
				GUtils::GetDistanceInMetres(entry->Fire->GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		}
	}
	BurnSounds.FindMaxDist();
	FOREACH_LH_LIST_HEAD_SAFE(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (!(fire->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && fire->ProcessSlot == CurrentProcessSlot)
		{
			fire->Process();
		}
	}
	for (int32_t index = 0; index < BurnSounds.Count; index++)
	{
		if (BurnSounds.Entries[index].Fire != NULL)
		{
			BurnSounds.Entries[index].Fire->PlayBurnSound();
		}
	}
}

// BW1W120 007305f0 BW1M119 011557e0
Object* FireEffect::GetObjectA()
{
	return BurningObject;
}

// BW1W120 00730850 BW1M119 inlined
void FireEffect::DebugDraw() {}

// BW1W120 00730b00 BW1M119 01154180
bool32_t FireEffect::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Charing);
	file.WriteSafe(CurrentProcessSlot);
	file.WriteSafe(ProcessSlot);
	file.WriteSafe(NextProcessSlot);
	file.WriteIt(Temperature);
	file.WriteIt(PreviousTemperature);
	file.WritePtr(BurningObject);
	file.WritePtr(Source);
	file.WritePtr(Player);
	file.WritePtr(FireReaction);
	file.WriteSafe(Flags);
	file.WritePtr(NextCaused);
	file.WritePtr(FirstCaused);
	if (file.WriteSafe(Firemen))
	{
		file.WriteSafe(CurrentProcessSlot);
		file.WriteSafe(NextProcessSlot);
	}
	return true;
}

// BW1W120 00730df0 BW1M119 01153cc0
bool32_t FireEffect::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Charing);
	file.ReadSafe(CurrentProcessSlot);
	file.ReadSafe(ProcessSlot);
	file.ReadSafe(NextProcessSlot);
	file.ReadIt(Temperature);
	file.ReadIt(PreviousTemperature);
	file.ReadPtr((GameThing**)&BurningObject);
	file.ReadPtr((GameThing**)&Source);
	file.ReadPtr((GameThing**)&Player);
	file.ReadPtr((GameThing**)&FireReaction);
	file.ReadSafe(Flags);
	file.ReadPtr((GameThing**)&NextCaused);
	file.ReadPtr((GameThing**)&FirstCaused);
	if (file.ReadSafe(Firemen))
	{
		file.ReadSafe(CurrentProcessSlot);
		file.ReadSafe(NextProcessSlot);
	}
	return true;
}

// BW1W120 007310d0 BW1M119 01153c70
void FireEffect::ResolveLoad()
{
	CreateSprites();
}

// Offset of the translation within an LHMatrix, as a point.
#define PSYS_FIRE_MATRIX_POS_INDEX 9

// Objects smaller than this get fewer, bigger flames.
#define PSYS_FIRE_SMALL_OBJECT_SIZE 3.0f
#define PSYS_FIRE_MAX_FLAMES_SMALL  2
#define PSYS_FIRE_MAX_FLAMES_LARGE  7

// How much of the height of an object a flame covers.
#define PSYS_FIRE_FLAME_SCALE_TREE    0.2f
#define PSYS_FIRE_FLAME_SCALE_COMPLEX 0.3f
#define PSYS_FIRE_FLAME_SCALE_CITADEL 0.3f
#define PSYS_FIRE_FLAME_SCALE_SMALL   0.5f
#define PSYS_FIRE_FLAME_SCALE_LARGE   0.5f

// Trees are burnt on the inside of their surface.
#define PSYS_FIRE_TREE_SURFACE_SCALE 0.5f

// BW1W120 00732630 BW1M119 01151a40
bool Object::GetPSysFireFlameMatrix(LHMatrix* matrix)
{
	if (!Game3dObject)
	{
		return false;
	}
	*matrix = Game3dObject->matrix;
	return true;
}

// BW1W120 00732660 BW1M119 01151880
bool Object::GetPSysFireWorldFlamePos(const LHPoint& pos, int bone_index, LHPoint* world_pos)
{
	if (!Game3dObject)
	{
		*world_pos = pos;
		return false;
	}
	if (Game3dObject->IsComplex())
	{
		if (!Game3dObject->GetMesh())
		{
			return false;
		}
		LH3DComplexObject* complex = static_cast<LH3DComplexObject*>(static_cast<LH3DObject*>(Game3dObject));
		if (!complex->BoneMatrices)
		{
			return false;
		}
		const LHMatrix& bone = complex->BoneMatrices[bone_index];
		world_pos->x = bone.m[PSYS_FIRE_MATRIX_POS_INDEX];
		world_pos->y = bone.m[PSYS_FIRE_MATRIX_POS_INDEX + 1];
		world_pos->z = bone.m[PSYS_FIRE_MATRIX_POS_INDEX + 2];
		return true;
	}
	LHMATRIX_TRANSFORM_POINT(*world_pos, pos, Game3dObject->matrix);
	return true;
}

// BW1W120 00732770 BW1M119 01151590
bool Object::GetPSysFireLocalRndFlamePos(LHPoint* point, int* bone_index)
{
	if (!Game3dObject)
	{
		*bone_index = 0;
		return false;
	}
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (!mesh)
	{
		return false;
	}
	const LHMatrix* bones = NULL;
	LHMatrix        animated_bones;
	if (Game3dObject->IsAnimated())
	{
		LHMatrix identity;
		identity.SetIdentity();
		LH3DAnim::SetTransform(LH3DMesh::g_current_list_matrix, mesh, identity);
		bones = LH3DMesh::g_current_list_matrix;
	}
	else if (Game3dObject->IsComplex())
	{
		bones = static_cast<LH3DComplexObject*>(static_cast<LH3DObject*>(Game3dObject))->BoneMatrices;
		if (!bones)
		{
			return false;
		}
	}
	if (bones)
	{
		*bone_index = GRand::LocalRand(mesh->flags & LH3D_MESH_FLAGS_BONE_COUNT_MASK);
		animated_bones = bones[*bone_index];
		point->x = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX];
		point->y = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX + 1];
		point->z = animated_bones.m[PSYS_FIRE_MATRIX_POS_INDEX + 2];
		return true;
	}
	GJUtils::GetRandomLocalSurfacePos(mesh, point, NULL);
	if (IsAnyKindOfTree())
	{
		point->x *= PSYS_FIRE_TREE_SURFACE_SCALE;
		point->y *= PSYS_FIRE_TREE_SURFACE_SCALE;
		point->z *= PSYS_FIRE_TREE_SURFACE_SCALE;
	}
	return true;
}

// BW1W120 00732950 BW1M119 01151430
float Object::GetPSysFireLocalFlameScale()
{
	if (!Game3dObject)
	{
		return 0.0f;
	}
	float size = Get2DRadius();
	float height = GetHeight();
	if (size <= height)
	{
		size = height;
	}
	float scale;
	if (IsAnyKindOfTree())
	{
		scale = PSYS_FIRE_FLAME_SCALE_TREE;
	}
	else if (Game3dObject->IsComplex())
	{
		scale = PSYS_FIRE_FLAME_SCALE_COMPLEX;
	}
	else if (IsCitadelPart())
	{
		scale = PSYS_FIRE_FLAME_SCALE_CITADEL;
	}
	else if (size < PSYS_FIRE_SMALL_OBJECT_SIZE)
	{
		scale = PSYS_FIRE_FLAME_SCALE_SMALL;
	}
	else
	{
		scale = PSYS_FIRE_FLAME_SCALE_LARGE;
	}
	return GetHeight() * scale;
}

// BW1W120 00732a30 BW1M119 01151330
uint32_t Object::GetPSysFireMaxFlames()
{
	if (!Game3dObject)
	{
		return 0;
	}
	float size = Get2DRadius();
	float height = GetHeight();
	if (size <= height)
	{
		size = height;
	}
	if (IsAnyKindOfTree())
	{
		return PSYS_FIRE_MAX_FLAMES_SMALL;
	}
	return size < PSYS_FIRE_SMALL_OBJECT_SIZE ? PSYS_FIRE_MAX_FLAMES_SMALL : PSYS_FIRE_MAX_FLAMES_LARGE;
}
