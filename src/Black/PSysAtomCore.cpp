#include "GameTimeConstants.h"
#include "PSysAtomCore.h"
#include "PSysBaseModifiers.h"
#include "PSysFileData.h"
#include "PSysGlobal.h"
#include "PSysManager.h"
#include "PSysRenderParticle.h"
#include "PSysSound.h"
#include "Alignment.h"
#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "Global.h"
#include "Player.h"
#include "SoundMap.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>

// windows.h, pulled in by the game headers above, renames AtomCollection::AddAtom.
#undef AddAtom

uint32_t AtomCore::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_CORE;
}

char* AtomCore::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

uint32_t AtomCollection::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_COLLECTION;
}

char* AtomCollection::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

// Speed of sound in metres per second.
const float SOUND_SPEED_OF_SOUND = 347.0f;

#define PSYS_ALPHA_OPAQUE         0xff
#define PSYS_ALPHA_SCALE_DIVISOR  255
#define PSYS_ANIM_WRAP_FRAME_SPAN 2.0f

// Atoms without a parent atom are not moving.
static const LHPoint NoParentVelocity(0.0f, 0.0f, 0.0f);

// Walks up through the atoms the collection hangs from and collects the matrices of the ones that pass their
// transform on.
static void GetParentsMatrix(const AtomCollection* collection, LHMatrix* matrix)
{
	if (collection->InGlobalCoords)
	{
		return;
	}
	for (AtomCore* atom = collection->ParentAtom; atom != NULL;)
	{
		if (atom->Collection->TransmitsTransform)
		{
			LHMatrix local;
			atom->CompLocalMatrix(&local);
			matrix->PostMultiply(local);
		}
		atom = atom->Collection != NULL ? atom->Collection->ParentAtom : NULL;
	}
}

static void TransformPoint(const LHMatrix& matrix, LHPoint* pos)
{
	float x = pos->x;
	float y = pos->y;
	float z = pos->z;
	pos->x = x * matrix._11 + y * matrix._21 + z * matrix._31 + matrix._41;
	pos->y = x * matrix._12 + y * matrix._22 + z * matrix._32 + matrix._42;
	pos->z = x * matrix._13 + y * matrix._23 + z * matrix._33 + matrix._43;
}

// BW1W120 006737f0 BW1M119 01080a00
AtomCore* AtomCore::Create()
{
	AtomCore* core = NEW(46) AtomCore();
	core->RandomSeed = (uint8_t)PSysManager::PSysRand(0x100);
	return core;
}

// BW1W120 00673830 BW1M119 010807b0
AtomCore::AtomCore() : Previous(NULL), Next(NULL)
{
	BirthTime = -1.0f;
	RotationMatrix.SetIdentity();
	BaseScale = 1.0f;
	Scale = 1.0f;
	StretchHeight = 1.0f;
	LocalPos = LHPoint(0.0f, 0.0f, 0.0f);
	Colour = LH3DColor(0xffffffff);
	Specular = 0;
	Flags &= ~0x1f;
	PreviousFrameTime = 0.0f;
	FrameTime = 0.0f;
	AnimInfo.FrameRate = 1.0f;
	AnimInfo.FrameCount = 1;
	AnimInfo.Loop = false;
	AnimInfo.LoopAnim = false;
	GravityScale = 1.0f;
	Collection = NULL;
	Offset = NULL;
	Particle = NULL;
	RandomSeed = 0;
}

// BW1W120 006739f0 BW1M119 010941f0
AtomCore::~AtomCore()
{
	DeleteSubCollections();
	if (Particle != NULL)
	{
		delete Particle;
		Particle = NULL;
	}
	while (Sounds.First != NULL)
	{
		PSysSound* sound = Sounds.First;
		sound->Core = NULL;
		Sounds.RemoveFromList(sound);
	}
	while (ModifierData.First != NULL)
	{
		ModifierData.DeleteFromList(ModifierData.First);
	}
	if (Offset != NULL)
	{
		Offset->DecReference();
		Offset = NULL;
	}
}

// BW1W120 00673af0 BW1M119 013ed2e0
void AtomCore::SetDrawOffset(DrawOffset* offset)
{
	if (Offset != NULL)
	{
		Offset->DecReference();
	}
	Offset = offset;
	offset->AddReference();
}

