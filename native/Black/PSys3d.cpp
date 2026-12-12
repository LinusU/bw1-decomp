// Native implementations of the particle file data, the spell targets and the event conditions.
#include <Black/Game.h>      /* For GGame */
#include <Black/Landscape.h> /* For GLandscape */
#include <Black/ParticleCreator.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysBaseModifiers.h>
#include <Black/PSysEvents.h>
#include <Black/PSysFileData.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysManager.h>
#include <Black/Rand.h>
#include <Black/Spell.h>
#include <Black/SpellEventInfo.h>

#define PSYS_FILE_DATA_MAX_GROUPS 25

// BW1W120 00d4e0c8
PSysFileData* PSysFileData::List = NULL;
// BW1W120 00d4e0cc
long PSysFileData::ListCount = 0;

// BW1W120 00672310 BW1M119 013e6620
PSysFileData::PSysFileData() : PersistentOwner(NULL)
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		Groups[group].TransformHierarchy = 0;
		Groups[group].InitiallyCreated = false;
	}
	Previous = NULL;
	Next = List;
	if (List != NULL)
	{
		List->Previous = this;
	}
	List = this;
	ListCount++;
	ParticleType = PARTICLE_TYPE_NONE;
	DeleteOnCloseDown = true;
	MaxSpellAge = -1.0f;
}

// BW1W120 006724b0 BW1M119 013e63a0
PSysFileData::~PSysFileData()
{
	Clear();
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		List = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	ListCount--;
}

// BW1W120 00672620 BW1M119 013e5f70
void PSysFileData::OnLoaded()
{
	for (LHLinkedNode<Persistent*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
	{
		Persistent* object = node->payload;
		if (AtomCollectionModifier* modifier = dynamic_cast<AtomCollectionModifier*>(object))
		{
			Groups[modifier->Group].Modifiers.Add(modifier);
		}
		else if (FloatProvider* provider = dynamic_cast<FloatProvider*>(object))
		{
			FloatProviders.Add(provider);
		}
		else if (ParticleCreator* creator = dynamic_cast<ParticleCreator*>(object))
		{
			ParticleCreators.Add(creator);
		}
		else if (TEventCondition* condition = dynamic_cast<TEventCondition*>(object))
		{
			EventConditions.Add(condition);
		}
	}
}

// BW1W120 00672860 BW1M119 013e5c70
void PSysFileData::Clear()
{
	for (long group = 0; group < PSYS_FILE_DATA_MAX_GROUPS; group++)
	{
		Groups[group].Modifiers.RemoveAll();
	}
	ParticleCreators.RemoveAll();
	FloatProviders.RemoveAll();
	EventConditions.RemoveAll();
}

// BW1W120 00672750 BW1M119 013e5eb0
void PSysFileData::PreLoadData()
{
	for (LHLinkedNode<ParticleCreator*>* node = ParticleCreators.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->PreLoadData();
	}
}

// BW1W120 006725a0 BW1M119 013e62d0
bool PSysFileData::GetInitiallyCreated(unsigned long group)
{
	return Groups[group].InitiallyCreated;
}

// BW1W120 006725b0 BW1M119 013e6280
void PSysFileData::SetInitiallyCreated(unsigned long group, bool initially_created)
{
	Groups[group].InitiallyCreated = initially_created;
}

// BW1W120 006725d0 BW1M119 013e6220
bool PSysFileData::GetTransformHierarchy(unsigned long group)
{
	return Groups[group].TransformHierarchy == PSYS_FILE_DATA_TRANSFORM_HIERARCHY;
}

// BW1W120 006725f0 BW1M119 013e61c0
void PSysFileData::SetTransformHierarchy(unsigned long group, bool transform_hierarchy)
{
	Groups[group].TransformHierarchy = transform_hierarchy ? PSYS_FILE_DATA_TRANSFORM_HIERARCHY : 0;
}

// BW1W120 00670b10 BW1M119 0107f5e0
bool TEventCondition::TestConditionOnAtom(AtomCore* core)
{
	if (ConditionAlwaysTrueForCollection())
	{
		return ConditionTrueForAtom(core) != InvertResponse;
	}
	return ConditionTrueForCollection(core->Collection) != InvertResponse;
}

static void ConvertTargetObjectToPoint(GameThingWithPos* object, LHPoint* point)
{
	if (object != NULL)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, *point);
	}
}

