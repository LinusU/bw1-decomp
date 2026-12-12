// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/Game.h>
#include <Black/GJBaseUtils.h>
#include <Black/LightningObjectInfo.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysProperties.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysManager.h>
#include <Black/PSysModifiers.h>
#include <Black/ParticleCreator.h>
#include <Black/PSysRules.h>

// BW1W120 00693650 BW1M119 01419b50
UR_LightningStrike::UR_LightningStrike(PersistentOwner* owner) : AtomCreateRule(owner) {}

struct ObjectArcerEntry
{
	uint8_t field_0x0[0x8];
};

struct LightningStrikeEntry
{
	LHPoint  Position;
	uint32_t field_0xc;
};

// BW1W120 00d4ec48
static GJVector<ObjectArcerEntry> ObjectArcers;
// BW1W120 00d4ec30
static GJVector<LightningStrikeEntry> LightningStrikes;

// BW1W120 00691470 BW1M119 inlined
void LightningObjectInfo::ValidateTarget()
{
	if (InRange && Valid && Target.Pointer != NULL)
	{
		if (Target.Pointer->IsAvailable() == 1)
		{
			Target.GameTurnValidated = GGame::g_game->GetGameTurn();
		}
		else
		{
			Target.Pointer = NULL;
			InRange = false;
		}
	}
}

// BW1W120 00691430 BW1M119 inlined
void UR_Lightning_CollectionData::ValidateAllTargets()
{
	for (UR_Lightning_CollectionData* data = List.First; data != NULL; data = data->Next)
	{
		for (long i = 0; i < data->Targets.Size; i++)
			data->Targets.Data[i].ValidateTarget();
	}
}

// BW1W120 00692f30 BW1M119 inlined
void PSysGlobal::ClearObjectArcers()
{
	ObjectArcers.SetSize(0);
}

// BW1W120 00693770 BW1M119 inlined
void PSysGlobal::ClearLightningStrikes()
{
	LightningStrikes.SetSize(0);
}

#define LIGHTNING_STRIKE_MAX_ATOMS     50
#define LIGHTNING_STRIKE_MIN_DURATION  0.4f
#define LIGHTNING_STRIKE_MAX_DURATION  0.8f
#define LIGHTNING_STRIKE_LOUD_CHANCE   0.3f
#define LIGHTNING_STRIKE_MEDIUM_CHANCE 0.75f
#define LIGHTNING_STRIKE_LOUD_LEVEL    3
#define LIGHTNING_STRIKE_MEDIUM_LEVEL  2
#define LIGHTNING_STRIKE_QUIET_LEVEL   1

// BW1W120 00d4ec88
long UR_LightningStrike::AtomData::NumInstances = 0;

// BW1W120 inlined BW1M119 inlined
UR_LightningStrike::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Position(0.0f, 0.0f, 0.0f)
{
	NumInstances++;
}

// BW1W120 00693a40 BW1M119 inlined
UR_LightningStrike::AtomData::~AtomData()
{
	NumInstances--;
}

// BW1W120 006914b0 BW1M119 inlined
bool UR_Lightning::ModifyAtomCollection(AtomCollection* collection) const
{
	return ActualModify(collection);
}

// BW1W120 006937a0 BW1M119 01082da0
bool UR_LightningStrike::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	while (LightningStrikes.Size != 0)
	{
		LightningStrikeEntry strike = LightningStrikes[LightningStrikes.Size - 1];
		LightningStrikes.SetSize(LightningStrikes.Size - 1);
		if (AtomData::NumInstances < LIGHTNING_STRIKE_MAX_ATOMS)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->Position = strike.Position;
			data->Duration = PSysManager::PSysFloatRand(LIGHTNING_STRIKE_MIN_DURATION, LIGHTNING_STRIKE_MAX_DURATION);
			atom->LocalPos = strike.Position;
			PSysSoundAction sound = SoundLightning;
			float           roll = PSysManager::PSysFloatRand(1.0f);
			if (roll < LIGHTNING_STRIKE_LOUD_CHANCE)
			{
				sound.Level = LIGHTNING_STRIKE_LOUD_LEVEL;
			}
			else if (roll < LIGHTNING_STRIKE_MEDIUM_CHANCE)
			{
				sound.Level = LIGHTNING_STRIKE_MEDIUM_LEVEL;
			}
			else
			{
				sound.Level = LIGHTNING_STRIKE_QUIET_LEVEL;
			}
			sound.Flag1 = 1;
			sound.Flag5 = 1;
			atom->StartSound(sound);
		}
	}
	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (atom->GetAtomAge() > data->Duration)
		{
			collection->DeleteFromAtomList(atom);
		}
	}
	return true;
}
