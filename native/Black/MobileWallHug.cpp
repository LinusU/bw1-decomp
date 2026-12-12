// Native, non-matching implementations of the wall hugging helpers that upstream has not decompiled yet.
#include <Black/MobileWallHug.h>

// Each sub collide block is this many bits of map coordinate across.
#define SUB_COLLIDE_BLOCK_SHIFT 13

// BW1W120 007370b0 BW1M119 010818b0
SubCollideBlockPos SubCollideBlockPos::MakeSubCollideBlockPos(MapCoords& coords)
{
	SubCollideBlockPos block;
	block.x = (uint16_t)((uint32_t)coords.x >> SUB_COLLIDE_BLOCK_SHIFT);
	block.z = (uint16_t)((uint32_t)coords.z >> SUB_COLLIDE_BLOCK_SHIFT);
	return block;
}
