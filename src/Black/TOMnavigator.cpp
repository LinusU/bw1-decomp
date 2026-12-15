#include "TextConversion.h"

#include "MobileWallHug.h"

#define SUB_COLLIDE_BLOCK_SHIFT 13

TextConversion::~TextConversion()
{
	delete Narrow;
	delete Wide;
}

SubCollideBlockPos SubCollideBlockPos::MakeSubCollideBlockPos(MapCoords& coords)
{
	SubCollideBlockPos block;
	block.x = (uint16_t)((uint32_t)coords.x >> SUB_COLLIDE_BLOCK_SHIFT);
	block.z = (uint16_t)((uint32_t)coords.z >> SUB_COLLIDE_BLOCK_SHIFT);
	return block;
}
