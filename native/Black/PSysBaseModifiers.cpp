// Native implementations of the base class of the particle modifiers.
#include <Black/PSysAtomCore.h>
#include <Black/PSysBaseModifiers.h>
#include <Black/PSysEvents.h>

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