// BW1W120 00670c30 BW1M119 013e7d30
void SpellTargets::AddTarget(GameThing* target)
{
	GTPointer<GameThing> pointer;
	pointer.GameTurnValidated = GGame::g_game->GetGameTurn();
	pointer.Pointer = target;
	Objects.PushBack(pointer);
}

// BW1W120 00670cf0 BW1M119 013e7cd0
void SpellTargets::AddTarget(const LHPoint& point)
{
	Points.PushBack(point);
}

// BW1W120 00670db0 BW1M119 013e7ae0
void SpellTargets::Update()
{
	long index = 0;
	while (index < Objects.GetSize())
	{
		GTPointer<GameThing>& target = Objects[index];
		if (target.Pointer == NULL || target.Pointer->IsAvailable() == 1)
		{
			target.GameTurnValidated = GGame::g_game->GetGameTurn();
			index++;
		}
		else
		{
			Objects.RemoveAt(index);
		}
	}
}

// BW1W120 00670e30 BW1M119 013e7b60
void SpellTargets::GetNext(LHPoint* point)
{
	long size = GetSize();
	if (size == 0)
	{
		*point = LHPoint(0.0f, 0.0f, 0.0f);
		return;
	}
	CurrentTarget = (CurrentTarget + 1) % size;
	if (CurrentTarget < Points.GetSize())
	{
		*point = Points[CurrentTarget];
		return;
	}
	GameThing* object = Objects[CurrentTarget - Points.GetSize()].Pointer;
	ConvertTargetObjectToPoint(dynamic_cast<GameThingWithPos*>(object), point);
}

// BW1W120 00670f00 BW1M119 013e7a20
void SpellTargets::TakeTarget(LHPoint* point)
{
	if (GetSize() == 0)
	{
		*point = LHPoint(0.0f, 0.0f, 0.0f);
		return;
	}
	if (Points.GetSize() > 0)
	{
		*point = Points[Points.GetSize() - 1];
		Points.Size--;
		return;
	}
	if (Objects.GetSize() > 0)
	{
		GameThing* object = Objects[Objects.GetSize() - 1].Pointer;
		Objects.Size--;
		ConvertTargetObjectToPoint(dynamic_cast<GameThingWithPos*>(object), point);
	}
}

// BW1W120 00671030 BW1M119 013e7960
GameThingWithPos* SpellTargets::TakeTargetObject()
{
	GameThing* object = NULL;
	if (Objects.GetSize() > 0)
	{
		object = Objects[Objects.GetSize() - 1].Pointer;
		Objects.Size--;
	}
	return dynamic_cast<GameThingWithPos*>(object);
}

// BW1W120 00671080 BW1M119 013e7800
GameThingWithPos* SpellTargets::GetTargetObject()
{
	GameThing* object = NULL;
	if (Objects.GetSize() > 0)
	{
		object = Objects[Objects.GetSize() - 1].Pointer;
	}
	return dynamic_cast<GameThingWithPos*>(object);
}

// BW1W120 006710b0 BW1M119 013e7780
long SpellTargets::GetSize()
{
	return Objects.GetSize() + Points.GetSize();
}

// BW1W120 006710d0 BW1M119 013e7620
long SpellTargets::GetNumPoints()
{
	return Points.GetSize();
}

#define PSYS_FLOAT_RAND_RANGE            0xffff
#define PSYS_FLOAT_RAND_SCALE            (1.0f / 65535.0f)
#define PSYS_CAMERA_FORWARD_MIN_LENGTH_2 0.0001f
#define PSYS_MILLISECONDS_TO_SECONDS     0.001f
#define PSYS_MANAGER_ALIVE               1
#define PSYS_MANAGER_FINISHED            5
#define PSYS_MAX_GROUPS                  PSYS_FILE_DATA_MAX_GROUPS
#define PSYS_RAND_R3_RANGE               2.0f

