// Native implementations of the particle system event conditions and the landscape collision rule.
#include <Black/PSysEvents.h>

#include <math.h>

#include <Black/Climate.h>
#include <Black/Map.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysManager.h>
#include <Black/PSysRules.h>
#include <Black/SpellEventInfo.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

// The land cells are one map cell wide.
#define EVENT_CONDITION_CELLS_PER_METRE (1.0f / MAP_COORDS_METRES_PER_CELL)

// The frame limits of the frame time conditions leave one side open when set to this.
#define EVENT_CONDITION_NO_FRAME_LIMIT (-1)

static bool IsFrameInLimits(long frame, long start_frame, long stop_frame)
{
	if (stop_frame == EVENT_CONDITION_NO_FRAME_LIMIT)
	{
		return frame >= start_frame;
	}
	if (start_frame == EVENT_CONDITION_NO_FRAME_LIMIT)
	{
		return frame <= stop_frame;
	}
	return frame >= start_frame && frame <= stop_frame;
}

// The point of the atom in the world, followed up through its parents.
static LHPoint GetAtomGlobalPos(AtomCore* core)
{
	LHPoint pos = core->LocalPos;
	core->LocalToGlobal(&pos);
	return pos;
}

// BW1W120 0067d6e0 BW1M119 013fd0d0
void LandscapeCollide::ModifyAtomCore(AtomCore* core) const
{
	LHPoint pos = GetAtomGlobalPos(core);
	if (pos.y < LH3DIsland::GetAltitude(pos))
	{
		if (SendEvent)
		{
			LHPoint movement;
			core->GetLastGlobalMovement(&movement);
			SpellEventInfo info(SPELL_EVENT_TYPE_LANDSCAPE_COLLIDE, pos, movement);
			core->Collection->Manager->SpellEvent(info);
		}
		core->Collection->DeleteFromAtomList(core);
	}
}

// BW1W120 0067d7f0 BW1M119 0107ee70
bool EventConditionTrueOnCloseDown::ConditionTrueForCollection(AtomCollection* collection)
{
	unsigned long state = PSYS_MANAGER_STATE_CLOSE_DOWN;
	return collection->Manager->IsInState(state);
}

// BW1W120 0067d810 BW1M119 01081b30
bool EventConditionTrueWhenEnabled::ConditionTrueForCollection(AtomCollection* collection)
{
	unsigned long state = PSYS_MANAGER_STATE_ENABLED;
	return collection->Manager->IsInState(state);
}

// BW1W120 0067d830 BW1M119 01083540
bool EC_CollectionShouldBeEmitting::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->ShouldBeEmitting;
}

// BW1W120 0067d840 BW1M119 013fce40
bool EventConditionCollectionDelay::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() > DelayTime;
}

// BW1W120 0067d870 BW1M119 013fcd60
bool EventConditionCollectionLimitedTime::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() >= StartTime && collection->GetAge() < StopTime;
}

// BW1W120 0067d8b0 BW1M119 013fccd0
bool EventConditionAtomDelay::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAtomAge() > DelayTime;
}

// BW1W120 0067d8e0 BW1M119 013fcb90
bool EventConditionAtomNearVillagers::ConditionTrueForAtom(AtomCore* core)
{
	MapCoords coords(core->LocalPos.x, core->LocalPos.z);
	if (!coords.InBounds())
	{
		return false;
	}
	for (Object* object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, NULL); object != NULL;
	     object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, object))
	{
		if (object->IsVillager(NULL))
		{
			return true;
		}
	}
	return false;
}

// BW1W120 0067d980 BW1M119 013fcae0
bool EventConditionAtomLimitedTime::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAtomAge() >= StartTime && core->GetAtomAge() < StopTime;
}

// BW1W120 0067d9c0 BW1M119 013fca30
bool EventConditionRandom::ConditionTrueForCollection(AtomCollection* collection)
{
	return PSysManager::PSysFloatRand(1.0f) < PSysManager::TimeStep * Freq;
}

// BW1W120 0067da00 BW1M119 013fc950
bool EventConditionFrameTime::ConditionTrueForAtom(AtomCore* core)
{
	return IsFrameInLimits(core->GetFrame(), StartFrame, StopFrame);
}

// BW1W120 0067da50 BW1M119 013fc840
bool EventConditionParentFrameTime::ConditionTrueForCollection(AtomCollection* collection)
{
	if (collection->ParentAtom == NULL)
	{
		return false;
	}
	return IsFrameInLimits(collection->ParentAtom->GetFrame(), StartFrame, StopFrame);
}

// BW1W120 0067dab0 BW1M119 013fc760
bool EventConditionAtomBelowSpeed::ConditionTrueForAtom(AtomCore* core)
{
	return sqrtf(core->Velocity.GetNormeSq()) < CutOffSpeed;
}

// BW1W120 0067daf0 BW1M119 013fc6c0
bool EC_DeflectionInAtomsHierarchy::ConditionTrueForAtom(AtomCore* core)
{
	for (AtomCore* atom = core; atom != NULL; atom = atom->GetParentAtom())
	{
		if (atom->HasBeenDeflected)
		{
			return true;
		}
	}
	return false;
}

// BW1W120 0067db20 BW1M119 013fc600
bool EC_DeflectionInCollectionsHierarchy::ConditionTrueForCollection(AtomCollection* collection)
{
	for (AtomCore* atom = collection->ParentAtom; atom != NULL; atom = atom->GetParentAtom())
	{
		if (atom->HasBeenDeflected)
		{
			return true;
		}
	}
	return false;
}

// BW1W120 0067db50 BW1M119 013fc590
bool EventConditionAtomInUse::ConditionTrueForAtom(AtomCore* core)
{
	return core->InUse;
}

// BW1W120 0067db70 BW1M119 013fc520
bool EventConditionAtomHasBeenDeflected::ConditionTrueForAtom(AtomCore* core)
{
	return core->HasBeenDeflected;
}

// BW1W120 0067db90 BW1M119 013fc4c0
bool EventConditionNever::ConditionTrueForCollection(AtomCollection* collection)
{
	return false;
}

// BW1W120 0067dba0 BW1M119 013fc390
bool EventConditionAtomBelowHeight::ConditionTrueForAtom(AtomCore* core)
{
	LHPoint pos = GetAtomGlobalPos(core);
	return pos.y - LH3DIsland::GetAltitude(pos) - CutOffHeight < 0.0f;
}

// BW1W120 0067dc80 BW1M119 013fc320
bool EC_AtomAlphaAbove::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAlpha() > AlphaValue;
}

// BW1W120 0067dca0 BW1M119 013fc120
bool EventConditionAtomCloseWater::ConditionTrueForAtom(AtomCore* core)
{
	if (core->HasBeenDeflected)
	{
		return false;
	}
	LHPoint pos = GetAtomGlobalPos(core);
	if (pos.y - LH3DIsland::GetAltitude(pos) - CutOffHeight >= 0.0f)
	{
		return false;
	}
	LandCell* cell = LH3DIsland::GetCell((long)(pos.x * EVENT_CONDITION_CELLS_PER_METRE),
	                                     (long)(pos.z * EVENT_CONDITION_CELLS_PER_METRE));
	return cell == NULL || cell->IsWater();
}

// BW1W120 0067ddd0 BW1M119 013fc050
bool EventConditionFireBallSteam::ConditionTrueForAtom(AtomCore* core)
{
	if (core->HasBeenDeflected)
	{
		return false;
	}
	LHPoint pos = GetAtomGlobalPos(core);
	return GClimate::GetMaxRainingOrSnowing(pos) > 0.0f;
}