// BW1W120 00673b20 BW1M119 01094520
void AtomCore::DeleteSubCollections()
{
	while (SubCollections.First != NULL)
	{
		SubCollections.DeleteFromList(SubCollections.First);
	}
}

// BW1W120 00673b70 BW1M119 0108aa60
void AtomCore::AddSubCollections(const GJArray<long>& groups)
{
	for (long index = 0; index < groups.GetSize(); index++)
	{
		AddSubCollection(groups.Entry(index));
	}
}

// BW1W120 00673bb0 BW1M119 013ed160
void AtomCore::AddSubCollection(long group)
{
	if (group != -1)
	{
		Collection->Manager->CreateCollection(group, this);
	}
}

// BW1W120 00673bd0 BW1M119 013ed0b0
void AtomCore::MoveToBaseGroup(long group)
{
	SetCollection(Collection->Manager->FindBaseCollection(group));
}

// BW1W120 00673c00 BW1M119 inlined
void AtomCore::SetCollection(AtomCollection* collection)
{
	if (Collection != NULL)
	{
		Collection->Atoms.RemoveFromList(this);
	}
	Collection = collection;
	if (collection != NULL)
	{
		collection->Atoms.InsertIntoList(this);
	}
}

// BW1W120 00673c70 BW1M119 013ed030
float AtomCore::GetRadius()
{
	if (Particle == NULL)
	{
		return 1.0f;
	}
	return Particle->GetRadius(Scale * BaseScale);
}

// BW1W120 00673ca0 BW1M119 013ecfc0
long AtomCore::GetIndexInCollection()
{
	long index = 0;
	for (AtomCore* atom = Collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		if (atom == this)
		{
			return index;
		}
		index++;
	}
	return 0;
}

// BW1W120 00673cc0 BW1M119 0103a160
float AtomCore::GetAtomAge() const
{
	PSysManager* manager = Collection->Manager;
	if (manager == NULL)
	{
		return 0.0f;
	}
	return manager->Age - BirthTime;
}

// BW1W120 00673ce0 BW1M119 01027290
void AtomCore::SetAtomAge(float age)
{
	PSysManager* manager = Collection->Manager;
	if (manager != NULL)
	{
		BirthTime = manager->Age - age;
	}
}

// BW1W120 00673d00 BW1M119 013ece30
void AtomCore::LocalToGlobal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->LocalToGlobal(pos);
	}
}

// BW1W120 00673d20 BW1M119 010899a0
void AtomCore::PostMultTransToTop(LHMatrix* matrix) const
{
	if (Collection == NULL)
	{
		return;
	}
	GetParentsMatrix(Collection, matrix);
}

// BW1W120 00673d40 BW1M119 0101bc90
void AtomCore::GlobalToLocal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->GlobalToLocal(pos);
	}
}

// BW1W120 00673d80 BW1M119 013ec870
void AtomCore::CalculateGlobalPos(LHPoint* pos) const
{
	*pos = LocalPos;
	LocalToGlobal(pos);
}

// BW1W120 00673db0 BW1M119 01054b70
void AtomCore::CompLocalMatrix(LHMatrix* matrix) const
{
	*matrix = RotationMatrix;
	float scale = Scale * BaseScale;
	float stretchedScale = scale * StretchHeight;
	matrix->_11 *= scale;
	matrix->_12 *= scale;
	matrix->_13 *= scale;
	matrix->_21 *= stretchedScale;
	matrix->_22 *= stretchedScale;
	matrix->_23 *= stretchedScale;
	matrix->_31 *= scale;
	matrix->_32 *= scale;
	matrix->_33 *= scale;
	matrix->_41 = LocalPos.x;
	matrix->_42 = LocalPos.y;
	matrix->_43 = LocalPos.z;
}

// BW1W120 00673e40 BW1M119 013ec560
void AtomCore::CalculateGlobalPos(LHMatrix* matrix) const
{
	CompLocalMatrix(matrix);
	PostMultTransToTop(matrix);
}

// BW1W120 00673e60 BW1M119 013ec4c0
void AtomCore::GetRandomSurfacePos(LHPoint* pos) const
{
	if (Particle != NULL)
	{
		LHMatrix matrix;
		CalculateGlobalPos(&matrix);
		Particle->GetRandomSurfacePos(matrix, pos);
	}
}

