#include "PSysProperties.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For HALF_PI_F */

#include "Game.h"             /* For GGame */
#include "GameThingWithPos.h" /* For GameThingWithPos::IsSpellSeed */
#include "PSysRules.h"        /* For class UR_Lightning */
#include "PSysGlobal.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "ParticleCreator.h"

// BW1W120 00d4ec84
long UR_ObjectArcer::AtomData::NumInstances;
// BW1W120 00d4ec88
long UR_LightningStrike::AtomData::NumInstances;

GJDoubleLinkList<UR_Lightning_CollectionData> UR_Lightning_CollectionData::List;

UR_Lightning_CollectionData::UR_Lightning_CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Previous(NULL), Next(NULL)
{
	TargetDistance = 1.0f;
	FirstUpdate = true;
	Heading = 0.0f;
	field_0x5a = false;
	TimeSinceSearch = 0.0f;
	CommonHelper = NULL;
	CommonHelped = NULL;
	NumLightningObjects = 0;
	NumTargets = 0;
	CreationTurn = GGame::g_game->data.GameTurn;
	ParentCollection = NULL;
	const UR_Lightning* rule = dynamic_cast<const UR_Lightning*>(modifier);
	if (rule)
	{
		CastingFromHand = rule->CastingFromHand;
	}
	List.InsertIntoList(this);
}

UR_Lightning_CollectionData::~UR_Lightning_CollectionData()
{
	if (CommonHelped)
	{
		CommonHelped->SetCommonHelper(NULL, -1);
	}
	if (CommonHelper)
	{
		CommonHelper->CommonHelped = NULL;
	}
	for (long i = 0; i < Collections.GetSize(); i++)
	{
		if (Collections[i].Collection && Collections[i].OwnsCollection)
		{
			delete Collections[i].Collection;
		}
	}
	List.RemoveFromList(this);
}

bool UR_Lightning::IsValidTarget(GameThingWithPos* thing) const
{
	if (thing->IsSpellSeed())
	{
		return false;
	}
	return true;
}

UR_Lightning::UR_Lightning(PersistentOwner* owner) : AtomCreateRule(owner)
{
	FP_ForkScale = NULL;
	SearchRadius = NULL;
	DefaultSearchRadius = 20.0f;
	MaxLightningObjects = 50;
	MinLightningObjects = 3;
	MaxLightningObjectsAtOnce = 10;
	field_0x5c = 50.0f;
	MaxJointsPerFork = 10;
	ForkGroup = -1;
	CommonGlowGroup = -1;
	LightMapGroup = -1;
	SplitAngle = HALF_PI_F;
	RandomFrac = 0.1f;
	ForkScale = 1.0f;
	PCreatorLightMapAtom = NULL;
	AverageLightmapLife = 0.5f;
	CastingFromHand = true;
	RenewTargetsOnMove = false;
	RenewTargetsOnMoveFrac = 0.5f;
	RenewSearchEvery = 1.0f;
	TakeTargetsFromManager = false;
	NumTexturesToTile = -1;
	CommonForkScale = 3.0f;
}

float UR_Lightning::GetSearchRadius() const
{
	if (SearchRadius)
	{
		return SearchRadius->GetValue();
	}
	return DefaultSearchRadius;
}

struct LightningStrikeEntry
{
	LHPoint Position;
	float   Radius;
};

// BW1W120 00d4ec48
static GJVector<GTPointer<GameThing> > ObjectArcers;

// BW1W120 00d4ec30
static GJVector<LightningStrikeEntry> LightningStrikes;

#define LIGHTNING_STRIKE_MAX_ATOMS     50
#define LIGHTNING_STRIKE_MIN_DURATION  0.4f
#define LIGHTNING_STRIKE_MAX_DURATION  0.8f
#define LIGHTNING_STRIKE_LOUD_CHANCE   0.3f
#define LIGHTNING_STRIKE_MEDIUM_CHANCE 0.75f
#define LIGHTNING_STRIKE_LOUD_LEVEL    3
#define LIGHTNING_STRIKE_MEDIUM_LEVEL  2
#define LIGHTNING_STRIKE_QUIET_LEVEL   1

