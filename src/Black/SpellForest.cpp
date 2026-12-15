#include "GameTimeConstants.h"
#include "SpellForest.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Forest.h"
#include "Game.h"
#include "MagicEffectInfo.h"
#include "MagicForestInfo.h"
#include "MagicTree.h"
#include "Rand.h"
#include "SpellEventInfo.h"
#include "Terrain.h"
#include "TerrainMaterialInfo.h"
#include "TreeInfo.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <math.h>

#define SPELL_FOREST_TREE_RING_RAND_LINE        99
#define SPELL_FOREST_RANDOM_TREE_RAND_LINE      63
#define SPELL_FOREST_ALLOCATION_LINE            91
#define SPELL_FOREST_RADIUS                     11.0f
#define SPELL_FOREST_INNER_RADIUS               2.0f
#define SPELL_FOREST_TURNS_PER_TREE_RING        1.3076923f
#define SPELL_FOREST_MAP_UNITS_PER_METRE        6553.6f
#define SPELL_FOREST_NO_FOREST_SEED_ALTITUDE    (-5.0f)
#define SPELL_FOREST_SCALE_FALLOFF_PER_RADIUS   0.5f
#define SPELL_FOREST_TREES_PER_TERRAIN_MATERIAL 4
#define SPELL_FOREST_PROCESS_RESULT_RUNNING     1
#define SPELL_FOREST_PROCESS_RESULT_FINISHED    5

void SpellForest::SetToZero()
{
	TreeAdded = false;
}