// BW1W120 00673ea0 BW1M119 01054540
void AtomCore::CalculateDrawPos(const CalculateDrawPosInfo* parent_info)
{
	DrawPosInfo = LastDrawPosInfo;
	if (parent_info != NULL)
	{
		LastDrawPosInfo = *parent_info;
		LHMatrix local;
		CompLocalMatrix(&local);
		LastDrawPosInfo.Transform.PreMultiply(local);
		LastDrawPosInfo.Scale *= Scale * BaseScale;
	}
	else
	{
		CompLocalMatrix(&LastDrawPosInfo.Transform);
		LastDrawPosInfo.Scale = Scale * BaseScale;
	}
	const CalculateDrawPosInfo* childInfo = Collection->TransmitsTransform ? &LastDrawPosInfo : parent_info;
	LastDrawPosInfo.Alpha = Colour.a;
	if (Collection->Alpha != PSYS_ALPHA_OPAQUE)
	{
		LastDrawPosInfo.Alpha = LastDrawPosInfo.Alpha * Collection->Alpha / PSYS_ALPHA_SCALE_DIVISOR;
	}
	for (AtomCollection* sub = SubCollections.First; sub != NULL; sub = sub->Next)
	{
		sub->CalculateDrawPos(childInfo);
	}

	if (DrawPosState == DRAW_POS_STATE_FIRST_UPDATE)
	{
		DrawPosState = DRAW_POS_STATE_READY;
	}
	else if (DrawPosState == DRAW_POS_STATE_NEW)
	{
		DrawPosInfo = LastDrawPosInfo;
		DrawPosState = DRAW_POS_STATE_FIRST_UPDATE;
	}

	PreviousFrameTime = FrameTime;
	if (PSysGlobal::AnimateAtoms && AnimInfo.Loop == true)
	{
		float frameCount = (float)AnimInfo.FrameCount;
		float wrapSpan = frameCount * PSYS_ANIM_WRAP_FRAME_SPAN;
		FrameTime = PSysManager::TimeStep * AnimInfo.FrameRate + PreviousFrameTime;
		if (AnimInfo.FrameRate > 0.0f)
		{
			while (FrameTime > wrapSpan && PreviousFrameTime > wrapSpan)
			{
				FrameTime -= frameCount;
				PreviousFrameTime -= frameCount;
			}
		}
		else
		{
			while (FrameTime < 0.0f || PreviousFrameTime < 0.0f)
			{
				FrameTime += wrapSpan;
				PreviousFrameTime += wrapSpan;
			}
		}
	}
	if (PSysGlobal::UpdateParticles && Particle != NULL)
	{
		Particle->GameUpdate(this);
	}
}

// BW1W120 006740e0 BW1M119 013ec210
long AtomCore::GetFrame() const
{
	return (long)fmodf(FrameTime, (float)AnimInfo.FrameCount);
}

// BW1W120 00674100 BW1M119 0101d050
void AtomCore::SetFrame(long frame)
{
	PreviousFrameTime = (float)frame;
	FrameTime = (float)frame;
}

// BW1W120 00674120 BW1M119 013ebdb0
void AtomCore::SetRotationMatrix(const LHMatrix& matrix)
{
	RotationMatrix = matrix;
	RotationMatrix._41 = 0.0f;
	RotationMatrix._42 = 0.0f;
	RotationMatrix._43 = 0.0f;
}

// BW1W120 00674150 BW1M119 013ebc30
void AtomCore::SetMatrix(const LHMatrix& matrix)
{
	LocalPos = LHPoint(matrix._41, matrix._42, matrix._43);
	float length = sqrtf(matrix._21 * matrix._21 + matrix._22 * matrix._22 + matrix._23 * matrix._23);
	Scale = length;
	RotationMatrix = matrix;
	float inverseLength = 1.0f / length;
	for (long index = 0; index < 9; index++)
	{
		RotationMatrix.m[index] *= inverseLength;
	}
	RotationMatrix._41 = 0.0f;
	RotationMatrix._42 = 0.0f;
	RotationMatrix._43 = 0.0f;
}

// BW1W120 00674200 BW1M119 013eb940
void AtomCore::SetAngleXYZ(float angle_x, float angle_y, float angle_z)
{
	RotationMatrix.SetRotationX(angle_x);
	RotationMatrix.PostRotateY(angle_y);
	RotationMatrix.PostRotateZ(angle_z);
}