static long IdleRand(long range)
{
	return 0;
}

static float IdleFloatRand(float range)
{
	return 0.0f;
}

// BW1W120 00d4e0bc
long (*PSysManager::RandFunction)(long range) = IdleRand;
// BW1W120 00d4e0c0
float (*PSysManager::FloatRandFunction)(float range) = IdleFloatRand;
// BW1W120 00d4e0ec
float PSysManager::TimeStep = 0.0f;
// BW1W120 00d4e0f0
float PSysManager::OneOverTimeStep = 0.0f;

// BW1W120 00672af0 BW1M119 01022fe0
long PSysManager::Rand(long range)
{
	return GAME_RAND(0, range);
}

// BW1W120 00672ab0 BW1M119 0102d3a0
float PSysManager::FloatRand(float range)
{
	return GAME_RAND(0, PSYS_FLOAT_RAND_RANGE) * PSYS_FLOAT_RAND_SCALE * range;
}

// BW1W120 00672b40 BW1M119 013e5820
long PSysManager::LocalRand(long range)
{
	return GRand::LocalRand(range);
}

// BW1W120 00672b10 BW1M119 013e5870
float PSysManager::LocalFloatRand(float range)
{
	return GRand::LocalRand(PSYS_FLOAT_RAND_RANGE) * PSYS_FLOAT_RAND_SCALE * range;
}

// BW1W120 006729e0 BW1M119 01022f80
long PSysManager::PSysRand(long range)
{
	return RandFunction(range);
}

// BW1W120 006729b0 BW1M119 0102d340
float PSysManager::PSysFloatRand(float range)
{
	return FloatRandFunction(range);
}

// BW1W120 006729c0 BW1M119 013e5b20
float PSysManager::PSysFloatRand(float min, float max)
{
	return FloatRandFunction(max - min) + min;
}

// BW1W120 006729f0 BW1M119 0101d3f0
void PSysManager::PSysRandR3(LHPoint* point)
{
	do
	{
		point->x = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
		point->y = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
		point->z = PSysFloatRand(PSYS_RAND_R3_RANGE) - 1.0f;
	} while (point->x * point->x + point->y * point->y + point->z * point->z > 1.0f);
}

// BW1W120 00672c10 BW1M119 013e5670
PSysManager::PSysManager()
	: field_0x14(0), Player(NULL), Origin(0.0f, 0.0f, 0.0f), Alpha(0xff), Age(0.0f), State(0),
	  field_0x78(0.0f, 0.0f, 0.0f), InitialVelocity(0.0f, 0.0f, 0.0f), InitialDirection(0.0f, 0.0f, 0.0f),
	  InitialSpeed(0.0f), Magnitude(0.0f), CloseDownAge(0.0f), OwnerSpell(NULL), UseGameRand(true), field_0xad(true),
	  UseZSorter(false), field_0xaf(0), DrawInterpolation(0.0f), FileData(NULL)
{
}

// BW1W120 00672ce0 BW1M119 01008520
PSysManager::PSysManager(const PSysFileData& file_data)
	: field_0x14(0), Player(NULL), Origin(0.0f, 0.0f, 0.0f), Alpha(0xff), Age(0.0f), State(0),
	  field_0x78(0.0f, 0.0f, 0.0f), InitialVelocity(0.0f, 0.0f, 0.0f), InitialDirection(0.0f, 0.0f, 0.0f),
	  InitialSpeed(0.0f), Magnitude(0.0f), CloseDownAge(0.0f), OwnerSpell(NULL), UseGameRand(true), field_0xad(true),
	  UseZSorter(false), field_0xaf(0), DrawInterpolation(0.0f), FileData(const_cast<PSysFileData*>(&file_data))
{
}

// BW1W120 00672cb0 BW1M119 013e5410
PSysManager::~PSysManager()
{
	Collections.DeleteAll();
}

// BW1W120 00672e00 BW1M119 01029830
const LHPoint* PSysManager::GetOrigin() const
{
	return &Origin;
}

