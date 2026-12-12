// Native, non-matching implementations of the Forest functions that upstream has not decompiled yet.
#include <Black/Forest.h>

#include <Black/ContainerInfo.h>
#include <Black/Game.h>

uint32_t       Forest::NextID = 1;
GContainerInfo Forest::ContainerInfo;

// BW1W120 00539bd0 BW1M119 010fb8f0
Forest::Forest(const MapCoords& coords, uint32_t forest_id) : Container(coords, &ContainerInfo, NULL)
{
	memset(field_0x30, 0, sizeof(field_0x30));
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