// BW1W120 00674360 BW1M119 013eb870
void AtomCore::SetAngleY(float angle)
{
	RotationMatrix.SetRotationY(angle);
}

// BW1W120 006743a0 BW1M119 013eb7a0
void AtomCore::SetAngleZ(float angle)
{
	RotationMatrix.SetIdentity();
	RotationMatrix.m[0] = RotationMatrix.m[4] = cosf(angle);
	RotationMatrix.m[3] = sinf(angle);
	RotationMatrix.m[1] = -RotationMatrix.m[3];
}

// BW1W120 006743e0 BW1M119 013eb6f0
void AtomCore::RandomiseOrientation()
{
	float angleX = PSysManager::PSysFloatRand(TWO_PI);
	float angleY = PSysManager::PSysFloatRand(TWO_PI);
	float angleZ = PSysManager::PSysFloatRand(TWO_PI);
	SetAngleXYZ(angleX, angleY, angleZ);
}

// BW1W120 00674420 BW1M119 013eb640
void AtomCore::GetLastGlobalMovement(LHPoint* movement) const
{
	if (DrawPosState == DRAW_POS_STATE_READY)
	{
		*movement = LHPoint(LastDrawPosInfo.Transform._41 - DrawPosInfo.Transform._41,
		                    LastDrawPosInfo.Transform._42 - DrawPosInfo.Transform._42,
		                    LastDrawPosInfo.Transform._43 - DrawPosInfo.Transform._43);
	}
	else
	{
		*movement = NoParentVelocity;
	}
}

// BW1W120 00674500 BW1M119 013eb270
void AtomCore::StopSound(PSysSound* sound)
{
	sound->Core = NULL;
	Sounds.RemoveFromList(sound);
}

// BW1W120 00674550 BW1M119 013eb210
PSysSound* AtomCore::GetSoundOfAction(long action)
{
	for (PSysSound* sound = Sounds.First; sound != NULL; sound = sound->Next)
	{
		if (sound->Action == action)
		{
			return sound;
		}
	}
	return NULL;
}

// BW1W120 00674570 BW1M119 013eb150
bool AtomCore::HasActiveSoundOfAction(long action)
{
	for (PSysSound* sound = Sounds.First; sound != NULL; sound = sound->Next)
	{
		if (sound->Action == action && sound->IsPlaying())
		{
			return true;
		}
	}
	return false;
}

// BW1W120 006745d0 BW1M119 0109f6c0
void AtomCore::StartSound(const PSysSoundAction& action)
{
	if (action.Action == PSYS_SOUND_ACTION_NONE)
	{
		return;
	}
	PSysSoundAction request = action;
	LHPoint         pos;
	CalculateGlobalPos(&pos);
	if (action.Flag5)
	{
		pos.y = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
	}
	if (action.UseSurface)
	{
		request.field_0x4 = GSoundMap::GetSurfaceType(MapCoords(pos));
	}
	GPlayer* player = Collection->Manager->GetPlayer();
	if (player != NULL)
	{
		switch (GAlignment::GetDiscreteAlignmentValue(player->GetAlignmentValue()))
		{
		case ALIGNMENT_DEVILISH:
		case ALIGNMENT_EVIL:
			request.field_0xc = 1;
			break;
		case ALIGNMENT_BAD:
		case ALIGNMENT_NEUTRAL:
		case ALIGNMENT_NICE:
			request.field_0xc = 2;
			break;
		case ALIGNMENT_GOOD:
		case ALIGNMENT_ANGELIC:
			request.field_0xc = 3;
			break;
		}
	}
	PSysSound* sound = NEW(522) PSysSound(this, request);
	if (sound == NULL)
	{
		return;
	}
	Sounds.InsertIntoList(sound);
	if (!DrawPosState)
	{
		LastDrawPosInfo.Transform._41 = pos.x;
		LastDrawPosInfo.Transform._42 = pos.y;
		LastDrawPosInfo.Transform._43 = pos.z;
	}
	float distance = GGame::g_game->GetCamera()->GetDistance(pos);
	if (!request.Flag1)
	{
		long key[SOUND_KEY_LENGTH];
		key[0] = request.Level;
		key[1] = request.field_0xc;
		key[2] = 1;
		key[3] = request.field_0x4;
		key[4] = request.Action;
		GGlobal::Global.audio->SamplePlayAnimEffect(sound, distance, key, 0,
		                                            GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), 1, 0.0f,
		                                            0.0f);
	}
	else
	{
		sound->SoundDelay = distance / SOUND_SPEED_OF_SOUND;
	}
}

