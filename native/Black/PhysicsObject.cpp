// Native, non-matching implementation of the physics object system: objects in flight after they have been thrown
// or dropped from the hand, and the prediction of where a throw will land.
#include <chlasm/AudioSFX.h>    /* For AUDIO_SFX_BANK_TYPE */
#include <chlasm/Enum.h>        /* For SOUND_COLLISION_TYPE */
#include <chlasm/LHSample.h>    /* For LH_SAMPLE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <math.h>
#include <string.h>

#include <windows.h> /* For GetTickCount */

#include <Black/Abode.h>
#include <Black/Audio.h>
#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/CreatureMorph.h>
#include <Black/DeadTree.h>
#include <Black/FireEffect.h>
#include <Black/Fragment.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameThingWithPos.h>
#include <Black/Global.h>
#include <Black/InterfaceStatus.h>
#include <Black/JCMisc.h>
#include <Black/Landscape.h>
#include <Black/LiquidParticle.h>
#include <Black/Map.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/PhysicsObject.h>
#include <Black/Player.h>
#include <Black/Rand.h>
#include <Black/RoutePlan.h>
#include <Black/Reaction.h>
#include <Black/Script.h>
#include <Black/SoundTag.h>
#include <Black/Utils.h>
#include <Black/Villager.h>
#include <Black/ViscousLiquid.h>
#include <Lionhead/LH3DLib/development/LH3DDynamicShadow.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/Water.h>

// BW1W120 00bfedd8 BW1M119 inlined
#define PHYSICS_SOUND_EVENT_CAPACITY 0x80

// How many simulation steps make up a game turn.
#define PHYSICS_STEPS_PER_TURN 20

// The most turns ahead that a throw is predicted.
#define PHYSICS_PREDICTION_MAX_TURNS 15

// How many slots the array of physics objects grows with when it is full.
#define PHYSICS_OBJECT_CAPACITY_GROWTH 0x10

// Line number of the allocation of the array of physics objects.
#define PHYSICS_OBJECT_ARRAY_LINE 436

// The most map cells that are looked at when waking up the objects around the moving ones.
#define PHYSICS_WAKE_CELL_CAPACITY 0x200

// How many turns a collision keeps being remembered, so that it does not make a sound again.
#define PHYSICS_SOUND_EVENT_TURNS 2

// How many particles a splash is made of.
#define PHYSICS_SPLASH_PARTICLES 6

// BW1W120 00cc5f04
extern LH3DObject* RootObject;

// How much larger than the roots of a dead tree, the roots of a tree that is drawn under water are.
static const float PHYSICS_UNDER_WATER_ROOT_SCALE = 0.2f;

// A collision between two objects that has already made a sound and must not make another until it has expired.
struct PhysicsSoundEvent
{
	Object* First;
	Object* Second;
	int32_t TurnsLeft;
};

// How the impact of a collision sounds.
enum PHYSICS_IMPACT_LEVEL
{
	PHYSICS_IMPACT_LEVEL_HEAVY = 1,
	PHYSICS_IMPACT_LEVEL_MEDIUM = 2,
	PHYSICS_IMPACT_LEVEL_LIGHT = 3,
};

// The heaviest impact for which the ratio of the impact to the weight of the object counts as light and medium.
static const float PHYSICS_LIGHT_IMPACT_RATIO = 1.25f;
static const float PHYSICS_MEDIUM_IMPACT_RATIO = 3.0f;

// Weights are given in kilograms, so this is the force of gravity on one.
static const float PHYSICS_GRAVITY = 9.81f;

// An object makes a sound when it hits harder than the force of gravity on half its mass.
static const float PHYSICS_QUIET_IMPACT_FORCE_PER_MASS = 4.905f;

// An object that is lighter than water floats, so only the ones that are denser can sink.
static const float PHYSICS_WATER_DENSITY = 1.0f;

// Below this part of its radius above the ground, an object is under water.
static const float PHYSICS_SUBMERGED_RADIUS_FRACTION = 0.5f;

// Impacts weaker than this squared are ignored.
static const float PHYSICS_MIN_IMPACT_FORCE_SQ = 0.0001f;

// How much of the force of an impact becomes damage.
static const float PHYSICS_IMPACT_DAMAGE_PER_FORCE = 0.05f;

// Objects that are about to be destroyed get this much denser every turn.
static const float PHYSICS_DYING_DENSITY_INCREASE = 0.01f;

// Objects with less life left than this are about to be destroyed.
static const float PHYSICS_DYING_LIFE = 0.01f;

// How far an object may be from the camera, squared, and still be loud when it comes close.
static const float PHYSICS_NEAR_CAMERA_DISTANCE_SQ = 100.0f;

// How fast an object must be going, squared, to be heard whizzing by the camera.
static const float PHYSICS_WHIZZING_SPEED_SQ = 400.0f;

// How many whizzing sounds there are to choose from.
#define PHYSICS_WHIZZING_SAMPLES 5

// A falling tree has landed when its up axis is this close to pointing up.
static const float PHYSICS_FALLEN_TREE_UP = 0.98f;

// A tree has to be this tall for its landing to be heard.
static const float PHYSICS_TREE_FALL_SOUND_MIN_HEIGHT = 10.0f;

// The amount a physics object must be raised to count as intersecting another one.
static const float PHYSICS_RAISE_EPSILON = 0.001f;

// How many map cells a speed of one metre a turn spreads the interest in other objects over.
static const float PHYSICS_WAKE_RADIUS_PER_SPEED = 0.1f;

// The distance from the ground at which the ripples of a splash are made, to keep them above the water.
static const float PHYSICS_RIPPLE_HEIGHT = 0.1f;

// The frames of the ripples that an object makes when it enters the water and when it hits something there.
static const long PHYSICS_RIPPLE_FRAME_ENTER_WATER = 0x30;
static const long PHYSICS_RIPPLE_FRAME_SPLASH = 0x3f;

// The most a splash particle can grow.
static const float PHYSICS_MAX_SPLASH_SIZE = 5.0f;

// The type of liquid particle a splash is made of.
#define PHYSICS_SPLASH_PARTICLE_TYPE 4

// How much a splash particle is spread out in each direction, and how hard it is thrown.
#define PHYSICS_SPLASH_RANDOM_RANGE  0xc9
#define PHYSICS_SPLASH_RANDOM_OFFSET 100
static const float PHYSICS_SPLASH_SPEED = 0.02f;

