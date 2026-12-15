#include "GameTimeConstants.h"
#include "SpellDispenser.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "AbodeInfo.h"
#include "Game.h"
#include "Interface.h"
#include "MagicInfo.h"
#include "OneOffSpellSeed.h"
#include "ParticleContainer.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "Player.h"
#include "SpellSeedInfo.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define SPELL_DISPENSER_ALLOCATION_LINE           0x47
#define SPELL_DISPENSER_PARTICLE_TYPE             ((PARTICLE_TYPE)0x90)
#define SPELL_DISPENSER_SEED_HEIGHT_FRACTION      1.2f
#define SPELL_DISPENSER_COLLISION_HEIGHT_FRACTION 0.8f
#define SPELL_DISPENSER_COLLISION_RADIUS_SCALE    1.5f
#define SPELL_DISPENSER_TOUCHING_EPSILON          0.001f
#define SPELL_DISPENSER_SEED_SCALE                1.0f
#define SPELL_DISPENSER_SEED_SPOT_VISUAL_SCALE    1.0f
#define SPELL_DISPENSER_SEED_SPOT_VISUAL          ((SPOT_VISUAL_TYPE)9)

// The town given, or else the first town of the first player.
static Town* GetOwningTown(Town* town)
{
	if (town == NULL)
	{
		return GGame::g_game->GetPlayer(0u)->towns.head;
	}
	return town;
}

SpellDispenser::SpellDispenser()
	: Abode(), OneOffSeed(NULL), ProduceCounter(0), DispensedMagicType(MAGIC_TYPE_NONE), ParticleSystem(NULL)
{
}

bool32_t SpellDispenser::IsActive() const
{
	return Active;
}

bool32_t SpellDispenser::IsSpellDispenser()
{
	return true;
}

uint32_t SpellDispenser::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_DISPENSER;
}

// BW1W120 00722700 BW1M119 01522080
SpellDispenser::~SpellDispenser() {}

// BW1W120 00722730 BW1M119 01523450
SpellDispenser::SpellDispenser(const MapCoords& coords, const GAbodeInfo* abode_info, Town* town, float y_angle,
                               float scale, float food, int wood)
	: Abode(coords, abode_info, GetOwningTown(town), y_angle, scale, food, wood), OneOffSeed(NULL), ProduceCounter(0),
	  DispensedMagicType(MAGIC_TYPE_NONE), ParticleSystem(NULL)
{
	ProduceEvery = (uint32_t)abode_info->TimeEachMobileObjectTakesToProduce;
	if (ProduceEvery == 0)
	{
		SetActive(false);
	}
}

// BW1W120 007227d0 BW1M119 01523220
void SpellDispenser::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(coords);
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	LHPoint position = coords.GetLHPoint();
	position.y = LH3DIsland::GetAltitude(position);
	LHPoint velocity(0.0f, 0.0f, 0.0f);
	ParticleSystem = PSysInterface::Create(NULL, SPELL_DISPENSER_PARTICLE_TYPE, position, velocity, 1.0f,
	                                       PSysInterface::NET_GAME_TYPE_LOCAL);
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetPlayer(GetPlayer());
	}
}

// BW1W120 007228a0 BW1M119 01523180
void SpellDispenser::ToBeDeleted(int delete_now)
{
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	Abode::ToBeDeleted(delete_now);
}

// BW1W120 007228d0 BW1M119 01523040
SpellDispenser* SpellDispenser::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                       float scale, float food, int wood)
{
	SpellDispenser* dispenser =
		NEW(SPELL_DISPENSER_ALLOCATION_LINE) SpellDispenser(coords, info, town, y_angle, scale, food, wood);
	if (dispenser != NULL)
	{
		dispenser->CallVirtualFunctionsForCreation(coords);
		dispenser->MakeFunctional();
	}
	return dispenser;
}

