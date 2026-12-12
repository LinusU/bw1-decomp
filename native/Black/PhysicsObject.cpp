// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <string.h>

#include <Black/GameThingWithPos.h> /* For class GameThingWithPos */
#include <Black/PhysicsObject.h>

#define PHYSICS_SOUND_EVENT_CAPACITY 0x80

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// A collision between two objects that has already made a sound and must not make another until it has expired.
struct PhysicsSoundEvent
{
	Object* First;
	Object* Second;
	int32_t TurnsLeft;
};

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
// BW1W120 00d47208
PhysicsSoundEvent PhysicsSoundEvents[PHYSICS_SOUND_EVENT_CAPACITY];
// BW1W120 00d4782c
long PhysicsSoundsThisTurn;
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

// Only the bookkeeping of the sound events is native so far; simulating physics objects traps.
// BW1W120 00644fc0 BW1M119 0103b7a0
void PhysicsObject::GameTurnUpdate()
{
	if (PhysicsObjectCount > 0 || PredictionActive)
	{
		bw1_trap_missing_function("PhysicsObject::GameTurnUpdate simulation of physics objects [BW1W120 00644fc0]");
	}
	PhysicsSoundsThisTurn = 0;
	for (long index = 0; index < PhysicsSoundEventCount; index++)
	{
		if (--PhysicsSoundEvents[index].TurnsLeft == 0)
		{
			memmove(&PhysicsSoundEvents[index], &PhysicsSoundEvents[index + 1],
			        (PhysicsSoundEventCount - index - 1) * sizeof(PhysicsSoundEvent));
			PhysicsSoundEventCount--;
			index--;
		}
	}
}

// Only the empty case is native so far; drawing physics objects below the water traps.
// BW1W120 00646fe0 BW1M119 01092110
void PhysicsObject::DrawAllUnderWater()
{
	if (PhysicsObjectCount > 0 || PredictionActive)
	{
		bw1_trap_missing_function("PhysicsObject::DrawAllUnderWater drawing of physics objects [BW1W120 00646fe0]");
	}
}

// Only the empty case is native so far; drawing physics objects traps.
// BW1W120 00646de0 BW1M119 01015f30
void PhysicsObject::DrawAll()
{
	if (PhysicsObjectCount > 0 || PredictionActive)
	{
		bw1_trap_missing_function("PhysicsObject::DrawAll drawing of physics objects [BW1W120 00646de0]");
	}
}