// The colours of the particles of a splash on land and in water.
#define PHYSICS_LAND_SPLASH_COLOUR  0x50806040
#define PHYSICS_WATER_SPLASH_COLOUR 0x28c8f0f4

// Land cells with an altitude below this are water.
#define PHYSICS_LAND_MIN_CELL_ALTITUDE 3

// The map is this many cells across, so the last cell is one less.
#define PHYSICS_LAND_MAP_LAST_CELL 0x1ff

// The constant that the sound of a collision is played with.
#define PHYSICS_COLLISION_SOUND_ACTION 0

// How the sample of the sound of a tree falling is chosen.
#define PHYSICS_TREE_FALL_SOUND_PLAY_TYPE 3

// How a sound that a physics object makes is played.
#define PHYSICS_WHIZZING_PLAY_TYPE 2

// The unit of the matrix positions and the map coordinates a metre is made of.
static const float PHYSICS_METRES_TO_MAP_UNITS = 6553.6f;
static const float PHYSICS_MAP_UNITS_TO_METRES = 0.000152587891f;

// What the sound that a collision makes is looked up in. The tables have one entry for each type of collision sound,
// and the last of the types of collision sound reads the words that follow the table in the original.
static const uint32_t PHYSICS_HITTER_SOUND[SOUND_COLLISION_TYPE_LAST] = {
	21, 24, 20, 20, 20, 20, 20, 19, 19, 19, 19, 20, 25, 22, 22, 22, 22,
	22, 30, 25, 35, 31, 24, 23, 24, 25, 25, 21, 21, 21, 33, 34, 42, 0x40a00000};
static const uint32_t PHYSICS_TARGET_SOUND[SOUND_COLLISION_TYPE_LAST] = {11, 14, 10, 10, 10, 10, 10, 9,  9,  9,  9,  10,
                                                                         15, 12, 12, 12, 12, 12, 20, 15, 23, 19, 14, 13,
                                                                         14, 15, 15, 16, 18, 17, 21, 22, 24, 21};

// BW1W120 00d47828 BW1M119 01a202b0
Object* PhysicsObject::PredictionObject;
// BW1W120 00d47088 BW1M119 01a202b4
PhysOb PhysicsObject::PredictionPhysOb;
// BW1W120 00d47824 BW1M119 01a20430
uint32_t PhysicsObject::PredictionActive;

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
long PhysicsUpdating;
// BW1W120 00d47080
long PredictionTurnCount;
// BW1W120 00d47084
long PredictionTurn;
// BW1W120 00d46d80
LHMatrix PredictionMatrices[PHYSICS_PREDICTION_MAX_TURNS + 1];
// BW1W120 00d47200
LH3DDynamicShadow* PredictionShadow;

// The range of map cells that an area covers.
struct CellRange
{
	int MinX;
	int MaxX;
	int MinZ;
	int MaxZ;
};

// The cells that the square around a position covers. The positions beyond the map are moved onto it.
CellRange GetCellRange(const LHPoint& position, float radius)
{
	float     xs[2] = {position.x - radius, position.x + radius};
	float     zs[2] = {position.z - radius, position.z + radius};
	CellRange range = {};
	for (int i = 0; i < 2; i++)
	{
		MapCoords coords;
		coords.SetWholeX((long)(xs[i] * PHYSICS_METRES_TO_MAP_UNITS));
		coords.SetWholeZ((long)(zs[i] * PHYSICS_METRES_TO_MAP_UNITS));
		coords.SetAltitude(0.0f);
		if (!coords.InBounds())
		{
			coords.MakeInBounds();
		}
		int cellX = coords.MapX();
		int cellZ = coords.MapZ();
		if (i == 0 || cellX < range.MinX)
		{
			range.MinX = cellX;
		}
		if (i == 0 || cellX > range.MaxX)
		{
			range.MaxX = cellX;
		}
		if (i == 0 || cellZ < range.MinZ)
		{
			range.MinZ = cellZ;
		}
		if (i == 0 || cellZ > range.MaxZ)
		{
			range.MaxZ = cellZ;
		}
	}
	return range;
}

// Calls the visitor for each object on a cell, the ones that move first and then the fixed ones, until it returns
// false. Returns whether all the objects were visited.
template <typename Visitor> bool VisitObjectsOnCell(MapCell* cell, Visitor visit)
{
	Object* object = cell->FirstObjectMobile;
	bool    mobile = object != NULL;
	if (!mobile)
	{
		object = cell->FirstObjectFixed;
	}
	while (object != NULL)
	{
		if (!visit(object))
		{
			return false;
		}
		object = object->GetMapChild(*cell);
		if (object == NULL && mobile)
		{
			object = cell->FirstObjectFixed;
			mobile = false;
		}
	}
	return true;
}

// Starts a ripple on the surface of the water, if there are any circles to spare.
void StartRipple(const LHPoint& position, float radius, long frame)
{
	for (int i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		GWater::Circle& circle = GWater::g_circle[i];
		if (circle.IsValid())
		{
			continue;
		}
		circle.SetValid(true);
		circle.Pos = LHPoint(position.x, PHYSICS_RIPPLE_HEIGHT, position.z);
		circle.Growth = radius * 2.0f;
		circle.Age = 0;
		circle.Angle = 0.0f;
		circle.Size = 1.0f;
		circle.Aspect = 1.0f;
		circle.AgeSpeed = 1.0f / radius;
		circle.Frame = frame;
		circle.Colour = 0xffffffff;
		GWater::g_count_activated_circle++;
		return;
	}
}

// Takes a physics object out of the array by moving the last one in its place.
void RemoveSlot(long index)
{
	PhysicsObjectCount--;
	if (index != PhysicsObjectCount)
	{
		PhysicsObjects[index] = PhysicsObjects[PhysicsObjectCount];
	}
}

// Gives the game object the angles of the physics object.
void SetAnglesFromPhysics(Object* object, PhysOb& physics)
{
	float yAngle;
	float xAngle;
	float zAngle;
	physics.Matrix.GetYXZ(&yAngle, &xAngle, &zAngle);
	object->SetXYZAngles(xAngle, yAngle, zAngle);
}

// Gives the game object the position of the physics object.
void SetPositionFromPhysics(Object* object, PhysOb& physics)
{
	LHMatrix matrix;
	physics.FillPositionMatrixGameFriendly(matrix);
	object->Pos.Set(matrix.GetPos());
}

