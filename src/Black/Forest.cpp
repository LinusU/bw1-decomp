#include "GameTimeConstants.h"
#include "Forest.h"
#include "ForestInfo.h"

#include "FootpathLink.h"       /* For FootpathLink */
#include "Game.h"               /* For GGame */
#include "Town.h"               /* For Town */
#include <Black/GameOSFile.h>
#include <Black/Rand.h>
#include <Black/Utils.h>

// BW1W120 00bea238
uint32_t Forest::NextID = 1;

#define FOREST_FOOTPATH_LINK_ALLOCATION_LINE 579
#define FOREST_PROCESS_RAND_LINE             166
#define FOREST_PICK_TREE_RAND_LINE           191
#define FOREST_TREE_ANGLE_RAND_LINE          212
#define FOREST_TREE_RADIUS_RAND_LINE         215
#define FOREST_TREE_CREATE_RAND_LINE         222

// Grows a tree next to one picked from the half of the forest nearest its centre.
// BW1W120 00539fd0 BW1M119 inlined
static Tree* GrowTreeNearCentre(Forest* forest);

// A forest without trees removes itself once this many turns have passed.
static const uint16_t FOREST_EMPTY_LIFETIME = 2000;

static const uint16_t FOREST_EMPTY_DELETE_BELOW = 2;

// The creation roll must beat this offset, so a forest cannot grow trees immediately.
static const float FOREST_TREE_CREATION_ROLL_OFFSET = 2000.0f;

static const float FOREST_TREE_CREATION_ROLL_SCALE = 1000.0f;

static const float FOREST_TREE_CREATION_RATE_PER_TREE = 0.05f;

static const float FOREST_TREE_CREATION_MAX_RATE = 1.0f;

static const float FOREST_TREE_CREATION_TURNS_PER_UNIT = 1.0f / 300.0f;

// Trees are tried on rings around the forest, each ring a step further round the circle.
static const float    FOREST_TREE_RING_COUNT = 4.5f;

static const float    FOREST_TREE_ATTEMPTS_PER_RING = 5.0f;

static const float    FOREST_TREE_RING_ANGLE_STEP = TWO_PI / 32.0f;

static const uint32_t FOREST_TREE_RADIUS_RANGE = 5;

static const uint32_t FOREST_TREE_MIN_RADIUS = 5;

static const uint32_t FOREST_TREE_RADIUS_STEP = 2;

static const uint32_t FOREST_TREE_RADIUS_WRAP = 10;

static const float    FOREST_TREE_START_SCALE = 0.1f;

static const float    FOREST_TREE_TARGET_SCALE_RANGE = 0.4f;

static const float    FOREST_TREE_MIN_TARGET_SCALE = 0.8f;

static const float    FOREST_LAIR_DESIRE_THRESHOLD = -0.9f;

// Game turn on which a forest last grew a tree.
// BW1W120 00cd04c8
static uint32_t LastTreeCreationTurn;

// Trees still growing are kept apart from the full grown ones.
static bool IsYoungTree(Tree* tree)
{
	return tree->Growing && tree->GetScale() < tree->TargetScale;
}

static void SaveTrees(GameOSFile& file, LHOrderedLinkedList<SortTreesOnDistanceFromForest>& trees)
{
	file.WriteIt(trees.GetSizeRef());
	uint32_t written = 0;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = trees.GetHead(); node != NULL; node = node->next)
	{
		written++;
		if (written > trees.GetSize())
		{
			GameOSFile::WriteEnabled = false;
			break;
		}
		file.WritePtr(node->data);
	}
}

static void LoadTrees(GameOSFile& file, LHOrderedLinkedList<SortTreesOnDistanceFromForest>& trees)
{
	int count = 0;
	file.ReadIt(count);
	for (; count > 0; count--)
	{
		Tree* tree = NULL;
		file.ReadPtr((GameThing**)&tree);
		trees.Insert((SortTreesOnDistanceFromForest*)tree);
	}
}

uint32_t Forest::GetSaveType()
{
	return GAME_THING_TYPE_FOREST;
}

uint32_t Forest::GetCreatureBeliefType()
{
	return 1;
}