// BW1W120 00691430 BW1M119 inlined
void UR_Lightning_CollectionData::ValidateAllTargets()
{
	for (UR_Lightning_CollectionData* data = List.First; data != NULL; data = data->Next)
	{
		for (long i = 0; i < data->Targets.Size; i++)
			data->Targets.Data[i].ValidateTarget();
	}
}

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

// BW1W120 006914b0 BW1M119 inlined
bool UR_Lightning::ModifyAtomCollection(AtomCollection* collection) const
{
	return ActualModify(collection);
}

// BW1W120 00692f30 BW1M119 inlined
void PSysGlobal::ClearObjectArcers()
{
	ObjectArcers.SetSize(0);
}

// BW1W120 00693650 BW1M119 01419b50
UR_LightningStrike::UR_LightningStrike(PersistentOwner* owner) : AtomCreateRule(owner) {}

// BW1W120 00693770 BW1M119 inlined
void PSysGlobal::ClearLightningStrikes()
{
	LightningStrikes.SetSize(0);
}

// BW1W120 00692f60 BW1M119 inlined
void UR_ObjectArcer::AtomData::ValidateTarget()
{
	if (Target.Pointer != NULL)
	{
		if (Target.Pointer->IsAvailable() == 1)
		{
			Target.GameTurnValidated = GGame::g_game->GetGameTurn();
		}
		else
		{
			Target.Pointer = NULL;
		}
	}
}

// BW1W120 00692ad0 BW1M119 inlined
void UR_ObjectArcer::ModifySubCollection(AtomCollection* collection, AtomData* data) const
{
	if (collection->Atoms.Count == 0)
	{
		CreateArc(collection);
	}
	UpdateArc(collection, data);
}

// BW1W120 00693350 BW1M119 inlined
void UR_ObjectArcer::PickArcPoints(AtomData* data) const
{
	long first = PSysManager::PSysRand(data->Points.Size);
	long second = PSysManager::PSysRand(data->Points.Size);
	data->Start = data->Points[first];
	data->StartTangent = data->Tangents[first];
	data->End = data->Points[second];
	data->EndTangent = data->Tangents[second];
}

// BW1W120 006933e0 BW1M119 010821b0
bool UR_ObjectArcer::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	while (ObjectArcers.Size != 0)
	{
		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* data;
		atom->GetModifierData(this, data);
		data->Target = ObjectArcers[ObjectArcers.Size - 1];
		ObjectArcers.Size--;
		data->ValidateTarget();
		SetUpArcPoints(data);
		if (data->Points.Size == 0)
		{
			collection->DeleteFromAtomList(atom);
		}
	}
	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		data->ValidateTarget();
		data->TicksUntilUpdate--;
		if (data->Target.Pointer == NULL)
		{
			collection->DeleteFromAtomList(atom);
		}
		else
		{
			if (data->TicksUntilUpdate < 0)
			{
				data->TicksUntilUpdate = PSysManager::PSysRand(AverageTicksPerUpdate);
				PickArcPoints(data);
			}
			if (atom->SubCollections.First == NULL)
			{
				return false;
			}
			ModifySubCollection(atom->SubCollections.First, data);
		}
	}
	return true;
}

// BW1W120 00693590 BW1M119 inlined
UR_ObjectArcer::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), TicksUntilUpdate(0)
{
	NumInstances++;
}

// BW1W120 006935e0 BW1M119 inlined
UR_ObjectArcer::AtomData::~AtomData()
{
	NumInstances--;
}

// BW1W120 00693a80 BW1M119 014199f0
void PSysGlobal::AddLightningStrike(const LHPoint& pos, float radius)
{
	if (ProcessLightningStrikes == 1)
	{
		LightningStrikeEntry strike;
		strike.Position = pos;
		strike.Radius = radius;
		LightningStrikes.PushBack(strike);
	}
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

// BW1W120 00693a00 BW1M119 inlined
UR_LightningStrike::AtomData::AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
{
	NumInstances++;
}

// BW1W120 00693a40 BW1M119 inlined
UR_LightningStrike::AtomData::~AtomData()
{
	NumInstances--;
}