// Lets the animation of the object that a 3D object belongs to run on, as it does when it is drawn.
void AdvanceAnimation(Object* object, LH3DObject* object3d)
{
	object3d->SetCurrentCycleTime(
		object->MoveAnimByTime(object3d->GetCurrentAnim(), object3d->GetCurrentCycleTime(), GGame::g_game->TimeInc));
}

// Whether the object that is put in the array has a 3D object that it can get its shape from.
bool HasShape(Object* object)
{
	return object->Game3dObject != NULL;
}
} // namespace

// BW1W120 00644330 BW1M119 0111d9d0
PhysicsObject::PhysicsObject()
{
	destroyed = false;
	ImpactDamage = 0.0f;
	ImpactForce = LHPoint(0.0f, 0.0f, 0.0f);
	object = NULL;
	CollidedWith = NULL;
	WhoHitMe = NULL;
	status = NULL;
	Type = PHYSICS_OBJECT_TYPE_NORMAL;
	Matrix.SetIdentity();
	Flags = 0;
}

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

// BW1W120 00644c40 BW1M119 0111cf00
void PhysicsObject::MakeSureEndSlotIsFree()
{
	if (PhysicsObjectCount != PhysicsObjectCapacity)
	{
		return;
	}
	PhysicsObjectCapacity += PHYSICS_OBJECT_CAPACITY_GROWTH;
	PhysicsObject* grown = NEW(PHYSICS_OBJECT_ARRAY_LINE) PhysicsObject[PhysicsObjectCapacity];
	PhysicsObject* old = PhysicsObjects;
	if (old != NULL)
	{
		memcpy((void*)grown, (const void*)old, PhysicsObjectCount * sizeof(PhysicsObject));
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			if (grown[i].WhoHitMe != NULL)
			{
				grown[i].WhoHitMe = grown + (grown[i].WhoHitMe - old);
			}
		}
		delete[] old;
	}
	PhysicsObjects = grown;
}

// BW1W120 006443a0 BW1M119 0111d510
PhysicsObject* PhysicsObject::AddObject(Object* object, const LHPoint& velocity, const LHPoint& angular_velocity,
                                        Object* thrower, GInterfaceStatus* status)
{
	if (!object->CanBecomeAPhysicsObject())
	{
		return NULL;
	}
	if (object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE)
	{
		return NULL;
	}
	MakeSureEndSlotIsFree();
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		if (PhysicsObjects[i].object == object)
		{
			if (!PhysicsObjects[i].Physics.Frozen)
			{
				return NULL;
			}
			PhysicsObjects[i].Physics.DeInitialise();
			RemoveSlot(i);
			break;
		}
	}
	Game3DObject* object3d = object->Game3dObject;
	MakeSureEndSlotIsFree();
	PhysicsObject* physicsObject = &PhysicsObjects[PhysicsObjectCount];
	PhysOb&        physics = physicsObject->Physics;
	physics.Initialise(object3d, object->GetScale());
	object->SetUpPhysOb(&physics);

	LHPoint spin;
	physics.InertiaTensor.TransformPoint(spin, angular_velocity);
	physics.Matrix.TransformVector(spin);
	physics.AngularVelocity = spin;

	physics.Velocity = velocity;
	float speedSq = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
	if (speedSq > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
	{
		physics.Velocity.SetSize(PhysOb::MaximumVelocity);
	}

	physicsObject->object = object;
	physicsObject->CollidedWith = thrower;
	physics.Frozen = false;
	physicsObject->Type =
		dynamic_cast<Villager*>(object) != NULL ? PHYSICS_OBJECT_TYPE_VILLAGER : PHYSICS_OBJECT_TYPE_NORMAL;
	physicsObject->Flags = PHYSICS_OBJECT_FLAG_ACTIVE;
	if (object->GetAlwaysRemainsInPhysicsInternalSystem())
	{
		physicsObject->Flags |= PHYSICS_OBJECT_FLAG_ALWAYS_REMAINS;
	}
	physicsObject->status = status;
	physicsObject->ImpactForce = LHPoint(0.0f, 0.0f, 0.0f);
	physicsObject->WhoHitMe = NULL;
	PhysicsObjectCount++;
	return physicsObject;
}

// BW1W120 00644df0 BW1M119 0111cd50
void PhysicsObject::InternalAddToSystem(Object* object)
{
	Game3DObject* object3d = object->Game3dObject;
	object->GetWorldMatrix(&object3d->matrix);
	MakeSureEndSlotIsFree();
	PhysicsObject* physicsObject = &PhysicsObjects[PhysicsObjectCount];
	PhysOb&        physics = physicsObject->Physics;
	physics.Initialise(object3d, object->GetScale());
	object->SetUpPhysOb(&physics);
	physics.AngularVelocity = LHPoint(0.0f, 0.0f, 0.0f);
	physics.Velocity = LHPoint(0.0f, 0.0f, 0.0f);
	physicsObject->object = object;
	physicsObject->CollidedWith = NULL;
	physics.Frozen = true;
	physicsObject->ImpactDamage = 0.0f;
	physicsObject->Type =
		dynamic_cast<Villager*>(object) != NULL ? PHYSICS_OBJECT_TYPE_VILLAGER : PHYSICS_OBJECT_TYPE_NORMAL;
	physicsObject->status = NULL;
	physicsObject->ImpactForce = LHPoint(0.0f, 0.0f, 0.0f);
	physicsObject->WhoHitMe = NULL;
	physicsObject->Flags = PHYSICS_OBJECT_FLAG_ACTIVE;
	if (object->GetAlwaysRemainsInPhysicsInternalSystem())
	{
		physicsObject->Flags |= PHYSICS_OBJECT_FLAG_ALWAYS_REMAINS;
	}
	PhysicsObjectCount++;
}

