// Native implementation of the interface collision results that upstream has not decompiled yet.
#include <Black/InterfaceCollide.h>

#include <Black/Object.h>

// Remembers the object under the cursor, but only if the player can interact with it.
// BW1W120 005d5e40 BW1M119 inlined
void GInterfaceCollide::SetObject(Object* new_object, float distance)
{
	if (new_object != NULL && new_object->IsInteractable() == 1)
	{
		object = new_object;
		ObjectDistance = distance;
	}
	else
	{
		ClearObject();
	}
}

// Forgets the object under the cursor if the player can no longer interact with it.
// BW1W120 005d5df0 BW1M119 inlined
void GInterfaceCollide::ValidateObject()
{
	if (object != NULL)
	{
		if (object->IsInteractable())
		{
			return;
		}
		ClearObject();
	}
}
