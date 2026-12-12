// Native implementations of the base class of the particle modifiers.
#include <Black/PSysAtomCore.h>
#include <Black/PSysBaseModifiers.h>
#include <Black/PSysEvents.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 00675a40 BW1M119 013ef170
AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner)
{
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Group = -1;
	Condition = NULL;
	Flags = 1;
}

// BW1W120 00675b10 BW1M119 010437e0
bool AtomCollectionModifier::ModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition != NULL && !Condition->ConditionAlwaysTrueForAtom())
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
		{
			AtomCore* next = atom->Next;
			if (Condition->ConditionTrueForAtom(atom) != Condition->InvertResponse)
			{
				ModifyAtomCore(atom);
			}
			atom = next;
		}
	}
	else
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
		{
			AtomCore* next = atom->Next;
			ModifyAtomCore(atom);
			atom = next;
		}
	}
	return true;
}

// BW1W120 00675ad0 BW1M119 inlined
bool AtomCollectionModifier::ApplyToCollection(AtomCollection* collection) const
{
	if (Condition != NULL && !Condition->ConditionAlwaysTrueForCollection())
	{
		if (Condition->ConditionTrueForCollection(collection) == Condition->InvertResponse)
		{
			return true;
		}
	}
	return ModifyAtomCollection(collection);
}

// BW1W120 00675c50 BW1M119 013f0e70
UR_SimpleBeam::UR_SimpleBeam(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	RandomFrac = 0.1f;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	BeamGroup = -1;
	field_0x30 = 0xffffffff;
}

// BW1W120 00676460 BW1M119 013f01d0
UR_Plasma::UR_Plasma(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	ScaleTangents = 1.0f;
	RandomFrac = 0.1f;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	MaxAlpha = 255;
	ChainCreator = NULL;
	RandomTangents = 0.2f;
	JointsPerArc = 19;
	BeamGroup = -1;
	field_0x3c = 0xffffffff;
}