// BW1W120 00644800 BW1M119 0111d080
void PhysicsObject::RaiseUntilNotIntersecting(PhysicsObject** physics_object)
{
	PhysicsObject* physicsObject = *physics_object;
	CellRange      range = GetCellRange(physicsObject->Physics.Matrix.GetPos(), physicsObject->Physics.Radius);
	for (int cellX = range.MinX; cellX <= range.MaxX; cellX++)
	{
		for (int cellZ = range.MinZ; cellZ <= range.MaxZ; cellZ++)
		{
			JustMapXZ cell((unsigned short)cellX, (unsigned short)cellZ);
			if (!cell.InBounds())
			{
				continue;
			}
			VisitObjectsOnCell(cell.ToMap(), [&](Object* other) {
				bool raises = other != physicsObject->CollidedWith &&
				              other->ShouldPhysicsRaiseObjectUntilNotIntersectingThis(physicsObject->object);
				for (long i = 0; raises && i < PhysicsObjectCount; i++)
				{
					if (PhysicsObjects[i].object == other)
					{
						raises = false;
					}
				}
				if (raises && HasShape(other))
				{
					long index = physicsObject - PhysicsObjects;
					InternalAddToSystem(other);
					physicsObject = &PhysicsObjects[index];
					*physics_object = physicsObject;
				}
				return true;
			});
		}
	}

	LHPoint up(0.0f, 1.0f, 0.0f);
	LHPoint down(0.0f, -1.0f, 0.0f);
	bool    raised;
	do
	{
		raised = false;
		float highest = 0.0f;
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			PhysicsObject* other = &PhysicsObjects[i];
			if (other == physicsObject)
			{
				continue;
			}
			if (physicsObject->Type == PHYSICS_OBJECT_TYPE_VILLAGER && (other->Flags & PHYSICS_OBJECT_FLAG_PUSHED))
			{
				continue;
			}
			if (other->Type == PHYSICS_OBJECT_TYPE_VILLAGER && (physicsObject->Flags & PHYSICS_OBJECT_FLAG_PUSHED))
			{
				continue;
			}
			float   reach = other->Physics.Radius + physicsObject->Physics.Radius;
			LHPoint apart = physicsObject->Physics.Matrix.GetPos() - other->Physics.Matrix.GetPos();
			if (reach * reach <= apart.x * apart.x + apart.y * apart.y + apart.z * apart.z)
			{
				continue;
			}
			float below = physicsObject->Physics.GetMaxCompression(&other->Physics, down);
			float above = other->Physics.GetMaxCompression(&physicsObject->Physics, up);
			float compression = max(below, above);
			highest = max(highest, compression);
			if (highest > PHYSICS_RAISE_EPSILON)
			{
				physicsObject->Physics.Matrix.GetPos().y += highest;
				physicsObject->Physics.FillPositionMatrixGameFriendly(physicsObject->Physics.obj->matrix);
				physicsObject->Physics.SetUpPos();
				raised = true;
				break;
			}
		}
	} while (raised);
}

// BW1W120 00646950 BW1M119 0111bc70
PhysicsObject* PhysicsObject::SearchForPhysicsObject(Object* object)
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		if (PhysicsObjects[i].object == object)
		{
			return &PhysicsObjects[i];
		}
	}
	return NULL;
}

// BW1W120 00646980 BW1M119 0111bb70
Object* PhysicsObject::FindObject(bool32_t(__cdecl* check)(GameThingWithPos* thing, SCRIPT_OBJECT_TYPE type,
                                                           uint32_t subtype),
                                  SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		if (check(PhysicsObjects[i].object, type, subtype))
		{
			return PhysicsObjects[i].object;
		}
	}
	return NULL;
}

// BW1W120 00646d60 BW1M119 0111b350
void PhysicsObject::RemoveReferencesToObject(Object* object)
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		if (!object->PhysicallyDestroysAbodes())
		{
			continue;
		}
		Abode* abode = dynamic_cast<Abode*>(PhysicsObjects[i].object);
		if (abode == NULL)
		{
			continue;
		}
		if (abode->DestructionMesh != NULL && abode->DestructionMesh->LastHitter == object)
		{
			abode->DestructionMesh->LastHitter = NULL;
		}
		if (PhysicsObjects[i].CollidedWith == object)
		{
			PhysicsObjects[i].CollidedWith = NULL;
		}
	}
}

// BW1W120 00646a00 BW1M119 0111b470
Object* PhysicsObject::RemoveObject(Object* object, bool insert_back_into_map, bool end_physics)
{
	if (PhysicsUpdating == 1)
	{
		return NULL;
	}
	Object* result = NULL;
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* physicsObject = &PhysicsObjects[i];
		Object*        removed = physicsObject->object;
		if (removed == object)
		{
			SetAnglesFromPhysics(removed, physicsObject->Physics);
			SetPositionFromPhysics(removed, physicsObject->Physics);
			if (end_physics)
			{
				removed = removed->EndPhysics(physicsObject, insert_back_into_map);
				physicsObject = &PhysicsObjects[i];
				if ((physicsObject->Flags & PHYSICS_OBJECT_FLAG_LANDED) && removed->Pos.IsLand())
				{
					removed->DropSfx();
				}
			}
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(removed, REACTION_REACT_TO_FLYING_OBJECT);
			removed->Flags &= ~GAME_THING_WITH_POS_FLAG_IN_PHYSICS;
			SetAnglesFromPhysics(removed, PhysicsObjects[i].Physics);
			PhysicsObjects[i].Physics.DeInitialise();
			removed->GetWorldMatrix(&removed->Game3dObject->matrix);
			result = removed;
			RemoveSlot(i);
			i--;
		}
		else if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(removed);
			if (abode != NULL)
			{
				if (abode->DestructionMesh != NULL && abode->DestructionMesh->LastHitter == object)
				{
					abode->DestructionMesh->LastHitter = NULL;
				}
				if (physicsObject->CollidedWith == object)
				{
					physicsObject->CollidedWith = NULL;
				}
			}
		}
	}
	return result;
}

// BW1W120 00644f00 BW1M119 0111ccf0
Object* PhysicsObject::GetGameObjectWhoHitMe()
{
	return WhoHitMe != NULL ? WhoHitMe->object : NULL;
}

// BW1W120 00644f10 BW1M119 0111cc90
GInterfaceStatus* PhysicsObject::GetInterfaceStatusWhoHitMe()
{
	return WhoHitMe != NULL ? WhoHitMe->status : NULL;
}

// BW1W120 00647460 BW1M119 0111b100
GPlayer* PhysicsObject::GetPlayer()
{
	return status != NULL ? status->GetPlayer() : NULL;
}

