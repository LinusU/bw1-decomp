#include "GameTimeConstants.h"
#include "MapShieldInfo.h"
#include "SpellShield.h"

#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "GameOSFile.h"
#include "MagicInfo.h"
#include "MagicShield.h"
#include "PhysicalShield.h"
#include "PhysicsConstantsType.h" /* For PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD */
#include "SpellStormAndTornado.h"

GMapShieldInfo GMapShieldInfo::Infos[MAP_SHIELD_INFO_LAST];

uint32_t MagicShield::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_SHIELD;
}

uint32_t PhysicalShield::GetSaveType()
{
	return GAME_THING_TYPE_PHYSICAL_SHIELD;
}

bool PhysicalShield::GetAlwaysRemainsInPhysicsInternalSystem()
{
	return true;
}

SpellShield* SpellShield::IsSpellShield()
{
	return this;
}

float SpellShield::GetRadius()
{
	return Get2DRadius();
}

float SpellShield::Get2DRadius()
{
	return GetSpellMagnitude();
}

uint32_t SpellShield::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SHIELD;
}

char* SpellShield::GetDebugText()
{
	return "SpellShield:";
}

GMagicInfo* SpellShield::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

void SpellShield::CloseDown()
{
	SpellWithObjects::CloseDown();
}

MapShield::MapShield() : spell(NULL), SpellInfo(NULL)
{
	SetToZero();
}

void MapShield::SetToZero()
{
	spell = NULL;
	SpellInfo = NULL;
}

MagicShield::MagicShield() {}

PhysicalShield::PhysicalShield()
{
	SetToZero();
}

bool32_t MapShield::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

bool32_t MapShield::HandShouldFeelWithMeshIntersect()
{
	return false;
}

uint32_t MapShield::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

uint32_t MapShield::GetSaveType()
{
	return GAME_THING_TYPE_NONE;
}

GPlayer* MapShield::GetPlayer()
{
	if (spell != NULL)
	{
		return spell->GetPlayer();
	}
	return SingleMapFixed::GetPlayer();
}

bool32_t MapShield::CreatureMustAvoid(Creature* creature)
{
	if (creature != NULL && !creature->IsControlledByScript() && creature->GetPlayer() != GetPlayer())
	{
		return true;
	}
	return false;
}

MESH_LIST MapShield::GetMesh() const
{
	return MSH_S_SOLID_SHIELD;
}

float MapShield::GetTopPos()
{
	return 0.0f;
}

bool MapShield::ShouldPhysicsRaiseObjectUntilNotIntersectingThis(Object* object)
{
	return false;
}

bool32_t MapShield::CanBecomeAPhysicsObject()
{
	return false;
}

char* MapShield::GetDebugText()
{
	return "MapShield";
}

bool32_t MapShield::Load(GameOSFile& file)
{
	if (SingleMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&spell);
		file.ReadInfo((const GBaseInfo**)&SpellInfo);
		return true;
	}
	return false;
}

bool32_t MapShield::Save(GameOSFile& file)
{
	if (SingleMapFixed::Save(file))
	{
		file.WritePtr(spell);
		file.WriteInfo(SpellInfo);
		return true;
	}
	return false;
}

bool32_t MagicShield::Load(GameOSFile& file)
{
	return MapShield::Load(file) != false;
}

bool32_t MagicShield::Save(GameOSFile& file)
{
	return MapShield::Save(file) != false;
}

LH3DObject::ObjectType MagicShield::Get3DType()
{
	return Object::Get3DType();
}

void MagicShield::ProcessShield() {}

void MagicShield::DrawShield() {}

bool32_t MagicShield::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

bool MagicShield::InteractsWithPhysicsObjects()
{
	return false;
}

char* MagicShield::GetDebugText()
{
	return "MagicShield:";
}

LH3DObject::ObjectType PhysicalShield::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

float PhysicalShield::ApplyEffect(EffectValues& values, int param_2)
{
	return Object::ApplyEffect(values, param_2);
}

uint32_t PhysicalShield::DestroyedByEffect(GPlayer* player, float damage)
{
	return Object::DestroyedByEffect(player, damage);
}

void PhysicalShield::Draw() {}

bool PhysicalShield::InteractsWithPhysicsObjects()
{
	return true;
}

PHYSICS_CONSTANTS_TYPE PhysicalShield::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD;
}

char* PhysicalShield::GetDebugText()
{
	return "PhysicalShield:";
}

void MagicShield::Draw() {}

float SpellStormAndTornado::GetRadius()
{
	return Get2DRadius();
}

float SpellStormAndTornado::Get2DRadius()
{
	return GetSpellMagnitude();
}

uint32_t SpellStormAndTornado::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_STORM_AND_TORNADO;
}

char* SpellStormAndTornado::GetDebugText()
{
	return "SpellStormAndTornado:";
}
