// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <Black/GameThingWithPos.h> /* For class GameThingWithPos */
#include <Black/PhysicsObject.h>

// BW1W120 00d47828 BW1M119 01a202b0
Object* PhysicsObject::PredictionObject;
// BW1W120 00d47088 BW1M119 01a202b4
PhysOb PhysicsObject::PredictionPhysOb;

namespace
{
// BW1W120 00d47814
PhysicsObject* PhysicsObjects;
// BW1W120 00d47818
long PhysicsObjectCount;
// BW1W120 00d4781c
long PhysicsObjectCapacity;
// BW1W120 00d47820
long PhysicsSoundEventCount;
} // namespace

// BW1W120 006442b0 BW1M119 0111dbd0
void PhysicsObject::DeleteAll()
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObjects[i].Physics.DeInitialise();
	}
	delete[] PhysicsObjects;
	PhysicsObjects = NULL;
	PhysicsObjectCount = 0;
	PhysicsObjectCapacity = 0;
	PhysicsSoundEventCount = 0;
	if (PredictionActive)
	{
		PredictionActive = 0;
		PredictionPhysOb.DeInitialise();
		PredictionObject = NULL;
	}
}
