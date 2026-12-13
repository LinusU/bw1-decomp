#include "GameTimeConstants.h"
#include "SpellSeed.h"

#include <chlasm/AllMeshes.h>     /* For MSH_DUMMY */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "OneOffSpellSeed.h"
#include "SpellSeedInfo.h"
#include "WorshipSpellIcon.h"

SpellSeed* SpellSeed::IsSpellSeed()
{
	return this;
}

uint32_t SpellSeed::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED;
}

void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon.Clear();
}

float SpellSeed::GetHoldLoweringMultiplier()
{
	return ((const GSpellSeedInfo*)info)->HoldLoweringMultiplier;
}

float SpellSeed::GetHoldRadius()
{
	const GSpellSeedInfo* seedInfo = (const GSpellSeedInfo*)info;
	return seedInfo->HoldRadius * GetScale();
}

float SpellSeed::GetHoldYRotate()
{
	return ((const GSpellSeedInfo*)info)->HoldYRotate;
}

HOLD_TYPE SpellSeed::GetHoldType()
{
	if (!DrawnInHand)
	{
		return HOLD_TYPE_MAGIC;
	}
	return ((const GSpellSeedInfo*)info)->HoldType;
}

bool SpellSeed::IsDrawAtGraspPos()
{
	return ((const GSpellSeedInfo*)info)->DrawAtGraspPos == true;
}

bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand() != false;
}

WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() != NULL)
	{
		return Icon->GetWorshipSite();
	}
	return NULL;
}

void SpellSeed::InsertMapObject() {}

void SpellSeed::RemoveMapObject() {}

uint32_t SpellSeed::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_SPELL_SEED;
}

uint32_t SpellSeed::GetOrigin()
{
	return OBJECT_ORIGIN_MAGIC;
}

uint32_t SpellSeed::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t SpellSeed::HandShouldFeelWithMeshIntersect()
{
	return false;
}

bool SpellSeed::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t SpellSeed::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

unsigned int SpellSeed::IsInterfacePowerUpWhenInHand() const
{
	return true;
}

float SpellSeed::GetPSysPower() const
{
	return PSysPower;
}

bool32_t OneOffSpellSeed::IsEffectReceiver(EffectValues* values)
{
	return false;
}

uint32_t OneOffSpellSeed::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

MESH_LIST OneOffSpellSeed::GetMesh() const
{
	return MSH_DUMMY;
}

PHYSICS_CONSTANTS_TYPE OneOffSpellSeed::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ONE_OFF_SPELL;
}

uint32_t OneOffSpellSeed::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}
