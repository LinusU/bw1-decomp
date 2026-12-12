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

// BW1W120 006914b0 BW1M119 inlined
bool UR_Lightning::ModifyAtomCollection(AtomCollection* collection) const
{
	return ActualModify(collection);
}

