// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the unit's functions that upstream has not decompiled yet.
#include <stddef.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/JCGameBlock.h>
#include <Black/Map.h> /* For MapCell */

// BW1W120 00d199e0 BW1M119 null
GameBlock GameBlockEverywhere;

// BW1W120 00d189d8 BW1M119 null
GameBlock* GameBlocks[LAND_BLOCKS_SIDE][LAND_BLOCKS_SIDE];

namespace
{
enum
{
	GAME_BLOCK_INITIAL_CAPACITY = 10,
	GAME_BLOCK_CAPACITY_STEP = 20,
	GAME_BLOCK_CELLS_SHIFT = 4,
};

// BW1W120 005ddb70 BW1M119 inlined
void ResetGameBlock(GameBlock* block)
{
	block->size = 0;
	block->LastInserted = NULL;
	block->LastRemoved = NULL;
}

// BW1W120 005ddbd0 BW1M119 inlined
void ReleaseGameBlock(GameBlock* block)
{
	if (block->array != NULL)
	{
		LH3DMem::Free(block->array);
		block->array = NULL;
	}
	block->size = 0;
	block->capacity = 0;
	block->LastInserted = NULL;
	block->LastRemoved = NULL;
}

// BW1W120 005ddb80 BW1M119 inlined
GameBlock* ConstructGameBlock(GameBlock* block)
{
	block->size = 0;
	block->capacity = GAME_BLOCK_INITIAL_CAPACITY;
	block->array = (Object**)LH3DMem::Alloc(GAME_BLOCK_INITIAL_CAPACITY * sizeof(Object*));
	if (block->array != NULL)
	{
		memset(block->array, 0, GAME_BLOCK_INITIAL_CAPACITY * sizeof(Object*));
	}
	block->LastInserted = NULL;
	block->LastRemoved = NULL;
	return block;
}

GameBlock* GetGameBlockOf(MapCell* cell)
{
	unsigned int x = cell->GetX() >> GAME_BLOCK_CELLS_SHIFT;
	unsigned int z = cell->GetZ() >> GAME_BLOCK_CELLS_SHIFT;
	if (x < LAND_BLOCKS_SIDE && z < LAND_BLOCKS_SIDE && GameBlocks[x][z] != NULL)
	{
		return GameBlocks[x][z];
	}
	return &GameBlockEverywhere;
}
} // namespace

// BW1W120 005ddc00 BW1M119 015f0120
void GameBlock::Open()
{
	ResetGameBlock(&GameBlockEverywhere);
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			GameBlocks[x][z] = NULL;
			uint32_t index = LH3DIsland::g_index_block[x][z];
			if (index != 0 && LH3DIsland::g_ptr_blocks[index] != NULL)
			{
				GameBlock* block = NEW(70) GameBlock;
				GameBlocks[x][z] = ConstructGameBlock(block);
			}
		}
	}
}

// BW1W120 005ddc90 BW1M119 015f0030
void GameBlock::Close()
{
	ResetGameBlock(&GameBlockEverywhere);
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			GameBlock* block = GameBlocks[x][z];
			if (block != NULL)
			{
				ReleaseGameBlock(block);
				delete block;
			}
			GameBlocks[x][z] = NULL;
		}
	}
}

// BW1W120 005ddce0 BW1M119 01056ec0
void GameBlock::Insert(Object* obj, MapCell* cell)
{
	if (obj != NULL && cell != NULL)
	{
		GetGameBlockOf(cell)->Insert(obj);
	}
}

// BW1W120 005ddd50 BW1M119 01057130
void GameBlock::Remove(Object* obj, MapCell* cell)
{
	if (obj != NULL && cell != NULL)
	{
		GetGameBlockOf(cell)->Remove(obj);
	}
}

// BW1W120 005dddc0 BW1M119 01057030
void GameBlock::Insert(Object* obj)
{
	LastRemoved = NULL;
	if (LastInserted == obj)
	{
		return;
	}
	if (size == capacity)
	{
		uint32_t new_capacity = capacity + GAME_BLOCK_CAPACITY_STEP;
		Object** new_array = (Object**)LH3DMem::Alloc(new_capacity * sizeof(Object*));
		if (new_array != NULL)
		{
			memset(new_array, 0, new_capacity * sizeof(Object*));
		}
		memcpy(new_array, array, capacity * sizeof(Object*));
		LH3DMem::Free(array);
		array = new_array;
		capacity = new_capacity;
	}
	array[size++] = obj;
	LastInserted = obj;
}

// BW1W120 005dde60 BW1M119 01056d50
void GameBlock::Remove(Object* obj)
{
	LastInserted = NULL;
	if (LastRemoved == obj)
	{
		return;
	}
	for (uint32_t i = 0; i < size; i++)
	{
		if (array[i] == obj)
		{
			array[i] = array[size - 1];
			size--;
			LastRemoved = obj;
			return;
		}
	}
}

// BW1W120 005dded0 BW1M119 015efd20
void GameBlock::Clean()
{
	ResetGameBlock(&GameBlockEverywhere);
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			if (GameBlocks[x][z] != NULL)
			{
				ResetGameBlock(GameBlocks[x][z]);
			}
		}
	}
}
