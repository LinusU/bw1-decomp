#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRules.h"
#include <minmax.h>

#define FLOCK_MIN_DISTANCE 0.01f

// BW1W120 00683470 BW1M119 0140a370
UR_Flocking::UR_Flocking(PersistentOwner* owner) : UpdateRule(owner)
{
	F_InvertAccnIdealVel = false;
	K_Damping = 0.0f;
	K_FlockDamping = 0.0f;
	K_NeighbourAccn = 0.0f;
	K_IdealVel = 0.0f;
	AccnType = 0;
	F_InvertAccn = false;
	NeighbourAccnInvert = false;
	LocalScaleFP = NULL;
	IdealVelAccnType = 1;
	K_VelocityMatching = 1.0f;
	K_CentralAttraction = 1.0f;
	K_NeighbourAvoidance = 1.0f;
	NeighbourAccnType = 2;
	F_MaxAccn = 10.0f;
	F_MaxVel = 100.0f;
	GravityForBanking = 10.0f;
	ReducePitchBy = 1.0f;
	ScaleModifier = 1.0f;
	SpriteRotation = true;
}

float UR_Flocking::GetAccnScale(float distance, long accn_type, bool invert) const
{
	if (distance < FLOCK_MIN_DISTANCE)
	{
		distance = FLOCK_MIN_DISTANCE;
	}
	float scaled = distance * ScaleModifier;
	float scale;
	if (accn_type == FLOCK_ACCN_TYPE_CONSTANT)
	{
		scale = 1.0f;
	}
	else if (accn_type == FLOCK_ACCN_TYPE_LINEAR)
	{
		scale = scaled;
	}
	else if (accn_type == FLOCK_ACCN_TYPE_SQUARED)
	{
		scale = scaled * scaled;
	}
	return invert ? scale : 1.0f / scale;
}

// BW1W120 00683580 BW1M119 01409720
bool UR_Flocking::ModifyAtomCollection(AtomCollection* collection) const
{
	if (collection->Atoms.Count == 0)
	{
		return true;
	}

	CollectionData* data;
	collection->GetModifierData(this, data);
	LHPoint oldCentre = data->Centre;
	float   timeStep = PSysManager::TimeStep;

	LHPoint parentPos;
	collection->GetCurrentParentPosInLocals(&parentPos);

	LHPoint velocitySum(0.0f, 0.0f, 0.0f);
	LHPoint positionSum(0.0f, 0.0f, 0.0f);
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		velocitySum += atom->Velocity;
		positionSum += atom->LocalPos;
	}
	float   oneOverCount = 1.0f / (float)collection->Atoms.Count;
	LHPoint averageVelocity = velocitySum * oneOverCount;
	LHPoint averagePos = positionSum * oneOverCount;

	LHPoint toParent = parentPos - averagePos;
	LHPoint toParentDirection = toParent;
	toParentDirection.Normalize();
	float   idealScale = GetAccnScale(toParent.GetNorme(), IdealVelAccnType, F_InvertAccnIdealVel) * K_IdealVel;
	LHPoint idealStep = toParentDirection * idealScale * timeStep;
	data->Centre = idealStep + data->Centre * (1.0f - timeStep * K_FlockDamping);

	for (atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		LHPoint   neighbourSum(0.0f, 0.0f, 0.0f);
		AtomCore* nearest = NULL;
		float     nearestDistanceSq = 0.0f;
		for (AtomCore* other = collection->Atoms.First; other != NULL; other = other->Next)
		{
			LHPoint toOther = other->LocalPos - atom->LocalPos;
			float   distanceSq = toOther.GetSquareNorm();
			if (other == atom)
			{
				continue;
			}
			float distance = toOther.Normalize();
			if (LocalScaleFP != NULL)
			{
				distance *= LocalScaleFP->GetValue();
			}
			neighbourSum += toOther * GetAccnScale(distance, NeighbourAccnType, NeighbourAccnInvert);
			if (nearest == NULL || distanceSq < nearestDistanceSq)
			{
				nearestDistanceSq = distanceSq;
				nearest = other;
			}
		}
		neighbourSum *= K_NeighbourAccn / (float)collection->Atoms.Count;
		if (nearest == NULL)
		{
			continue;
		}

		LHPoint relativeVelocity = atom->Velocity - oldCentre;

		LHPoint toNearest = nearest->LocalPos - atom->LocalPos;
		float   nearestDistance = toNearest.Normalize();
		if (LocalScaleFP != NULL)
		{
			nearestDistance *= LocalScaleFP->GetValue();
		}
		LHPoint avoidance =
			toNearest * (GetAccnScale(nearestDistance, FLOCK_ACCN_TYPE_SQUARED, false) * K_NeighbourAvoidance);

		LHPoint toCentre = averagePos - atom->LocalPos;
		float   centreDistance = toCentre.Normalize();
		LHPoint centreAttraction =
			toCentre * (GetAccnScale(centreDistance, AccnType, F_InvertAccn) * K_CentralAttraction);

		LHPoint velocityMatching = (averageVelocity - relativeVelocity) * K_VelocityMatching;
		if (LocalScaleFP != NULL)
		{
			velocityMatching *= LocalScaleFP->GetValue();
		}

		LHPoint accn = neighbourSum + (velocityMatching + (centreAttraction - avoidance));
		if (accn.GetNorme() > F_MaxAccn)
		{
			accn.SetSize(F_MaxAccn);
		}

		LHPoint velocity = relativeVelocity * (1.0f - timeStep * K_Damping) + accn * timeStep;
		velocity.Add(data->Centre);
		if (velocity.GetNormeSq() > F_MaxVel * F_MaxVel)
		{
			velocity.SetSize(F_MaxVel);
		}

		if (SpriteRotation)
		{
			FaceCamera(atom, velocity);
		}
		else
		{
			UpdateBanking(atom, velocity, (velocity - atom->Velocity) * (1.0f / timeStep));
		}
		atom->Velocity = velocity;
	}

	for (atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->LocalPos = atom->LocalPos + atom->Velocity * timeStep;
	}
	return true;
}