// BW1W120 006747e0 BW1M119 013eb080
void AtomCore::StopAllSounds()
{
	while (Sounds.First != NULL)
	{
		StopSound(Sounds.First);
	}
}

// BW1W120 00674830 BW1M119 013eaf30
AtomCollection::AtomCollection() : Previous(NULL), Next(NULL)
{
	Init();
}

// BW1W120 006748b0 BW1M119 0109b230
AtomCollection::AtomCollection(AtomCore* parent_atom, PSysManager* manager, long group) : Previous(NULL), Next(NULL)
{
	Init();
	Group = group;
	Manager = manager;
	BirthTime = manager->Age;
	TransmitsTransform = manager->FileData->GetTransformHierarchy(group);
	if (parent_atom != NULL)
	{
		SetParentAtom(parent_atom);
	}
	AddModifiersOfGroup(group);
}

// BW1W120 00674970 BW1M119 inlined
void AtomCollection::Init()
{
	Flags |= 7;
	ParentAtom = NULL;
	Group = -1;
	Manager = NULL;
	Alpha = PSYS_ALPHA_OPAQUE;
	ParticleChain = NULL;
	BirthTime = 0.0f;
	TransmitsTransform = false;
}

// BW1W120 006749a0 BW1M119 013eac80
AtomCollection::~AtomCollection()
{
	RemoveAllModifiers();
	while (Atoms.First != NULL)
	{
		DeleteFromAtomList(Atoms.First);
	}
	delete ParticleChain;
	while (ModifierData.First != NULL)
	{
		ModifierData.DeleteFromList(ModifierData.First);
	}
}

// BW1W120 00674ab0 BW1M119 inlined
void AtomCollection::AddModifiersOfGroup(long group)
{
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Manager->FileData->Groups[group].Modifiers.GetStart();
	     node != NULL; node = node->next.Get())
	{
		AddModifier(node->payload);
	}
}

// BW1W120 00674af0 BW1M119 0108c6c0
const LHPoint* AtomCollection::GetCurrentParentPos()
{
	if (ParentAtom == NULL)
	{
		return Manager->GetOrigin();
	}
	return &ParentAtom->LocalPos;
}

// BW1W120 00674b10 BW1M119 013eaa50
void AtomCollection::GetCurrentParentPosInLocals(LHPoint* pos)
{
	if (ParentAtom == NULL)
	{
		*pos = *Manager->GetOrigin();
		GlobalToLocal(pos);
		return;
	}
	*pos = ParentAtom->LocalPos;
	ParentAtom->LocalToGlobal(pos);
	GlobalToLocal(pos);
}

// BW1W120 00674bb0 BW1M119 0108c7a0
const LHPoint* AtomCollection::GetCurrentParentVel()
{
	if (ParentAtom == NULL)
	{
		return &NoParentVelocity;
	}
	return &ParentAtom->Velocity;
}

// BW1W120 00674bd0 BW1M119 inlined
void AtomCollection::AddAtom(AtomCore* core)
{
	Atoms.InsertIntoList(core);
	Manager->field_0x14++;
}

// BW1W120 00674c00 BW1M119 01014d10
void AtomCollection::DeleteFromAtomList(AtomCore* core)
{
	Atoms.RemoveFromList(core);
	delete core;
	Manager->field_0x14--;
}

// BW1W120 00674c60 BW1M119 01075e70
void AtomCollection::CommonInitNewAtom(AtomCore* core)
{
	if (core == NULL)
	{
		return;
	}
	core->Collection = this;
	AddAtom(core);
	core->Velocity = LHPoint(0.0f, 0.0f, 0.0f);
	core->SetAtomAge(0.0f);
	core->InUse = true;
	if (ParentAtom == NULL)
	{
		core->LocalPos = *Manager->GetOrigin();
	}
	else if (ParentAtom->Collection->TransmitsTransform)
	{
		core->LocalPos = LHPoint(0.0f, 0.0f, 0.0f);
	}
	else
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		ParentAtom->PostMultTransToTop(&matrix);
		core->LocalPos = LHPoint(matrix._41, matrix._42, matrix._43);
	}
}