// BW1W120 00644f20 BW1M119 0111cb40
void PhysicsObject::UpdateFakeObject(long count)
{
	long turns = min(count, (long)PHYSICS_PREDICTION_MAX_TURNS);
	PredictionTurnCount = turns;
	for (long turn = 0; turn < turns; turn++)
	{
		PredictionMatrices[turn] = PredictionPhysOb.Matrix;
		for (int step = 0; step < PHYSICS_STEPS_PER_TURN; step++)
		{
			PredictionPhysOb.ZeroForces();
			PredictionPhysOb.CheckVGround();
			PredictionPhysOb.UpdateForces();
			PredictionPhysOb.UpdateMotion();
		}
	}
	PredictionMatrices[turns] = PredictionPhysOb.Matrix;
	PredictionTurn = 0;
}

// BW1W120 006464f0 BW1M119 0111bd00
void PhysicsObject::AttemptToAddSoundEvent(PhysicsObject* physics_object, LHPoint& position, Object* object,
                                           Object* hit_by, long type)
{
	if (object != NULL && object->PhysicallyDestroysAbodes() && hit_by != NULL && hit_by->IsAbode())
	{
		return;
	}
	if (PhysicsSoundEventCount == PHYSICS_SOUND_EVENT_CAPACITY)
	{
		return;
	}
	for (long i = 0; i < PhysicsSoundEventCount; i++)
	{
		const PhysicsSoundEvent& event = PhysicsSoundEvents[i];
		if ((event.First == object && event.Second == hit_by) || (event.First == hit_by && event.Second == object))
		{
			return;
		}
	}
	SOUND_COLLISION_TYPE hitterType = SOUND_COLLISION_TYPE_GROUND;
	if (object != NULL)
	{
		hitterType = object->GetCollideSoundType();
		if (hitterType == SOUND_COLLISION_TYPE_FRAGMENT)
		{
			return;
		}
	}
	SOUND_COLLISION_TYPE targetType = SOUND_COLLISION_TYPE_GROUND;
	if (hit_by != NULL)
	{
		targetType = hit_by->GetCollideSoundType();
		if (targetType == SOUND_COLLISION_TYPE_FRAGMENT)
		{
			return;
		}
	}

	if (targetType == SOUND_COLLISION_TYPE_GROUND)
	{
		LHPoint&      where = physics_object->Physics.Matrix.GetPos();
		float         radius = physics_object->Physics.Radius;
		unsigned long colour = PHYSICS_LAND_SPLASH_COLOUR;
		MapCoords     coords(where);
		if (!coords.IsDryLand())
		{
			long      cellZ = FloatToInt(where.z * PHYSICS_WAKE_RADIUS_PER_SPEED);
			long      cellX = FloatToInt(where.x * PHYSICS_WAKE_RADIUS_PER_SPEED);
			LandCell* cell = LH3DIsland::GetCell(cellX, cellZ);
			if (cell == NULL || cell->altitude < PHYSICS_LAND_MIN_CELL_ALTITUDE)
			{
				targetType = SOUND_COLLISION_TYPE_WATER;
				colour = PHYSICS_WATER_SPLASH_COLOUR;
				GUtils::ScareFish(&where);
			}
			StartRipple(where, radius, PHYSICS_RIPPLE_FRAME_SPLASH);
		}
		float size = min(radius * 2.0f, PHYSICS_MAX_SPLASH_SIZE);
		for (int i = 0; i < PHYSICS_SPLASH_PARTICLES; i++)
		{
			LHPoint start(where.x, LH3DIsland::GetAltitude(where), where.z);
			LHPoint velocity;
			velocity.z = ((long)GRand::LocalRand(PHYSICS_SPLASH_RANDOM_RANGE) - PHYSICS_SPLASH_RANDOM_OFFSET) *
			             PHYSICS_SPLASH_SPEED;
			velocity.y = ((long)GRand::LocalRand(PHYSICS_SPLASH_RANDOM_RANGE) - PHYSICS_SPLASH_RANDOM_OFFSET) *
			             PHYSICS_SPLASH_SPEED;
			velocity.x = ((long)GRand::LocalRand(PHYSICS_SPLASH_RANDOM_RANGE) - PHYSICS_SPLASH_RANDOM_OFFSET) *
			             PHYSICS_SPLASH_SPEED;
			AddLiquidParticle(start, velocity, MixWithSnowColour(colour, start), size, PHYSICS_SPLASH_PARTICLE_TYPE);
		}
	}

	long sound[SOUND_KEY_LENGTH] = {type, 0, (long)PHYSICS_HITTER_SOUND[hitterType],
	                                (long)PHYSICS_TARGET_SOUND[targetType], IMPACT_SOUND_EVENT_COLLISION};
	if (hitterType == SOUND_COLLISION_TYPE_GRAIN && type == IMPACT_SOUND_LEVEL_HEAVY)
	{
		sound[0] = IMPACT_SOUND_LEVEL_MEDIUM;
	}
	bool    follow = sound[2] != IMPACT_SOUND_HITTER_STONE;
	LHPoint distance = LH3DTech::g_camera.pos - position;
	GGlobal::Global.audio->SamplePlayAnimEffect(
		object, sqrtf(distance.x * distance.x + distance.y * distance.y + distance.z * distance.z), sound,
		PHYSICS_COLLISION_SOUND_ACTION, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), follow, 0.0f, 0.0f);
	PhysicsSoundEvents[PhysicsSoundEventCount].First = object;
	PhysicsSoundEvents[PhysicsSoundEventCount].Second = hit_by;
	PhysicsSoundEvents[PhysicsSoundEventCount].TurnsLeft = PHYSICS_SOUND_EVENT_TURNS;
	PhysicsSoundEventCount++;
}