void UR_Flocking::FaceCamera(AtomCore* atom, const LHPoint& velocity) const
{
	LHPoint inCamera = velocity;
	LH3DTech::g_world_to_camera.TransformVector(inCamera);
	atom->SetAngleY(atan2f(-inCamera.y, inCamera.x) + HALF_PI_F);
}

// BW1W120 00684160 BW1M119 014091b0
void UR_Flocking::UpdateBanking(AtomCore* atom, const LHPoint& velocity, const LHPoint& acceleration) const
{
	float speed = sqrt(velocity.x * velocity.x + velocity.z * velocity.z);
	float heading = atan2(velocity.z, velocity.x);
	float pitch = atan2(velocity.y, speed) * ReducePitchBy;
	float turn = 0.0f;
	if (speed != 0.0f)
	{
		turn = (acceleration.z * velocity.x - acceleration.x * velocity.z) / speed;
	}
	float bank = atan2(turn / GravityForBanking, 1.0f);

	LHMatrix matrix;
	matrix.SetRotationY(-HALF_PI_F);
	matrix.PostRotateX(bank);
	matrix.PostRotateZ(-pitch);
	matrix.PostRotateY(heading);
	atom->SetRotationMatrix(matrix);
}

UR_Rope::CollectionData::CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}

UR_Rope::CollectionData::~CollectionData() {}

void UR_Rope::OnLoaded()
{
	if (AverageDirections < 0.0f || AverageDirections > 1.0f)
	{
		AverageDirections = CLAMPED(AverageDirections, 0.0f, 1.0f);
	}
}

UR_Articulate::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}

UR_Articulate::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), AngularSpeed(0.0f)
{
}

static float ArticulateAngle(const LHPoint& behind, const LHPoint& ahead)
{
	float dot = behind.DotProductInline(ahead);
	float aheadLength = ahead.GetNorme();
	float behindLength = behind.GetNorme();
	return (float)acos(dot / (aheadLength * behindLength));
}