uint32_t Forest::GetCreatureBeliefListType()
{
	return 0;
}

bool32_t Forest::IsSuitableForCreatureActivity()
{
	return true;
}

bool32_t Forest::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Forest::IsForest()
{
	return true;
}

bool32_t Forest::IsFootpathLink()
{
	return true;
}

uint32_t Forest::GetNearestPathTo(const MapCoords& param_1, float param_2, int param_3)
{
	return 0;
}

void Forest::UseFootpathIfNecessary(Living* living, const MapCoords& coords, unsigned char state)
{
	if (GetFootpathLink() != NULL)
	{
		GetFootpathLink()->UseFootpathIfNecessary(living, coords, state, this);
		return;
	}
	GameThingWithPos::UseFootpathIfNecessary(living, coords, state);
}

void Forest::RemoveForestFromTowns(Forest* forest)
{
	for (LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		node->payload->RemoveForest(forest);
	}
}

char* Forest::GetDebugText()
{
	return "Forest:";
}

const char* Forest::GetText()
{
	return "Forest";
}

// BW1W120 00539a60 BW1M119 010f8830
bool32_t Forest::IsFunctional()
{
	return IsAvailable() == 1 && Trees1.GetSize() + Trees0.GetSize() != 0;
}

// BW1W120 00cd04a8
GForestInfo Forest::ContainerInfo;

// BW1W120 005399c0 BW1M119 010fbc00
GForestInfo::~GForestInfo() {}

// BW1W120 00539af0 BW1M119 010f8ae0
GFootpathLink* Forest::GetFootpathLink()
{
	return FootpathLink;
}

// BW1W120 00539b20 BW1M119 010f8680
Forest::~Forest() {}

// BW1W120 00539bd0 BW1M119 010fb8f0
Forest::Forest(const MapCoords& coords, uint32_t forest_id) : Container(coords, &ContainerInfo, NULL)
{
	FootpathLink = NULL;
	EmptyCountdown = 0;
	TreeCreationTimer = 0;
	BigForestObject = NULL;
	IsScenic = false;
	if (forest_id == 0)
	{
		id = NextID;
		NextID++;
	}
	else
	{
		id = forest_id;
		if (NextID < forest_id)
		{
			NextID = forest_id + 1;
		}
	}
	GGame::g_game->GameLists.forests.AddToFirst(this);
}

// BW1W120 00539c60 BW1M119 010fb5d0
void Forest::ToBeDeleted(int param_1)
{
	while (Trees0.GetHead() != NULL)
	{
		SortTreesOnDistanceFromForest* tree = Trees0.GetHead()->GetData();
		Trees0.Remove(tree);
		tree->ToBeDeleted(0);
	}
	while (Trees1.GetHead() != NULL)
	{
		SortTreesOnDistanceFromForest* tree = Trees1.GetHead()->GetData();
		Trees1.Remove(tree);
		tree->ToBeDeleted(0);
	}
	GGame::g_game->GameLists.forests.Remove(this);
	RemoveForestFromTowns(this);
	GameThingWithPos::ToBeDeleted(param_1);
}

// BW1W120 00539d70 BW1M119 01027fe0
void Forest::ProcessForests()
{
	FOREACH_LH_LIST_HEAD_SAFE(Forest, forest, GGame::g_game->GameLists.forests)
	{
		forest->Process();
	}
}

