#include "GameTimeConstants.h"
#include "PSysModifiers.h" /* For class BaseCollectionModifierData */
#include "PSysAtomCore.h"  /* For class AtomCollection, class AtomCore */
#include "PSysBaseModifiers.h"
#include "Chain.h"
#include "Game.h"
#include "GJVnoise.h"
#include "PSysEvents.h" /* For class TEventCondition */
#include "PSysManager.h"
#include "ParticleCreator.h"
#include "PSysRules.h"

AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner)
{
	Condition = NULL;
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Group = -1;
	Flags = PSYS_MODIFIER_FLAGS_ATOM_COLLECTION_MODIFIER;
}

// BW1W120 00675ad0 BW1M119 inlined
bool AtomCollectionModifier::PossiblyModifyAtomCollection(AtomCollection* collection) const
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

void AtomCollectionModifier::AddReference(AtomCollection* collection) const
{
	ReferenceCount++;
}

void AtomCollectionModifier::DeleteReference(AtomCollection* collection) const
{
	ReferenceCount--;
}

// The beams wiggle with noise rather than with random offsets, and the wiggle dies out towards both ends.
// BW1W120 00c022a0 BW1M119 inlined
static bool BeamWigglesWithNoise = true;

// BW1W120 00c022a4 BW1M119 inlined
static bool BeamTapersWiggle = true;

#define BEAM_NOISE_SPEED_Z 0.7f
#define BEAM_NOISE_SPEED_Y 1.3f
#define BEAM_NOISE_HEIGHT  0.5f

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

// BW1W120 00675c50 BW1M119 013f0e70
UR_SimpleBeam::UR_SimpleBeam(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	RandomFrac = 0.1f;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	BeamGroup = -1;
	field_0x30 = 0xffffffff;
}

// BW1W120 00675d00 BW1M119 inlined
void UR_SimpleBeam::ModifiySubCollection(AtomCollection* beam, AtomData* data) const
{
	LHPoint span = data->TargetPos - data->StartPos;
	float   length = span.GetNorme();

	SubCollectionData* beamData;
	beam->GetModifierData(this, beamData);
	beamData->Spline.SetSize(NumSplinePoints);

	float step = 1.0f / (float)(NumSplinePoints - 1);
	for (long i = 0; i < NumSplinePoints; i++)
	{
		float   t = (float)i * step;
		LHPoint point = data->StartPos + span * t;
		if (i != 0 && i != NumSplinePoints - 1)
		{
			float taper = 1.0f;
			if (BeamTapersWiggle)
			{
				float centred = 2.0f * t - 1.0f;
				taper = 1.0f - centred * centred;
			}
			if (!BeamWigglesWithNoise)
			{
				point.y += (PSysManager::PSysFloatRand(2.0f * RandomFrac) - RandomFrac) * taper * length;
				point.z += (PSysManager::PSysFloatRand(2.0f * RandomFrac) - RandomFrac) * taper * length;
			}
			else
			{
				float age = beam->GetAge() * WiggleSpeed;
				float phase = t * WiggleFreq + (float)beamData->Index;
				point.x += Noise::VSNoise1To1(age + phase) * RandomFrac * taper;
				point.z += Noise::VSNoise1To1(age * BEAM_NOISE_SPEED_Z + phase) * RandomFrac * taper;
				point.y += (Noise::VSNoise1To1(age * BEAM_NOISE_SPEED_Y + phase) + 1.0f) * RandomFrac * taper *
				           BEAM_NOISE_HEIGHT;
			}
			float minY = LH3DIsland::GetAltitude(point) + MinHeight;
			if (point.y < minY)
			{
				point.y = minY;
			}
		}
		beamData->Spline.Elements.Entry(i).T = t;
		beamData->Spline.Elements.Entry(i).Value = point;
	}
	beamData->Spline.Comp();

	float scaleMin = beam->Manager->Magnitude * ForkScaleMin;
	float scaleMax = beam->Manager->Magnitude * ForkScaleMax;
	float atomStep = 1.0f / (float)(beam->Atoms.Count - 1);
	long  index = 0;
	for (AtomCore* joint = beam->Atoms.First; joint != NULL; joint = joint->Next)
	{
		float   u = (float)index * atomStep;
		LHPoint position;
		beamData->Spline.EvalAtT(u, &position);
		joint->LocalPos = position;
		float centred = 2.0f * u - 1.0f;
		joint->Scale = (1.0f - centred * centred) * (scaleMax - scaleMin) + scaleMin;
		index++;
	}
}