// BW1W120 00722940 BW1M119 01522e70
void SpellDispenser::Draw()
{
	if (IsDrawBuilding() && GetPercentForDrawBuilding() <= 0.0f)
	{
		MultiMapFixed::Draw();
		return;
	}
	if (ParticleSystem != NULL)
	{
		PSysProcessInfo processInfo;
		ParticleSystem->Process(processInfo, LH3DTech::g_game_time_inc);
		ParticleSystem->Draw(1.0f, true);
	}
	LHPoint position = Pos.GetLHPoint();
	position.y += GetHeight() * SPELL_DISPENSER_COLLISION_HEIGHT_FRACTION;
	GInterface::SendInvisibleDrawCollision(this, &position, Get2DRadius() * SPELL_DISPENSER_COLLISION_RADIUS_SCALE);
	MultiMapFixed::Draw();
}

// While its seed is still lying on the dispenser nothing more is produced; once the seed is taken away the count
// starts over.
// BW1W120 00722a70 BW1M119 01522d30
uint32_t SpellDispenser::Process()
{
	Abode::Process();
	if (OneOffSeed != NULL)
	{
		if (OneOffSeed->IsAvailable() && IsTouching((Object*)OneOffSeed, SPELL_DISPENSER_TOUCHING_EPSILON))
		{
			return 1;
		}
		OneOffSeed = NULL;
		ProduceCounter = 0;
		return 1;
	}
	if (IsActive() && DispensedMagicType != MAGIC_TYPE_NONE && IsBuilt() && IsRepaired())
	{
		ProduceCounter++;
		if (ProduceCounter >= ProduceEvery)
		{
			CreateOneOffSpellSeed();
		}
	}
	return 1;
}

// BW1W120 00722b20 BW1M119 01522ce0
GMagicInfo* SpellDispenser::GetMagicInfoProduced()
{
	return GMagicInfo::Infos[DispensedMagicType];
}

// The seed is put on top of the dispenser.
// BW1W120 00722b80 BW1M119 01522c40
void SpellDispenser::CreateOneOffSpellSeed()
{
	GSpellSeedInfo* seedInfo = GetMagicInfoProduced()->GetSpellSeedInfo();
	SPELL_SEED_TYPE seedType = GSpellSeedInfo::GetTypeFromInfo(seedInfo);
	POWER_UP_TYPE   powerUp = seedInfo->GetPowerUpFromMagicType(DispensedMagicType);

	MapCoords seedPos = Pos;
	seedPos.altitude += GetHeight() * SPELL_DISPENSER_SEED_HEIGHT_FRACTION;
	OneOffSeed = OneOffSpellSeed::Create(seedPos, seedType, powerUp, SPELL_DISPENSER_SEED_SCALE);
	if (OneOffSeed != NULL)
	{
		GParticleContainer::CreateSpotVisual(Pos, SPELL_DISPENSER_SEED_SPOT_VISUAL,
		                                     SPELL_DISPENSER_SEED_SPOT_VISUAL_SCALE, NULL);
		ProduceCounter = 0;
	}
}


SCRIPT_OBJECT_TYPE SpellDispenser::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SPELL_DISPENSER;
}

bool32_t SpellDispenser::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&OneOffSeed);
		file.ReadIt(ProduceCounter);
		file.ReadIt(ProduceEvery);
		file.ReadIt(Active);
		file.ReadIt(DispensedMagicType);
		return true;
	}
	return false;
}

bool32_t SpellDispenser::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(OneOffSeed);
		file.WriteIt(ProduceCounter);
		file.WriteIt(ProduceEvery);
		file.WriteIt(Active);
		file.WriteIt(DispensedMagicType);
		return true;
	}
	return false;
}

char* SpellDispenser::GetDebugText()
{
	return (char*)info->DebugString;
}

bool32_t SpellDispenser::IsSpellSeedReturnPoint() const
{
	return true;
}

// BW1W120 00723030 BW1M119 01522220
void SpellDispenser::SetActive(bool32_t active)
{
	Active = active;
	if (active)
	{
		CreateOneOffSpellSeed();
	}
}