// BW1W120 00539da0 BW1M119 01027d10
void Forest::Process()
{
	if (BigForestObject == NULL && Trees0.GetSize() == 0 && Trees1.GetSize() == 0)
	{
		if (EmptyCountdown == 0)
		{
			EmptyCountdown = FOREST_EMPTY_LIFETIME;
			return;
		}
		EmptyCountdown--;
		if (EmptyCountdown < FOREST_EMPTY_DELETE_BELOW)
		{
			ToBeDeleted(0);
		}
		return;
	}
	if (IsScenic == 1)
	{
		return;
	}
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL;)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
		SortTreesOnDistanceFromForest*              tree = node->GetData();
		if (tree->Process() == 0)
		{
			Trees1.Remove(tree);
			Trees0.Insert(tree);
		}
		node = next;
	}
	float roll =
		GAME_FLOAT_RAND(FOREST_PROCESS_RAND_LINE, FOREST_TREE_CREATION_ROLL_SCALE) + FOREST_TREE_CREATION_ROLL_OFFSET;
	float rate = (float)Trees0.GetSize() * FOREST_TREE_CREATION_RATE_PER_TREE;
	if (rate >= FOREST_TREE_CREATION_MAX_RATE)
	{
		rate = FOREST_TREE_CREATION_MAX_RATE;
	}
	float turns = (float)(GGame::g_game->GetGameTurn() - LastTreeCreationTurn);
	TreeCreationTimer++;
	if (roll < (float)TreeCreationTimer * (rate * (turns * FOREST_TREE_CREATION_TURNS_PER_UNIT)))
	{
		TreeCreationTimer = 0;
		Tree* tree = GrowTreeNearCentre(this);
		if (tree != NULL)
		{
			GPlayer* player = tree->Pos.CalculateMostInfluentialPlayer();
			if (player != NULL && !player->IsNeutral())
			{
				player->AddToCondition(WC_GROW_TREES, 1);
			}
		}
	}
}

// Grows a tree next to one picked from the half of the forest nearest its centre.
// BW1W120 00539fd0 BW1M119 inlined
static Tree* GrowTreeNearCentre(Forest* forest)
{
	uint32_t index = GAME_RAND(FOREST_PICK_TREE_RAND_LINE, forest->Trees0.GetSize() / 2 + 1);
	OrderedNode<SortTreesOnDistanceFromForest>* node = forest->Trees0.GetHead();
	for (; index > 0 && node != NULL; index--)
	{
		node = node->next;
	}
	return forest->TryToCreateTreeAt(node->GetData());
}

// BW1W120 0053a010 BW1M119 010fb080
Tree* Forest::TryToCreateTreeAt(Tree* tree)
{
	MapCoords centre = tree->Pos;
	float     angle = GAME_FLOAT_RAND(FOREST_TREE_ANGLE_RAND_LINE, TWO_PI);
	for (float ring = 0.0f; ring < FOREST_TREE_RING_COUNT; ring += 1.0f)
	{
		uint32_t radius = GAME_RAND(FOREST_TREE_RADIUS_RAND_LINE, FOREST_TREE_RADIUS_RANGE) + FOREST_TREE_MIN_RADIUS;
		for (float attempt = 0.0f; attempt < FOREST_TREE_ATTEMPTS_PER_RING; attempt += 1.0f)
		{
			MapCoords position = centre + GUtils::GetPosFromAngle(angle, (float)radius);
			if (Tree::IsOkToCreateAtPos(position))
			{
				LastTreeCreationTurn = GGame::g_game->GetGameTurn();
				float y_angle = GAME_FLOAT_RAND(FOREST_TREE_CREATE_RAND_LINE, TWO_PI);
				float target_scale = GAME_FLOAT_RAND(FOREST_TREE_CREATE_RAND_LINE, FOREST_TREE_TARGET_SCALE_RANGE) +
				                     FOREST_TREE_MIN_TARGET_SCALE;
				return Tree::Create(position, tree->GetInfo(), this, target_scale, y_angle, FOREST_TREE_START_SCALE);
			}
			radius = (radius + FOREST_TREE_RADIUS_STEP) % FOREST_TREE_RADIUS_WRAP;
		}
		angle += FOREST_TREE_RING_ANGLE_STEP;
	}
	return NULL;
}

// BW1W120 0053a1a0 BW1M119 010faf60
Forest* Forest::FindClosestForest(const MapCoords& pos, float max_distance, bool32_t empty_only)
{
	Forest* closest = NULL;
	FOREACH_LH_LIST_HEAD(Forest, forest, GGame::g_game->GameLists.forests)
	{
		float distance = GUtils::GetDistanceInMetres(pos, forest->Pos);
		if (distance < max_distance)
		{
			bool32_t has_trees = forest->Trees1.GetSize() + forest->Trees0.GetSize() != 0;
			bool32_t suitable = empty_only ? !has_trees && forest->BigForestObject == NULL : has_trees;
			if (suitable)
			{
				max_distance = distance;
				closest = forest;
			}
		}
	}
	return closest;
}

