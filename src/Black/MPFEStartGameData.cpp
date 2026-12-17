#include "MPFEStartGameData.h"

// BW1W120 00632880 BW1M119 013b2e00
MPFEStartGameData::~MPFEStartGameData()
{
	delete CreatureData;
	CreatureData = NULL;
	delete MemoryData;
	MemoryData = NULL;
	delete ClanBitmapData;
	ClanBitmapData = NULL;
	CreatureLength = 0;
	MemoryLength = 0;
	ClanBitmapLength = 0;
	Alignment = 0;
}