// BW1W120 00674dd0 BW1M119 010814e0
void AtomCollection::InitNewAtom(AtomCore* core, const GJArray<long>& groups)
{
	CommonInitNewAtom(core);
	core->AddSubCollections(groups);
}

// BW1W120 00674e50 BW1M119 01065520
bool AtomCollection::IsThereAModifierOfType(long flags)
{
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Flags & flags)
		{
			return true;
		}
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->IsThereAModifierOfType(flags))
			{
				return true;
			}
		}
	}
	return false;
}

// BW1W120 00674eb0 BW1M119 013ea3c0
void AtomCollection::InitNewAtom(AtomCore* core, long group)
{
	CommonInitNewAtom(core);
	core->AddSubCollection(group);
}

// BW1W120 00674ed0 BW1M119 01079960
float AtomCollection::GetAge()
{
	if (Manager == NULL)
	{
		return 0.0f;
	}
	return Manager->Age - BirthTime;
}

// BW1W120 00674ef0 BW1M119 inlined
void AtomCollection::AddModifier(const AtomCollectionModifier* modifier)
{
	Modifiers.Add(modifier);
	modifier->AddReference(this);
}

// BW1W120 00674f80 BW1M119 013e9a90
void AtomCollection::RecursiveMoveAllGlobalAtomsBy(const LHPoint& offset)
{
	if (!InGlobalCoords)
	{
		return;
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->LocalPos = LHPoint(offset.x + atom->LocalPos.x, atom->LocalPos.y + offset.y, atom->LocalPos.z + offset.z);
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			sub->RecursiveMoveAllGlobalAtomsBy(offset);
		}
	}
}

// BW1W120 00675010 BW1M119 inlined
void AtomCollection::RemoveAllModifiers()
{
	while (Modifiers.GetStart() != NULL)
	{
		const AtomCollectionModifier* modifier = Modifiers.GetStart()->payload;
		Modifiers.Remove(modifier);
		modifier->DeleteReference(this);
	}
}

// BW1W120 006750e0 BW1M119 01054130
void AtomCollection::ApplyModifiers()
{
	LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart();
	while (node != NULL)
	{
		const AtomCollectionModifier*                modifier = node->payload;
		LHLinkedNode<const AtomCollectionModifier*>* next = node->next.Get();
		unsigned long                                closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
		if (!modifier->ApplyToCollection(this) || (modifier->RemoveOnCloseDown && Manager->IsInState(closeDown)))
		{
			modifier->DeleteReference(this);
			Modifiers.Remove(modifier, true);
		}
		node = next;
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			sub->ApplyModifiers();
		}
	}
}

// BW1W120 006751a0 BW1M119 010544a0
void AtomCollection::CalculateDrawPos(const CalculateDrawPosInfo* parent_info)
{
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->CalculateDrawPos(parent_info);
	}
}

// BW1W120 006751d0 BW1M119 013e8b70
void AtomCollection::LocalToGlobal(LHPoint* pos) const
{
	if (InGlobalCoords || ParentAtom == NULL)
	{
		return;
	}
	LHMatrix matrix;
	matrix.SetIdentity();
	GetParentsMatrix(this, &matrix);
	TransformPoint(matrix, pos);
}

// BW1W120 00675410 BW1M119 0101bd00
void AtomCollection::GlobalToLocal(LHPoint* pos) const
{
	if (InGlobalCoords || ParentAtom == NULL)
	{
		return;
	}
	bool     any = false;
	LHMatrix matrix;
	for (AtomCore* atom = ParentAtom; atom != NULL;)
	{
		if (atom->Collection->TransmitsTransform)
		{
			LHMatrix local;
			LHMatrix inverse;
			atom->CompLocalMatrix(&local);
			inverse.SetInverse(local);
			if (!any)
			{
				matrix.SetIdentity();
				any = true;
			}
			matrix.PreMultiply(inverse);
		}
		atom = atom->Collection != NULL ? atom->Collection->ParentAtom : NULL;
	}
	if (any)
	{
		TransformPoint(matrix, pos);
	}
}
