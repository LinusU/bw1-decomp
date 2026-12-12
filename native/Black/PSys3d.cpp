// Native implementations of the particle file data, the spell targets and the event conditions.
#include <Black/Game.h>      /* For GGame */
#include <Black/Landscape.h> /* For GLandscape */
#include <Black/ParticleCreator.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysBaseModifiers.h>
#include <Black/PSysEvents.h>
#include <Black/PSysFileData.h>
#include <Black/PSysManager.h>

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
