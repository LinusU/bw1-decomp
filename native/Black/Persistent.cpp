// Native, non-matching implementations of PersistentOwner functions that upstream has not decompiled yet.
#include <Black/Persistent.h>

// BW1W120 00672420 BW1M119 013e6910
PersistentOwner::~PersistentOwner()
{
	Clear();
}

// BW1W120 00672410 BW1M119 013e7ec0
void PersistentOwner::DefineProperties(PropertyList* list) {}

// BW1W120 006723b0 BW1M119 013e6490
void PersistentOwner::Clear()
{
	LHLinkedNode<Persistent*>* node;
	while ((node = Objects.GetStart()) != NULL)
	{
		Persistent* object = node->payload;
		delete object;
		Objects.Remove(object);
	}
}