// BW1W120 0053a220 BW1M119 010facd0
void Forest::RemoveTree(Tree* tree)
{
	LHOrderedLinkedList<SortTreesOnDistanceFromForest>& first = IsYoungTree(tree) ? Trees1 : Trees0;
	LHOrderedLinkedList<SortTreesOnDistanceFromForest>& second = IsYoungTree(tree) ? Trees0 : Trees1;
	if (!first.Remove((SortTreesOnDistanceFromForest*)tree))
	{
		second.Remove((SortTreesOnDistanceFromForest*)tree);
	}
}

// BW1W120 0053a310 BW1M119 010fab00
void Forest::AddTree(Tree* tree)
{
	tree->forest = this;
	if (IsYoungTree(tree))
	{
		Trees1.Insert((SortTreesOnDistanceFromForest*)tree);
	}
	else
	{
		Trees0.Insert((SortTreesOnDistanceFromForest*)tree);
	}
}

// Decays every tree of the forest and returns how much they decayed all together.
// BW1W120 0053a490 BW1M119 010faa00
float Forest::DecayTrees(long count, float amount)
{
	float decayed = 0.0f;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL;)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
		float                                       decay = node->GetData()->Decay(amount);
		if (decay > 0.0f)
		{
			decayed += decay;
		}
		node = next;
	}
	for (node = Trees0.GetHead(); node != NULL;)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
		float                                       decay = node->GetData()->Decay(amount);
		if (decay > 0.0f)
		{
			decayed += decay;
		}
		node = next;
	}
	return decayed;
}

// Grows every tree of the forest and returns how much they grew all together.
// BW1W120 0053a520 BW1M119 010fa900
float Forest::GrowTrees(long count, float amount)
{
	float grown = 0.0f;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL;)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
		float                                       growth = node->GetData()->Grow(amount, false, false);
		if (growth > 0.0f)
		{
			grown += growth;
		}
		node = next;
	}
	for (node = Trees0.GetHead(); node != NULL;)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
		float                                       growth = node->GetData()->Grow(amount, false, false);
		if (growth > 0.0f)
		{
			grown += growth;
		}
		node = next;
	}
	return grown;
}

// Walks the young trees first and then the full grown ones.
// BW1W120 0053a5b0 BW1M119 010fa800
Tree* Forest::GetTree(unsigned long index)
{
	if (index >= Trees0.GetSize() + Trees1.GetSize())
	{
		return NULL;
	}
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	if (index < Trees1.GetSize())
	{
		node = Trees1.GetHead();
	}
	else
	{
		index -= Trees1.GetSize();
		node = Trees0.GetHead();
	}
	for (; node != NULL; node = node->next)
	{
		if (index == 0)
		{
			return node->data;
		}
		index--;
	}
	return NULL;
}

// BW1W120 0053a600 BW1M119 010fa6f0
Tree* Forest::GetNextTree(Tree* tree)
{
	if (tree == NULL)
	{
		if (Trees1.GetHead() != NULL)
		{
			return Trees1.GetHead()->data;
		}
		return Trees0.GetHead() != NULL ? Trees0.GetHead()->data : NULL;
	}
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = node->next)
	{
		if (node->data == tree)
		{
			if (node->next != NULL)
			{
				return node->next->data;
			}
			return Trees0.GetHead() != NULL ? Trees0.GetHead()->data : NULL;
		}
	}
	for (node = Trees0.GetHead(); node != NULL; node = node->next)
	{
		if (node->data == tree)
		{
			return node->next != NULL ? node->next->data : NULL;
		}
	}
	return NULL;
}

// BW1W120 0053a740 BW1M119 010fa5f0
float Forest::GetHeightHighestTree()
{
	float highest = 0.0f;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = node->next)
	{
		float height = node->GetData()->GetHeight();
		if (height >= highest)
		{
			highest = height;
		}
	}
	for (node = Trees0.GetHead(); node != NULL; node = node->next)
	{
		float height = node->GetData()->GetHeight();
		if (height >= highest)
		{
			highest = height;
		}
	}
	return highest;
}