// BW1W120 006760e0 BW1M119 013f03a0
bool UR_SimpleBeam::ModifyAtomCollection(AtomCollection* collection) const
{
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (!collection->Manager->IsInState(closeDown))
	{
		SpellTargets& targets = collection->Manager->Targets;
		while (targets.GetSize() > 0)
		{
			GJArray<long> groups;
			groups.SetSize(NumBeams);
			for (long i = 0; i < NumBeams; i++)
			{
				groups[i] = BeamGroup;
			}

			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, groups);

			AtomData* atomData;
			atom->GetModifierData(this, atomData);
			atomData->StartPos = *collection->GetCurrentParentPos();
			if (targets.GetNumObjects() > 0)
			{
				atomData->Target.Pointer = targets.TakeTargetObject();
				if (atomData->Target.Pointer != NULL)
				{
					atomData->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
				}
			}
			else
			{
				targets.TakeTarget(&atomData->TargetPos);
			}
			atom->LocalPos = atomData->StartPos;

			ParticleBaseChainCreator* chainCreator = dynamic_cast<ParticleBaseChainCreator*>(PCreator);
			long                      beamIndex = 0;
			for (AtomCollection* beam = atom->SubCollections.First; beam != NULL; beam = beam->Next)
			{
				SubCollectionData* beamData;
				beam->GetModifierData(this, beamData);
				beamData->Index = beamIndex;
				beamData->NumBeams = NumBeams;
				if (chainCreator != NULL)
				{
					beam->ParticleChain = chainCreator->CreateChain(MaxJointsPerFork);
					if (beam->ParticleChain == NULL)
					{
						return false;
					}
					beam->ParticleChain->ScrollSpeed = SpeedV;
				}
				for (long joint = 0; joint < MaxJointsPerFork; joint++)
				{
					AtomCore* jointAtom = AtomCore::Create();
					beam->InitNewAtom(jointAtom, -1);
					if (chainCreator != NULL)
					{
						jointAtom->Particle = chainCreator->CreateChainParticle(jointAtom, beam->ParticleChain, joint);
					}
					else
					{
						jointAtom->Particle = PCreator->CreateParticle(jointAtom);
					}
				}
				beamIndex++;
			}
		}
	}

	for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
	{
		AtomCore* nextAtom = atom->Next;
		AtomData* atomData;
		atom->GetModifierData(this, atomData);
		if (atomData->Target.Pointer != NULL)
		{
			if (atomData->Target.Pointer->IsAvailable() == 1)
			{
				atomData->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
				atomData->Target.Pointer->GetPSysBeamTargetPos(&atomData->TargetPos);
			}
			else
			{
				atomData->Target.Pointer = NULL;
			}
		}
		atomData->StartPos = *collection->GetCurrentParentPos();
		for (AtomCollection* beam = atom->SubCollections.First; beam != NULL; beam = beam->Next)
		{
			ModifiySubCollection(beam, atomData);
		}
		atom = nextAtom;
	}
	return true;
}

// BW1W120 00676460 BW1M119 013f01d0
UR_Plasma::UR_Plasma(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	ForkScaleMax = 1.0f;
	ForkScaleMin = 1.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	ScaleTangents = 1.0f;
	RandomFrac = 0.1f;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	MaxAlpha = 255;
	ChainCreator = NULL;
	RandomTangents = 0.2f;
	JointsPerArc = 19;
	BeamGroup = -1;
	field_0x3c = 0xffffffff;
}