// The forest goes with the spell.
// BW1W120 00725500 BW1M119 01528af0
void SpellForest::ToBeDeleted(int delete_now)
{
	if (MagicForest.Get() != NULL && !(MagicForest->Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest->ToBeDeleted(false);
		MagicForest = NULL;
	}
	Spell::ToBeDeleted(delete_now);
}


int SpellForest::InitWithPos(GameThing* game_thing, const MapCoords& coords, SpellCastData* cast_data,
                             const PSysProcessInfo& process_info)
{
	return Spell::InitWithPos(game_thing, coords, cast_data, process_info);
}

// BW1W120 00725560 BW1M119 01528a20
float SpellForest::GetForestRadius()
{
	return SPELL_FOREST_RADIUS;
}

// BW1W120 00725570 BW1M119 015289d0
float SpellForest::GetForestInnerRadius()
{
	return SPELL_FOREST_INNER_RADIUS;
}

// BW1W120 00725580 BW1M119 01528920
const GTreeInfo* SpellForest::GetRandomTreeInfo(const MapCoords& coords)
{
	GTerrainMaterialInfo* material = Terrain::GetMaterialInfo((uint16_t)coords.CellX, (uint16_t)coords.CellZ);
	uint32_t choice = GAME_RAND(SPELL_FOREST_RANDOM_TREE_RAND_LINE, SPELL_FOREST_TREES_PER_TERRAIN_MATERIAL);
	return &GTreeInfo::Infos[material->TreeInfoIndices[choice]];
}

// The trees grow smaller the further they are from where the spell was cast.
// BW1W120 007255c0 BW1M119 01528890
float SpellForest::GetMaxSizeFromPos(const MapCoords& coords)
{
	float distance = GUtils::GetDistanceInMetres(coords, StartPos) * SPELL_FOREST_SCALE_FALLOFF_PER_RADIUS;
	return 1.0f - distance / GetForestRadius();
}

// BW1W120 00725600 BW1M119 015286c0
Tree* SpellForest::AddTree(const MapCoords& coords, const GTreeInfo* info)
{
	if (MagicForest.Get() == NULL)
	{
		Forest* forest = NEW(SPELL_FOREST_ALLOCATION_LINE) Forest(coords, 0);
		if (forest == NULL)
		{
			return NULL;
		}
		forest->owner = creator != NULL ? creator->GetPlayer() : NULL;
		MagicForest = forest;
		TreeAdded = true;
	}
	float      angle = GAME_FLOAT_RAND(SPELL_FOREST_TREE_RING_RAND_LINE, TWO_PI);
	MagicTree* tree = MagicTree::Create(coords, this, info, MagicForest.Get(), angle, 0.0f,
	                                    GetTribalPower() * GetMagicInfo()->WoodValueMultiplier);
	if (tree != NULL)
	{
		tree->TargetScale = GetMaxSizeFromPos(coords);
	}
	return tree;
}

// BW1W120 007256c0 BW1M119 01528640
void SpellForest::SetMaxObjectsToCreate(int count)
{
	MaxObjects = count;
	if (count == -1)
	{
		MaxObjects = GetMagicInfo()->MaxTrees;
	}
}

// BW1W120 007256f0 BW1M119 01528560
int SpellForest::GetMaxObjectsToCreate()
{
	int count = GetMagicInfo()->MaxTrees;
	if (MagicForest.Get() != NULL)
	{
		count = MagicForest->Trees1.GetSize() + MagicForest->Trees0.GetSize();
	}
	else if (TreeAdded)
	{
		count = 0;
	}
	return count < MaxObjects ? count : (int)MaxObjects;
}

// BW1W120 00725730 BW1M119 015284e0
bool SpellForest::HasEnoughChantsAndLifeForRecast()
{
	return GetMaxObjectsToCreate() > 0;
}

// BW1W120 00725750 BW1M119 01528420
void SpellForest::AdjustSpellSeedPos(MapCoords* pos)
{
	if (MagicForest.Get() != NULL)
	{
		float highest = MagicForest->GetHeightHighestTree();
		pos->altitude = pos->altitude > highest ? pos->altitude : highest;
	}
	else
	{
		pos->altitude = SPELL_FOREST_NO_FOREST_SEED_ALTITUDE;
	}
}

// How many trees the spell can afford to have in the forest, which is none once it has run out of strength.
// BW1W120 00725790 BW1M119 01528340
int SpellForest::GetTreesWeCanAfford()
{
	float strength = GetSpellStrength() > 0.0f ? 1.0f : 0.0f;
	int   trees = MaxObjects != -1 ? (int)MaxObjects : GetMagicInfo()->MaxTrees;
	return (int)((float)trees * strength);
}

// BW1W120 00725800 BW1M119 01528270
bool32_t SpellForest::CanWeAffordANewTree()
{
	uint32_t affordable = (uint32_t)GetTreesWeCanAfford();
	if (MagicForest.Get() != NULL)
	{
		return MagicForest->Trees1.GetSize() + MagicForest->Trees0.GetSize() < affordable;
	}
	return affordable != 0;
}

// Plants the trees of the forest in a spiral around the spot where the spell was cast, tightest at the centre.
// BW1W120 00725830 BW1M119 01527fe0
bool32_t SpellForest::SpellEvent(const SpellEventInfo& info)
{
	if (info.Type == SPELL_EVENT_TYPE_START || MagicForest.Get() != NULL)
	{
		return true;
	}
	if (ApplyDefaultSpellEffect(info) != true)
	{
		return true;
	}
	int   trees = GetTreesWeCanAfford();
	float treeStep = 1.0f;
	if (trees > 1)
	{
		treeStep = 1.0f / ((float)trees - 1.0f);
	}
	LHPoint centre = StartPos.GetLHPoint();
	float   totalAngle = (float)trees * SPELL_FOREST_TURNS_PER_TREE_RING * TWO_PI;
	for (int tree = 0; tree < trees; tree++)
	{
		float     progress = (float)tree * treeStep;
		float     distance = GetForestInnerRadius() + (GetForestRadius() - GetForestInnerRadius()) *
		                                                  sqrtf(1.0f - (1.0f - progress) * (1.0f - progress));
		float     angle = progress * totalAngle;
		float     x = centre.x + cosf(angle) * distance;
		float     z = centre.z + sinf(angle) * distance;
		MapCoords pos;
		pos.x = (int32_t)(x * SPELL_FOREST_MAP_UNITS_PER_METRE);
		pos.z = (int32_t)(z * SPELL_FOREST_MAP_UNITS_PER_METRE);
		pos.altitude = 0.0f;
		if (ValidPlaceForTree(pos) && CanWeAffordANewTree())
		{
			AddTree(pos, GetRandomTreeInfo(StartPos));
		}
	}
	return true;
}

// BW1W120 007259c0 BW1M119 01527f80
uint32_t SpellForest::Process()
{
	float strength = CoreProcess();
	return ProcessTrees(strength);
}

// BW1W120 007259e0 BW1M119 01527e90
float SpellForest::CalculateCostToMaintain()
{
	GMagicEffectInfo* effectInfo = GetMagicEffectInfo();
	float             cost = Spell::CalculateCostToMaintain();
	if (MagicForest.Get() != NULL)
	{
		cost += (float)(MagicForest->Trees1.GetSize() + MagicForest->Trees0.GetSize()) * effectInfo->CostPerEvent;
	}
	return cost;
}

// BW1W120 00725a20 BW1M119 01527e40
GMagicForestInfo* SpellForest::GetMagicInfo() const
{
	return static_cast<GMagicForestInfo*>(Spell::GetMagicInfo());
}

// Keeps the forest as big as the spell can afford, by growing its trees or letting some of them decay.
// BW1W120 00725a30 BW1M119 01527cc0
uint32_t SpellForest::ProcessTrees(float strength)
{
	if (MagicForest.Get() != NULL && (MagicForest->Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest = NULL;
		CloseDown();
	}
	if (MagicForest.Get() == NULL)
	{
		return ParticleSystem != NULL ? SPELL_FOREST_PROCESS_RESULT_RUNNING : SPELL_FOREST_PROCESS_RESULT_FINISHED;
	}
	uint32_t affordable = (uint32_t)GetTreesWeCanAfford();
	uint32_t trees = MagicForest->Trees1.GetSize() + MagicForest->Trees0.GetSize();
	if (affordable < trees)
	{
		DecayTrees(trees - affordable);
	}
	else
	{
		GrowAllTrees();
	}
	return SPELL_FOREST_PROCESS_RESULT_RUNNING;
}

// BW1W120 00725ad0 BW1M119 01527c10
void SpellForest::GrowAllTrees()
{
	Forest* forest = MagicForest.Get();
	forest->GrowTrees(forest->Trees1.GetSize() + forest->Trees0.GetSize(), GetMagicInfo()->GrowAmount);
}

// BW1W120 00725b00 BW1M119 01527b40
void SpellForest::DecayTrees(long count)
{
	MagicForest->DecayTrees(count, GetMagicInfo()->DecayAmount);
}

// BW1W120 00725c50 BW1M119 01527aa0
bool32_t SpellForest::ValidPlaceForTree(const MapCoords& coords)
{
	return coords.InBounds() && coords.IsLand() && !coords.IsFixed();
}


bool32_t SpellForest::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(TreeAdded);
		file.ReadPtr((GameThing**)&MagicForest);
		file.ReadIt(MaxObjects);
		return true;
	}
	return false;
}

bool32_t SpellForest::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(TreeAdded);
		file.WritePtr(MagicForest.Get());
		file.WriteIt(MaxObjects);
		return true;
	}
	return false;
}