namespace
{
// The squared distance from the camera.
float DistanceFromCameraSq(const LHPoint& position)
{
	LHPoint apart = position - LH3DTech::g_camera.pos;
	return apart.x * apart.x + apart.y * apart.y + apart.z * apart.z;
}

// Makes objects that are close to moving ones part of the system, and the objects already in it wake up.
void WakeObjectsAround(PhysicsObject* physicsObject, JustMapXZ* visited, int* visitedCount)
{
	PhysOb&   physics = physicsObject->Physics;
	float     radius = range_2d(physics.Velocity) * PHYSICS_WAKE_RADIUS_PER_SPEED + physics.Radius;
	CellRange range = GetCellRange(physics.Matrix.GetPos(), radius);
	for (int cellX = range.MinX; cellX <= range.MaxX && PhysicsObjectCount < PhysicsObjectCapacity; cellX++)
	{
		for (int cellZ = range.MinZ; cellZ <= range.MaxZ && PhysicsObjectCount < PhysicsObjectCapacity; cellZ++)
		{
			JustMapXZ cell((unsigned short)cellX, (unsigned short)cellZ);
			if (!cell.InBounds())
			{
				continue;
			}
			bool seen = false;
			for (int i = 0; i < *visitedCount && !seen; i++)
			{
				seen = visited[i].x == cell.x && visited[i].z == cell.z;
			}
			if (seen)
			{
				continue;
			}
			if (*visitedCount < PHYSICS_WAKE_CELL_CAPACITY)
			{
				visited[(*visitedCount)++] = cell;
			}
			VisitObjectsOnCell(cell.ToMap(), [](Object* other) {
				if (PhysicsObjectCount >= PhysicsObjectCapacity)
				{
					return false;
				}
				bool addable = other->InteractsWithPhysicsObjects();
				for (long i = 0; addable && i < PhysicsObjectCount; i++)
				{
					if (PhysicsObjects[i].object == other)
					{
						PhysicsObjects[i].Flags |= PHYSICS_OBJECT_FLAG_ACTIVE;
						addable = false;
					}
				}
				if (addable && HasShape(other))
				{
					PhysicsObject::InternalAddToSystem(other);
				}
				return true;
			});
		}
	}
}

// What happens to the game object of a physics object that has moved.
void OnMotionResult(long index, int result, PhysicsObject** physicsObject)
{
	PhysicsObject* po = *physicsObject;
	Object*        object = po->object;
	switch (result)
	{
	case PHYS_OB_MOTION_MOVING:
		SetAnglesFromPhysics(object, po->Physics);
		SetPositionFromPhysics(object, po->Physics);
		break;
	case PHYS_OB_MOTION_FALLEN:
		if (object->IsAvailable())
		{
			object->ToBeDeleted(0);
		}
		break;
	case PHYS_OB_MOTION_SETTLED: {
		PhysicsObject::RemoveReferencesToObject(object);
		SetAnglesFromPhysics(object, po->Physics);
		if (object->IsVillager(NULL))
		{
			object->Pos.Set(po->Physics.Matrix.GetPos());
		}
		else
		{
			SetPositionFromPhysics(object, po->Physics);
		}
		Object* ended = object->EndPhysics(po, true);
		po = &PhysicsObjects[index];
		po->object = ended;
		if (po->Physics.Shadow != NULL)
		{
			po->Physics.Shadow->Release();
			po->Physics.Shadow = NULL;
		}
		SetAnglesFromPhysics(ended, po->Physics);
		po->Physics.Frozen = true;
		ended->GetWorldMatrix(&ended->Game3dObject->matrix);
		GLandscape::DrawListRebuildCount = 1;
		break;
	}
	case PHYS_OB_MOTION_FROZEN:
		if (object->CanBecomeAPhysicsObject() && !(object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE))
		{
			LHPoint               zero(0.0f, 0.0f, 0.0f);
			PhysicsInitialisation started = object->InitialisePhysics(zero, zero, NULL, false, NULL);
			po = &PhysicsObjects[index];
			if (started.Started)
			{
				po->Physics.Frozen = false;
				GLandscape::DrawListRebuildCount = 1;
			}
		}
		break;
	}
	*physicsObject = po;
}

// Moves a physics object through one step of a turn, and tells the game what became of it.
void MoveObject(long index, const LHPoint& camera)
{
	PhysicsObject* po = &PhysicsObjects[index];
	PhysOb&        physics = po->Physics;
	LHPoint        oldPosition = physics.Matrix.GetPos();
	float          oldVelocityY = physics.Velocity.y;
	int            result = physics.UpdateMotion();
	if (!physics.Frozen && physics.Radius * PHYSICS_SUBMERGED_RADIUS_FRACTION > physics.Matrix.GetPos().y)
	{
		if (physics.Density > PHYSICS_WATER_DENSITY && po->object->HasSunk())
		{
			physics.Velocity = LHPoint(0.0f, 0.0f, 0.0f);
			physics.AngularVelocity = LHPoint(0.0f, 0.0f, 0.0f);
			result = PHYS_OB_MOTION_SETTLED;
		}
		if (oldVelocityY * physics.Velocity.y < 0.0f)
		{
			StartRipple(physics.Matrix.GetPos(), physics.Radius, PHYSICS_RIPPLE_FRAME_ENTER_WATER);
		}
	}
	LHPoint toCamera = physics.Matrix.GetPos() - camera;
	LHPoint oldToCamera = oldPosition - camera;
	LHPoint velocity = physics.Velocity;
	if (toCamera.x * toCamera.x + toCamera.y * toCamera.y + toCamera.z * toCamera.z < PHYSICS_NEAR_CAMERA_DISTANCE_SQ &&
	    oldToCamera.x * oldToCamera.x + oldToCamera.y * oldToCamera.y + oldToCamera.z * oldToCamera.z >
	        PHYSICS_NEAR_CAMERA_DISTANCE_SQ &&
	    velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z > PHYSICS_WHIZZING_SPEED_SQ)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL,
		                                       LH_SAMPLE_G_ROCKPAST_01 + GetTickCount() % PHYSICS_WHIZZING_SAMPLES,
		                                       PHYSICS_WHIZZING_PLAY_TYPE, 0, 0, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
	OnMotionResult(index, result, &po);
	if (po->Physics.Touched)
	{
		po->ImpactForce += po->Physics.TotalForce;
	}
}

// Lets the game know about the impact that a physics object took during the turn.
void ReactToImpact(long index)
{
	PhysicsObject* po = &PhysicsObjects[index];
	PhysOb&        physics = po->Physics;
	po->ImpactDamage = sqrtf(po->ImpactForce.x * po->ImpactForce.x + po->ImpactForce.y * po->ImpactForce.y +
	                         po->ImpactForce.z * po->ImpactForce.z) *
	                   PHYSICS_IMPACT_DAMAGE_PER_FORCE;
	if (physics.LastCollider != NULL)
	{
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			if (&PhysicsObjects[i].Physics == physics.LastCollider)
			{
				if (po->status == NULL)
				{
					po->status = PhysicsObjects[i].status;
				}
				po->WhoHitMe = &PhysicsObjects[i];
				break;
			}
		}
	}
	else
	{
		po->WhoHitMe = NULL;
	}
	if (!physics.Frozen &&
	    (po->WhoHitMe != NULL || physics.Mass * PHYSICS_QUIET_IMPACT_FORCE_PER_MASS < po->ImpactDamage))
	{
		float ratio = po->ImpactDamage / (po->object->info->weight * PHYSICS_GRAVITY);
		long  level = PHYSICS_IMPACT_LEVEL_HEAVY;
		if (ratio < PHYSICS_LIGHT_IMPACT_RATIO)
		{
			level = PHYSICS_IMPACT_LEVEL_LIGHT;
		}
		else if (ratio <= PHYSICS_MEDIUM_IMPACT_RATIO)
		{
			level = PHYSICS_IMPACT_LEVEL_MEDIUM;
		}
		PhysicsObject::AttemptToAddSoundEvent(po, physics.Matrix.GetPos(), po->object, po->GetGameObjectWhoHitMe(),
		                                      level);
	}
	po->object->ReactToPhysicsImpact(po, false);
	po = &PhysicsObjects[index];

