#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRules.h"
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "Game.h"
#include "ParticleCreator.h"
#include "Game3DObject.h"

#define ATOMS_AT_EP_TARGET_DEFAULT_ATOMS 5

// BW1W120 0069a6a0 BW1M119 0142e000
void UR_FollowLocalHand::ModifyAtomCore(AtomCore* core) const
{
	LHPoint handPos;
	core->Collection->Manager->GetCurrentGesturePosn(&handPos);
	core->GlobalToLocal(&handPos);
	core->Velocity = (handPos - core->LocalPos) * PSysManager::OneOverTimeStep;
	core->LocalPos = handPos;
}

// BW1W120 0069a750 BW1M119 0142df90
void RenderHandScaleFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * ScaleBy;
}

// BW1W120 0069a770 BW1M119 0142df10
void RenderHandScaleTimesStrengthFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * manager->ProcessInfo.Strength * ScaleBy;
}

// BW1W120 0069a790 BW1M119 0142dcc0
void UR_OrientSpriteWithVelocity::ModifyAtomCore(AtomCore* core) const
{
	AtomData* data;
	core->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Velocity.Init(core->Velocity, SmoothFactor);
	}
	data->Velocity.Update(PSysManager::TimeStep, core->Velocity);

	LHPoint smoothed = data->Velocity.Value;
	LHPoint heading(-smoothed.x, -smoothed.y + ProportionDefault, -smoothed.z);
	LH3DTech::g_world_to_camera.TransformVector(heading);
	core->SetAngleY(atan2(-heading.y, heading.x) + HALF_PI_F);
}

// BW1W120 0069a960 BW1M119 0142d920
bool UR_AtomsAtEPTarget::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	if (data->Target.Pointer == NULL)
	{
		SpellTargets& targets = collection->Manager->Targets;
		if (targets.GetNumObjects() != 0)
		{
			Object* object = dynamic_cast<Object*>(targets.TakeTargetObject());
			if (object != NULL)
			{
				data->Target.Pointer = object;
				data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
				Game3DObject* model = object->Get3DObjectForPSys();
				if (model == NULL)
				{
					return false;
				}
				long numAtoms = model->GetMesh()->ExtraDataCount;
				if (numAtoms == 0)
				{
					numAtoms = ATOMS_AT_EP_TARGET_DEFAULT_ATOMS;
				}
				for (long i = 0; i < numAtoms; i++)
				{
					AtomCore* atom = AtomCore::Create();
					collection->InitNewAtom(atom, NextGroups);
					atom->Particle = PCreator->CreateParticle(atom);
				}
			}
		}
		if (data->Target.Pointer == NULL)
		{
			return true;
		}
	}

	if (data->Target.Pointer != NULL)
	{
		if (data->Target.Pointer->IsAvailable() == 1)
		{
			data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
			Game3DObject* model = data->Target.Pointer->Get3DObjectForPSys();
			if (model == NULL)
			{
				return false;
			}
			long index = 0;
			for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
			{
				LHPoint point;
				if (!model->GetExtraPos(index, &point))
				{
					point = model->matrix.GetPos();
				}
				collection->GlobalToLocal(&point);
				atom->LocalPos = point;
				index++;
			}
			return true;
		}
		data->Target.Pointer = NULL;
	}
	while (collection->Atoms.First != NULL)
	{
		collection->DeleteFromAtomList(collection->Atoms.First);
	}
	return true;
}