// BW1W120 00672e10 BW1M119 01074a40
void PSysManager::SetOrigin(const LHPoint& origin)
{
	Origin = origin;
}

// BW1W120 00672e30 BW1M119 013e5200
void PSysManager::SetOriginAndMoveAllAtoms(const LHPoint& origin)
{
	if (origin.x == Origin.x && origin.y == Origin.y && origin.z == Origin.z)
	{
		return;
	}
	LHPoint offset(origin.x - Origin.x, origin.y - Origin.y, origin.z - Origin.z);
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->RecursiveMoveAllGlobalAtomsBy(offset);
	}
	Origin = origin;
}

// BW1W120 00672ec0 BW1M119 0109d500
void PSysManager::SetInitialVelocity(const LHPoint& velocity)
{
	InitialVelocity = velocity;
	InitialDirection = velocity;
	InitialSpeed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
	if (InitialSpeed > PSYS_CAMERA_FORWARD_MIN_LENGTH_2)
	{
		InitialDirection *= 1.0f / InitialSpeed;
	}
	else
	{
		InitialDirection = LHPoint(1.0f, 0.0f, 0.0f);
		InitialSpeed = 0.0f;
	}
}

// BW1W120 00672ff0 BW1M119 010a2890
void PSysManager::SetState(const unsigned long& state)
{
	if (state == PSYS_MANAGER_STATE_CLOSE_DOWN && !IsInState(state))
	{
		CloseDownAge = Age;
		if (OwnerSpell != NULL && static_cast<Spell*>(OwnerSpell)->field_0x3c[1] == 0)
		{
			static_cast<Spell*>(OwnerSpell)->CloseDown();
		}
	}
	State |= state;
}

// BW1W120 00673050 BW1M119 01070800
bool PSysManager::IsInState(const unsigned long& state) const
{
	return (State & state) != 0;
}

// BW1W120 00673110 BW1M119 0109b110
AtomCollection* PSysManager::CreateCollection(long group, AtomCore* parent_atom)
{
	if (group == -1)
	{
		return NULL;
	}
	AtomCollection* collection = new (__FILE__, 0) AtomCollection(parent_atom, this, group);
	if (parent_atom == NULL && collection != NULL)
	{
		Collections.Add(collection);
	}
	return collection;
}

// BW1W120 00673180 BW1M119 013e4df0
AtomCollection* PSysManager::FindBaseCollection(long group)
{
	for (LHLinkedNode<AtomCollection*>* node = Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Group == group)
		{
			return node->payload;
		}
	}
	return NULL;
}

// BW1W120 006731b0 BW1M119 013e4d10
AtomCore* PSysManager::CreateAtomInBaseGroup(long group, long next_group)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_group);
	return core;
}

// BW1W120 006731f0 BW1M119 013e4c30
AtomCore* PSysManager::CreateAtomInBaseGroup(long group, const GJArray<long>& next_groups)
{
	AtomCollection* collection = FindBaseCollection(group);
	if (collection == NULL)
	{
		return NULL;
	}
	AtomCore* core = AtomCore::Create();
	collection->InitNewAtom(core, next_groups);
	return core;
}

// BW1W120 00673070 BW1M119 0109d650
void PSysManager::Start()
{
	Age = 0.0f;
	for (long group = 0; group < PSYS_MAX_GROUPS; group++)
	{
		if (FileData->Groups[group].InitiallyCreated)
		{
			CreateCollection(group, NULL);
		}
	}
	SpellEventInfo info(SPELL_EVENT_TYPE_START, Origin);
	SpellEvent(info);
}

// BW1W120 006734c0 BW1M119 013e4b20
bool32_t PSysManager::SpellEvent(const SpellEventInfo& info) const
{
	if (OwnerSpell != NULL && PSysGlobal::SendSpellEvents)
	{
		static_cast<Spell*>(OwnerSpell)->SpellEvent(info);
		return true;
	}
	return PSysGlobal::SpellEventMode != 1;
}

// BW1W120 00673540 BW1M119 0101bb40
bool PSysManager::NetUnsafeIsMyInterfaceCasting()
{
	if (OwnerSpell == NULL)
	{
		return true;
	}
	return static_cast<Spell*>(OwnerSpell)->NetUnsafeIsMyInterfaceCasting() == 1;
}