	// A creature is taught by what the player does with the things they throw.
	GInterfaceStatus* status = po->status;
	Object*           object = po->object;
	bool thrownByPlayer = (po->Flags & PHYSICS_OBJECT_FLAG_FROM_HAND) && status != NULL && object != NULL &&
	                      (object->IsLiving() || object->IsRock()) && !object->IsAnyKindOfTree();
	if (thrownByPlayer)
	{
		status->GetPlayer()->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_DAMAGE_BY_THROWING,
		                                                       object, MAGIC_TYPE_NONE);
	}
	if (po->WhoHitMe != NULL)
	{
		GGame::g_game->script->SetHitObject(po->object, po->GetGameObjectWhoHitMe());
		if (thrownByPlayer)
		{
			status->GetPlayer()->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_DAMAGE_BY_THROWING_AT,
			                                                       object, MAGIC_TYPE_NONE);
		}
	}
}
} // namespace

// BW1W120 00644fc0 BW1M119 0103b7a0
void PhysicsObject::GameTurnUpdate()
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		if (po->object->GetLife() < PHYSICS_DYING_LIFE)
		{
			po->Physics.Density += PHYSICS_DYING_DENSITY_INCREASE;
		}
		if (!po->object->IsAvailable())
		{
			po->Physics.DeInitialise();
			RemoveSlot(i);
			i--;
		}
		else
		{
			po->Physics.OldMatrix = po->Physics.Matrix;
			po->ImpactForce = LHPoint(0.0f, 0.0f, 0.0f);
			po->Physics.LastCollider = NULL;
		}
	}
	if (PredictionActive)
	{
		if (!PredictionObject->IsAvailable())
		{
			PredictionActive = 0;
			PredictionPhysOb.DeInitialise();
		}
		else
		{
			PredictionPhysOb.OldMatrix = PredictionPhysOb.Matrix;
			PredictionPhysOb.LastCollider = NULL;
		}
	}

	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		if ((po->Flags & PHYSICS_OBJECT_FLAG_ACTIVE) && po->Physics.Frozen &&
		    !(po->Flags & PHYSICS_OBJECT_FLAG_ALWAYS_REMAINS))
		{
			po->Flags &= ~PHYSICS_OBJECT_FLAG_ACTIVE;
		}
		else if (!(po->Flags & PHYSICS_OBJECT_FLAG_ACTIVE) && !po->Physics.Frozen)
		{
			po->Flags |= PHYSICS_OBJECT_FLAG_ACTIVE;
		}
	}

	JustMapXZ visited[PHYSICS_WAKE_CELL_CAPACITY];
	int       visitedCount = 0;
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		if (!PhysicsObjects[i].Physics.Frozen)
		{
			WakeObjectsAround(&PhysicsObjects[i], visited, &visitedCount);
		}
	}

	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		if (po->Flags & PHYSICS_OBJECT_FLAG_ACTIVE)
		{
			continue;
		}
		po->Physics.DeInitialise();
		Creature* creature = dynamic_cast<Creature*>(po->object);
		if (creature != NULL && creature->GetCreature3D() != NULL)
		{
			creature->GetCreature3D()->PhysicsOb = NULL;
		}
		RemoveSlot(i);
		i--;
	}

	PhysicsUpdating = 1;
	for (int step = 0; step < PHYSICS_STEPS_PER_TURN; step++)
	{
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			PhysicsObjects[i].Physics.ZeroForces();
			PhysicsObjects[i].Physics.CheckVGround();
		}
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			PhysicsObject* po = &PhysicsObjects[i];
			if (!po->object->ChecksVerticesVObjects() ||
			    (po->Flags & PHYSICS_OBJECT_FLAG_IGNORES_OTHER_PHYSICS_OBJECTS))
			{
				continue;
			}
			for (long j = 0; j < PhysicsObjectCount; j++)
			{
				PhysicsObject* other = &PhysicsObjects[j];
				if (i == j)
				{
					continue;
				}
				if (po->Physics.Frozen && other->Physics.Frozen && !po->Physics.Settling && !other->Physics.Settling)
				{
					continue;
				}
				if (po->Type == PHYSICS_OBJECT_TYPE_VILLAGER && (other->Flags & PHYSICS_OBJECT_FLAG_PUSHED))
				{
					continue;
				}
				if (other->Type == PHYSICS_OBJECT_TYPE_VILLAGER && (po->Flags & PHYSICS_OBJECT_FLAG_PUSHED))
				{
					continue;
				}
				if (po->CollidedWith == other->object || other->CollidedWith == po->object)
				{
					continue;
				}
				float   reach = other->Physics.Radius + po->Physics.Radius;
				LHPoint apart = po->Physics.Matrix.GetPos() - other->Physics.Matrix.GetPos();
				if (reach * reach <= apart.x * apart.x + apart.y * apart.y + apart.z * apart.z)
				{
					continue;
				}
				po->Physics.CheckVFaces(&other->Physics);
			}
		}
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			PhysicsObjects[i].Physics.UpdateForces();
		}
		LHPoint camera = LH3DTech::g_camera.pos;
		for (long i = 0; i < PhysicsObjectCount; i++)
		{
			MoveObject(i, camera);
		}
	}

	if (PredictionActive)
	{
		PredictionTurn++;
	}
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		PhysOb&        physics = po->Physics;
		physics.Force = LHPoint(0.0f, 0.0f, 0.0f);
		physics.Torque = LHPoint(0.0f, 0.0f, 0.0f);
		if (po->Type == PHYSICS_OBJECT_TYPE_FALLING_TREE && physics.Matrix.m[4] < PHYSICS_FALLEN_TREE_UP)
		{
			if (po->object->GetHeight() > PHYSICS_TREE_FALL_SOUND_MIN_HEIGHT)
			{
				SoundTag::Create(po->object->Pos, SoundTag::GetRandomSample(LH_SAMPLE_G_TREEFALL_01, 1), false,
				                 PHYSICS_TREE_FALL_SOUND_PLAY_TYPE, 0, 0, 1, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			}
			po->Type = PHYSICS_OBJECT_TYPE_FALLEN_TREE;
		}
		if (physics.Frozen)
		{
			Object* object = po->object;
			float   y = object->Pos.altitude + LH3DIsland::GetAltitude(object->Pos);
			LHPoint centre = physics.CentreOfMass;
			physics.Matrix.TransformVector(centre);
			LHPoint position(object->Pos.x * PHYSICS_MAP_UNITS_TO_METRES, y,
			                 object->Pos.z * PHYSICS_MAP_UNITS_TO_METRES);
			physics.Matrix.GetPos() = position + centre * physics.Scale;
		}
		float impactSq = po->ImpactForce.x * po->ImpactForce.x + po->ImpactForce.y * po->ImpactForce.y +
		                 po->ImpactForce.z * po->ImpactForce.z;
		if (impactSq > PHYSICS_MIN_IMPACT_FORCE_SQ)
		{
			ReactToImpact(i);
		}
	}

	PhysicsUpdating = 0;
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

