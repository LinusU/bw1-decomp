#ifdef VERSION_BW1WCI

#include "Die.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "Game.h"
#include "GameOSFile.h"
#include "MobileStaticInfo.h"
#include "PhysicsObject.h"

static const long faceValues[DIE_QUARTER_TURNS][DIE_QUARTER_TURNS] = {
	{1, 5, 6, 2}, //
	{4, 4, 4, 4}, //
	{6, 2, 1, 5}, //
	{3, 3, 3, 3}, //
};

const float Die::AngleTolerance = 0.8f;
const int   Die::MinRollRotations = 4;

Die::Die() {}

Die::Die(const MapCoords& coords, float y_angle, float scale)
	: MobileStatic(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_TOY_DIE], NULL, y_angle, scale)
{
	GGame::g_game->GameLists.dice.AddToFirst(this);
	Check = true;
}

Die::~Die()
{
	GGame::g_game->GameLists.dice.Remove(this);
}

Die* Die::Create(const MapCoords& coords, float y_angle, float scale)
{
	Die* die = NEW(30) Die(coords, y_angle, scale);
	die->CallVirtualFunctionsForCreation(coords);
	return die;
}

long Die::GetValue()
{
	long value = -1;
	if (!(Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	    ((ZRotations + XRotations >= MinRollRotations && ZRotations > 0 && XRotations > 0) || !Check))
	{
		float xAngle = GetXAngle();
		float zAngle = GetZAngle();
		int   x = GetRotationsFromAngle(xAngle);
		int   z = GetRotationsFromAngle(zAngle);
		if (x >= 0 && z >= 0)
		{
			value = faceValues[x][z];
		}
	}
	return value;
}

int Die::GetRotationsFromAngle(float angle)
{
	bool positive = true;
	int  rotations = -1;
	if (angle < 0.0f)
	{
		angle *= -1.0f;
		positive = false;
	}
	float lower = angle - AngleTolerance;
	float upper = AngleTolerance + angle;
	if (angle < AngleTolerance)
	{
		rotations = 0;
	}
	else if (lower < HALF_PI_F && upper > HALF_PI_F)
	{
		rotations = positive ? 1 : 3;
	}
	else if (lower < PI_F && upper > PI_F)
	{
		rotations = 2;
	}
	else if (lower < 3 * HALF_PI_F && upper > 3 * HALF_PI_F)
	{
		rotations = positive ? 3 : 1;
	}
	return rotations;
}

float Die::GetAngleFromRotations(int rotations)
{
	return rotations * HALF_PI_F;
}

void Die::SetValue(long value)
{
	int  x = 0;
	int  z = 0;
	bool searching = true;
	for (int i = 0; i < DIE_QUARTER_TURNS && searching; i++)
	{
		for (int j = 0; j < DIE_QUARTER_TURNS && searching; j++)
		{
			if (faceValues[i][j] == value)
			{
				searching = false;
				x = i;
				z = j;
			}
		}
	}
	SetXYZAngles(GetAngleFromRotations(x), GetYAngle(), GetAngleFromRotations(z));
	LHPoint        zero(0.0f, 0.0f, 0.0f);
	PhysicsObject* physics = InitialisePhysics(zero, zero, NULL, true, NULL).Physics;
	if (physics != NULL)
	{
		physics->Physics.AdjustToGroundLevel(false, false);
		PhysicsObject::RaiseUntilNotIntersecting(&physics);
	}
	XRotations = MinRollRotations;
	ZRotations = MinRollRotations;
}

Object* Die::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	return MobileStatic::EndPhysics(physics_object, insert_back_into_map);
}

uint32_t Die::InterfaceTap(GInterfaceStatus* status)
{
	return true;
}

uint32_t Die::Process()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
	{
		PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(this);
		if (physics != NULL && physics->FromHand)
		{
			float x = GetXAngle();
			if (x < 0.0f)
			{
				x += TWO_PI;
			}
			float z = GetZAngle();
			if (z < 0.0f)
			{
				z += TWO_PI;
			}
			if (LastXAngle <= PI_F && x > PI_F)
			{
				XRotations++;
			}
			if (LastZAngle <= PI_F && z > PI_F)
			{
				ZRotations++;
			}
			LastXAngle = x;
			LastZAngle = z;
		}
	}
	return true;
}

PhysicsObject* Die::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity, GInterfaceStatus* status,
                                              Object* thrower, bool32_t dont_replant)
{
	XRotations = 0;
	ZRotations = 0;
	return MobileStatic::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
}

bool32_t Die::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadIt(LastXAngle);
		file.ReadIt(LastZAngle);
		file.ReadIt(XRotations);
		file.ReadIt(ZRotations);
		file.ReadIt(Check);
		return true;
	}
	return false;
}

bool32_t Die::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WriteIt(LastXAngle);
		file.WriteIt(LastZAngle);
		file.WriteIt(XRotations);
		file.WriteIt(ZRotations);
		file.WriteIt(Check);
		return true;
	}
	return false;
}

#endif
