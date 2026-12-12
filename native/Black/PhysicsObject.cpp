// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <Black/GameThingWithPos.h> /* For class GameThingWithPos */
#include <Black/PhysicsObject.h>

// BW1W120 00d47828 BW1M119 01a202b0
Object* PhysicsObject::PredictionObject;
// BW1W120 00d47088 BW1M119 01a202b4
PhysOb PhysicsObject::PredictionPhysOb;
