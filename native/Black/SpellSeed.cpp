// Native, non-matching implementations of the SpellSeed functions that upstream has not decompiled yet.
#include <Black/Alignment.h>
#include <Black/Game3DObject.h>
#include <Black/GJUtils.h>
#include <Black/MagicFlockFlyingInfo.h>
#include <Black/MagicInfo.h>
#include <Black/Player.h>
#include <Black/SpellSeed.h>

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>     /* For LH3DMesh::GetPackedMesh */

// BW1W120 00728450 BW1M119 015344f0
void SpellSeed::ReplaceMeshGivenSeedType(SPELL_SEED_TYPE type, Game3DObject* object, GPlayer* player)
{
	if (type == SPELL_SEED_TYPE_FOOD ||
	    (type >= SPELL_SEED_TYPE_CREATURE_SPELL_FREEZE && type <= SPELL_SEED_TYPE_CREATURE_SPELL_ITCHY))
	{
		object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
	}
	else if (type == SPELL_SEED_TYPE_BEAM_EXPLOSION)
	{
		MaterialProperties props;
		props.Additive = true;
		props.AlphaBlend = false;
		props.cull = false;
		props.ApplyToMesh = true;
		props.Transparent = true;
		GJUtils::SetMaterialProperties(object->GetMesh(), props);
		object->SetNeedSorting(true);
	}
	else if (type == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		GMagicFlockFlyingInfo* info = dynamic_cast<GMagicFlockFlyingInfo*>(GMagicInfo::Infos[MAGIC_TYPE_FLOCK_FLYING]);
		if (info != NULL)
		{
			float alignment = player != NULL ? player->alignment->Value : 0.0f;
			object->SetMesh(LH3DMesh::GetPackedMesh(info->GetMeshFromAlignment(alignment)), NULL, NULL);
		}
	}
}

#include <Black/Game.h>
#include <Black/HelpProfile.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/MagicEffectInfo.h>
#include <Black/Spell.h>
#include <Black/SpellSeedInfo.h>
#include <Black/WorshipSpellIcon.h>

// BW1W120 00727f20 BW1M119 01535290
SpellSeed::SpellSeed()
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
}

// BW1W120 00727ff0 BW1M119 01535110
SpellSeed::SpellSeed(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status, POWER_UP_TYPE power_up,
                     float scale)
	: Object(coords, icon->seed_info.Get())
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	if (icon != NULL)
	{
		Icon = icon;
		SeedInfo = icon->seed_info.Get();
		Status = status;
		icon->AddSpell(this);
		Creator = icon;
	}
	SetScale(icon->GetScale() * GetSpellSeedInfo()->DrawScale);
}

// BW1W120 007280a0 BW1M119 01534f40
SpellSeed::SpellSeed(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                     POWER_UP_TYPE power_up, float scale)
	: Object(coords, info)
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	Icon = NULL;
	SeedInfo = info;
	Status = status;
	Creator = status->GetPlayer();
	StoredSpellMagnitude = 0.0f;
	StoredSpellLife = 0.0f;
	field_0x78 = 0.0f;
	ChantStore = 0.0f;
	StoredMaxObjectsToCreate = -1;
	SetScale(GetSpellSeedInfo()->DrawScale);
}

// BW1W120 00727fc0 BW1M119 01535320
SpellSeed::~SpellSeed() {}

// BW1W120 00728140 BW1M119 01534eb0
void SpellSeed::SetToZero()
{
	PowerUp = POWER_UP_TYPE_NONE;
	RecastAllowed = false;
	field_0x71 = 0;
	SpellSeedFlags = 0;
	SpellLink = NULL;
	PSysPower = 1.0f;
	DurationMultiplier = 1.0f;
	DrawnInHand = false;
	HandFrames = 0;
	SelectedMagicType = MAGIC_TYPE_NONE;
	field_0x72 = false;
	StoredSpellMagnitude = 0.0f;
	StoredSpellLife = 0.0f;
	field_0x78 = 0.0f;
	ChantStore = 0.0f;
	StoredMaxObjectsToCreate = 0;
}

// BW1W120 007282a0 BW1M119 01534a60
SpellSeed* SpellSeed::Create(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(189) SpellSeed(coords, icon, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

// BW1W120 00728300 BW1M119 01534940
SpellSeed* SpellSeed::Create(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(202) SpellSeed(coords, info, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

// BW1W120 007281d0 BW1M119 01534d70
void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon = NULL;
}

// BW1W120 007281c0 BW1M119 01534de0
void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

// BW1W120 007281a0 BW1M119 inlined
void SpellSeed::SetSpellLink(Spell* spell)
{
	SpellLink = spell;
	if (spell != NULL)
	{
		RecastAllowed = true;
	}
}

// BW1W120 00728200 BW1M119 01534c10
void SpellSeed::ClearSpellLink()
{
	Spell* spell = SpellLink.Get();
	if (spell == NULL)
	{
		return;
	}
	GMagicInfo* info = spell->GetMagicInfo();
	if (info != NULL && info->ImmersionEnabled && GetInterfaceStatus() == GGame::g_game->MyInterface()->status)
	{
		GGame::g_game->MyInterface()->StopImmersion(info->ImmersionEffect);
	}
	SpellLink = NULL;
	if (spell->SpellSeedLink == this)
	{
		spell->ClearSpellSeedLink();
		spell->CloseDown();
	}
	else
	{
		spell->CloseParticleSystem();
	}
}

// BW1W120 00728280 BW1M119 01534b90
void SpellSeed::ToBeDeleted(bool32_t delete_now)
{
	ClearSpellIconLink();
	ClearSpellLink();
	Object::ToBeDeleted(delete_now);
}

// BW1W120 00729800 BW1M119 01531b60
GPlayer* SpellSeed::GetPlayer() const
{
	if (Status == NULL)
	{
		return NULL;
	}
	return Status->GetPlayer();
}

// BW1W120 00729810 BW1M119 01531b20
GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return Status;
}

// BW1W120 00729a70 BW1M119 01531480
SPELL_SEED_TYPE SpellSeed::GetSeedType() const
{
	return GSpellSeedInfo::GetTypeFromInfo(GetSpellSeedInfo());
}
