#include "GameTimeConstants.h"
#include "MagicTree.h"
#include "Game.h"       /* For class GGame */
#include "GameOSFile.h" /* For class GameOSFile */
#include "Reaction.h"   /* For class Reaction */
#include "Player.h"
#include "Forest.h"
#include "SpellForest.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

uint32_t MagicTree::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TREE;
}

IMPRESSIVE_TYPE MagicTree::GetImpressiveType()
{
	return IMPRESSIVE_TYPE_MAGIC_TREE;
}

char* MagicTree::GetDebugText()
{
	return "MagicTree:";
}

bool32_t MagicTree::Load(GameOSFile& file)
{
	if (Tree::Load(file))
	{
		file.ReadIt(PlayerNumber);
		file.ReadIt(field_0x70);
		return true;
	}
	return false;
}

bool32_t MagicTree::Save(GameOSFile& file)
{
	if (Tree::Save(file))
	{
		file.WriteIt(PlayerNumber);
		file.WriteIt(field_0x70);
		return true;
	}
	return false;
}

#define MAGIC_TREE_ALLOCATION_LINE               39
#define MAGIC_TREE_TARGET_SCALE                  1.0f
#define MAGIC_TREE_DEFAULT_WOOD_VALUE_MULTIPLIER 1.0f

// BW1W120 005fcec0 BW1M119 013baa90
MagicTree::MagicTree()
{
	PlayerNumber = 0;
	WoodValueMultiplier = MAGIC_TREE_DEFAULT_WOOD_VALUE_MULTIPLIER;
}

// BW1W120 005fcf50 BW1M119 013ba920
MagicTree::MagicTree(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest, float y_angle,
                     float scale, float wood_value_multiplier)
	: Tree(coords, info, forest, MAGIC_TREE_TARGET_SCALE, y_angle, scale)
{
	PlayerNumber = 0;
	WoodValueMultiplier = MAGIC_TREE_DEFAULT_WOOD_VALUE_MULTIPLIER;
	Magic = true;
	WoodValueMultiplier = wood_value_multiplier;
	GPlayer* player = spell != NULL ? spell->GetPlayer() : GGame::g_game->MyPlayer();
	PlayerNumber = player->GetPlayerNumber();
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), false);
}

// BW1W120 005fcf30 BW1M119 013ba1f0
MagicTree::~MagicTree() {}

MagicTree* MagicTree::Create(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest,
                             float y_angle, float scale, float wood_value_multiplier)
{
	MagicTree* tree = NEW(39) MagicTree(coords, spell, info, forest, y_angle, scale, wood_value_multiplier);
	if (tree != NULL)
	{
		tree->CallVirtualFunctionsForCreation(coords);
	}
	return tree;
}

GPlayer* MagicTree::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
}

// BW1W120 005fd0c0 BW1M119 013ba670
float MagicTree::GetWoodValueMultiplier()
{
	return WoodValueMultiplier;
}

// The forest of the spell goes once its last tree has.
// BW1W120 005fd070 BW1M119 013ba6b0
void MagicTree::ToBeDeleted(int delete_now)
{
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	Forest* treeForest = forest;
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	Tree::ToBeDeleted(delete_now);
	if (treeForest != NULL && treeForest->IsAvailable() == true &&
	    treeForest->Trees1.GetSize() + treeForest->Trees0.GetSize() == 0)
	{
		treeForest->ToBeDeleted(delete_now);
		forest = NULL;
	}
}

void MagicTree::StartOnFire()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_TREE);
}

void MagicTree::EndOnFire()
{
	if (!(GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP))
	{
		Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), false);
	}
}