// BW1W120 00646fe0 BW1M119 01092110
void PhysicsObject::DrawAllUnderWater()
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		PhysOb&        physics = po->Physics;
		if (physics.Frozen || !(-physics.Radius < physics.Matrix.GetPos().y))
		{
			continue;
		}
		Object*       object = po->object;
		Game3DObject* object3d = object->Game3dObject;
		if (object3d == NULL)
		{
			continue;
		}
		if (object->Get3DType() == LH3DObject::ANIMATED)
		{
			if (object3d->GetCurrentAnim() != NULL)
			{
				AdvanceAnimation(object, object3d);
				physics.PrepareForDraw(object3d, GGame::g_game->TurnFraction);
				object3d->DrawUnderWater();
			}
		}
		else
		{
			physics.PrepareForDraw(object3d, GGame::g_game->TurnFraction);
			object3d->DrawUnderWater();
			if (object->IsARootedObject())
			{
				LH3DObject* roots = RootObject;
				roots->SetColorSpecular(object3d->color, object3d->specular);
				roots->matrix = object3d->matrix;
				float scale = object3d->GetMesh()->BoundingBox.size.x * PHYSICS_UNDER_WATER_ROOT_SCALE;
				roots->matrix.ScaleMatrixOnly(scale);
				roots->SetNeedClipping(true);
				roots->DrawUnderWater();
			}
		}
		FlyingObjects::Add(&object3d->matrix.GetPos(), -1,
		                   object3d->GetMesh()->BoundingBox.DiagonalLength * object3d->scale);
	}

	if (PredictionActive && PredictionObject->Game3dObject != NULL)
	{
		Game3DObject* object3d = PredictionObject->Game3dObject;
		if (PredictionObject->Get3DType() == LH3DObject::ANIMATED)
		{
			AdvanceAnimation(PredictionObject, object3d);
		}
		if (PredictionShadow == NULL)
		{
			PredictionShadow = LH3DDynamicShadow::Create();
		}
		LHMatrix& matrix = object3d->matrix;
		if (PredictionTurn < PredictionTurnCount)
		{
			matrix.SetBlend(PredictionMatrices[PredictionTurn], PredictionMatrices[PredictionTurn + 1],
			                GGame::g_game->TurnFraction);
		}
		else
		{
			matrix = PredictionMatrices[PredictionTurnCount];
		}
		matrix.NormaliseMatrixOnly();
		matrix.ScaleMatrixOnly(PredictionPhysOb.Scale);
		LHPoint centre = PredictionPhysOb.CentreOfMass;
		matrix.TransformVector(centre);
		matrix.GetPos() -= centre;
		PredictionShadow->Prepare(object3d);
	}
}

// BW1W120 00646de0 BW1M119 01015f30
void PhysicsObject::DrawAll()
{
	for (long i = 0; i < PhysicsObjectCount; i++)
	{
		PhysicsObject* po = &PhysicsObjects[i];
		PhysOb&        physics = po->Physics;
		if (physics.Frozen || !(-physics.Radius < physics.Matrix.GetPos().y))
		{
			continue;
		}
		Object*       object = po->object;
		Game3DObject* object3d = object->Game3dObject;
		Fragment*     fragment = dynamic_cast<Fragment*>(object);
		if (fragment != NULL)
		{
			if (fragment->frag_mesh != NULL && object3d != NULL)
			{
				fragment->frag_mesh->Draw(&object3d->matrix, object3d->matrix.GetPos());
			}
			continue;
		}
		if (object3d == NULL)
		{
			continue;
		}
		bool humanShadowed = false;
		if (object->Get3DType() == LH3DObject::ANIMATED)
		{
			humanShadowed = object3d->IsHumanShadowed();
			if (humanShadowed)
			{
				object3d->SetHumanShadowed(false);
			}
			AdvanceAnimation(object, object3d);
		}
		object->DrawOutOfMap(true);
		po->Matrix = object->Game3dObject->matrix;
		if (humanShadowed)
		{
			object3d->SetHumanShadowed(true);
		}
	}

	if (PredictionActive && PredictionObject->Game3dObject != NULL)
	{
		Game3DObject* object3d = PredictionObject->Game3dObject;
		if (PredictionObject->GetFireEffect() != NULL)
		{
			object3d->CombineColorFromPos(0xffffffff, PredictionObject->GetFireEffect()->GetFireEffectSpecularColor());
		}
		else
		{
			LH3DIsland::GetColorAndSpecular(&object3d->matrix.GetPos(), &object3d->color, &object3d->specular);
			object3d->specular =
				LH3DIsland::GetFogValue(&object3d->matrix.GetPos(), object3d->specular, &object3d->color);
		}
		object3d->AddForDrawing(NULL);
		if (PredictionObject->IsARootedObject())
		{
			DeadTree::DrawRoots(object3d);
		}
	}
}