// BW1W120 0053a7c0 BW1M119 010fa470
uint32_t Forest::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char     text[200];
	char     coord_text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved && IsScenic != 1 && GetWoodValue() != 0.0f)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FOREST), id,
		        Pos.ConvertToText(coord_text));
		GSetup::WriteToFile(this, file, text, strlen(text));
		if (GetFootpathLink() != NULL)
		{
			GetFootpathLink()->SaveObject(file, &coords);
		}
	}
	return saved;
}

// BW1W120 0053a890 BW1M119 010fa3b0
float SortTreesOnDistanceFromForest::DistanceToForest()
{
	if (GetForest() == NULL)
	{
		return 0.0f;
	}
	return GUtils::GetDistanceInMetres(Pos, GetForest()->Pos);
}

// BW1W120 0053abf0 BW1M119 010f9e00
Tree* Forest::GetForestCentreTree()
{
	Tree* young = Trees1.GetHead() != NULL ? Trees1.GetHead()->data : NULL;
	Tree* grown = Trees0.GetHead() != NULL ? Trees0.GetHead()->data : NULL;
	if (young == NULL)
	{
		return grown;
	}
	if (grown == NULL)
	{
		return young;
	}
	return GUtils::GetDistanceInMetres(grown->Pos, Pos) > GUtils::GetDistanceInMetres(young->Pos, Pos) ? young : grown;
}

// BW1W120 0053ac50 BW1M119 010f9cf0
bool32_t Forest::AddFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink = NEW(FOREST_FOOTPATH_LINK_ALLOCATION_LINE) GFootpathLink();
	}
	GetFootpathLink()->AddFootpath(footpath);
	return true;
}

// BW1W120 0053acc0 BW1M119 010f9c40
bool32_t Forest::RemoveFootpath(GFootpath* footpath)
{
	return false;
}

// BW1W120 0053ad00 BW1M119 010f9aa0
float Forest::GetDesireDistanceModifierForLair(float distance, float max_distance)
{
	return GUtils::SigmoidThreshold(FOREST_LAIR_DESIRE_THRESHOLD, -(distance / max_distance));
}

// BW1W120 0053adb0 BW1M119 010f9860
MapCoords Forest::GetNearestEdgeToPos(const MapCoords& pos)
{
	if (BigForestObject != NULL)
	{
		return BigForestObject->GetNearestEdgeToPos(pos);
	}
	return Pos;
}

// BW1W120 0053ae40 BW1M119 010f91b0
bool32_t Forest::Save(GameOSFile& file)
{
	if (!Container::Save(file))
	{
		return false;
	}
	file.WriteIt(IsScenic);
	file.WritePtr((GameThing*)FootpathLink);
	file.WriteIt(id);
	SaveTrees(file, Trees0);
	SaveTrees(file, Trees1);
	file.WritePtr((GameThing*)BigForestObject);
	file.WriteIt(LastTreeCreationTurn);
	file.WriteIt(NextID);
	return true;
}

// BW1W120 0053b070 BW1M119 010f8ce0
bool32_t Forest::Load(GameOSFile& file)
{
	if (!Container::Load(file))
	{
		return false;
	}
	file.ReadIt(IsScenic);
	file.ReadPtr((GameThing**)&FootpathLink);
	file.ReadIt(id);
	LoadTrees(file, Trees0);
	LoadTrees(file, Trees1);
	file.ReadPtr((GameThing**)&BigForestObject);
	file.ReadIt(LastTreeCreationTurn);
	file.ReadIt(NextID);
	return true;
}

// BW1W120 0053b280 BW1M119 010f8bf0
float Forest::GetWoodValue()
{
	float wood = BigForestObject != NULL ? BigForestObject->GetWoodValue() : 0.0f;
	for (OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead(); node != NULL; node = node->next)
	{
		wood += node->data->GetWoodValue();
	}
	for (node = Trees0.GetHead(); node != NULL; node = node->next)
	{
		wood += node->data->GetWoodValue();
	}
	return wood;
}

// BW1W120 0053b2f0 BW1M119 010f8ba0
void Forest::OnClearMap()
{
	LastTreeCreationTurn = 0;
	NextID = 1;
}