// BW1W120 00673580 BW1M119 013e4190
bool PSysManager::IsHumanPlayerCasting()
{
	if (OwnerSpell == NULL)
	{
		return false;
	}
	return static_cast<Spell*>(OwnerSpell)->IsHumanPlayerCasting() == 1;
}

// BW1W120 00673600 BW1M119 0101bae0
void PSysManager::GetCurrentGesturePosn(LHPoint* pos)
{
	*pos = ProcessInfo.GesturePosition;
}

// BW1W120 00673640 BW1M119 013e3f00
float PSysManager::GetCurrentGestureAngularVel()
{
	return ProcessInfo.GestureAngularVelocity;
}

static bool IsThereAModifierOfType(PSysManager* manager, long flags)
{
	for (LHLinkedNode<AtomCollection*>* node = manager->Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsThereAModifierOfType(flags))
		{
			return true;
		}
	}
	return false;
}

#define PSYS_MODIFIER_CREATES_ATOMS    4
#define PSYS_MODIFIER_CREATES_OR_EMITS 6

static bool IsFinished(PSysManager* manager)
{
	if (manager->field_0x14 == 0)
	{
		unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
		if (manager->IsInState(closeDown) && !IsThereAModifierOfType(manager, PSYS_MODIFIER_CREATES_ATOMS))
		{
			return true;
		}
		if (!IsThereAModifierOfType(manager, PSYS_MODIFIER_CREATES_OR_EMITS))
		{
			return true;
		}
	}
	float maxAge = manager->FileData->MaxSpellAge;
	return maxAge > 0.0f && maxAge < manager->Age;
}

static uint32_t UpdateOnce(PSysManager* manager, const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (manager->UseGameRand)
	{
		PSysManager::FloatRandFunction = PSysManager::FloatRand;
		PSysManager::RandFunction = PSysManager::Rand;
	}
	else
	{
		PSysManager::FloatRandFunction = PSysManager::LocalFloatRand;
		PSysManager::RandFunction = PSysManager::LocalRand;
	}
	manager->ProcessInfo = info;
	LHPoint& forward = manager->ProcessInfo.CameraForwardUnitVector;
	forward.y = 0.0f;
	if (forward.x * forward.x + forward.y * forward.y + forward.z * forward.z < PSYS_CAMERA_FORWARD_MIN_LENGTH_2)
	{
		forward.x = 1.0f;
	}
	if (info.Active)
	{
		manager->State |= PSYS_MANAGER_STATE_ENABLED;
	}
	else
	{
		manager->State &= ~PSYS_MANAGER_STATE_ENABLED;
	}
	manager->Targets.Update();
	PSysManager::TimeStep = (float)milliseconds * PSYS_MILLISECONDS_TO_SECONDS;
	PSysManager::OneOverTimeStep = 1.0f / PSysManager::TimeStep;
	for (LHLinkedNode<FloatProvider*>* node = manager->FileData->FloatProviders.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		node->payload->UpdateParams(manager);
	}
	for (LHLinkedNode<AtomCollection*>* node = manager->Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->ApplyModifiers();
	}
	for (LHLinkedNode<AtomCollection*>* node = manager->Collections.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->CalculateDrawPos(NULL);
	}
	manager->field_0x78 = manager->ProcessInfo.GesturePosition;
	manager->Age += PSysManager::TimeStep;
	uint32_t result = IsFinished(manager) ? PSYS_MANAGER_FINISHED : PSYS_MANAGER_ALIVE;
	PSysManager::FloatRandFunction = IdleFloatRand;
	PSysManager::RandFunction = IdleRand;
	return result;
}

// BW1W120 00673300 BW1M119 01058e80
uint32_t PSysManager::DoOneUpdate(const PSysProcessInfo& info, unsigned long milliseconds)
{
	if (field_0xad)
	{
		UpdateOnce(this, info, milliseconds);
		field_0xad = false;
	}
	return UpdateOnce(this, info, milliseconds);
}
