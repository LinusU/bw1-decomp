// Native implementation of the miniature of the land that the world room of the citadel shows.
#include <Black/MiniMap.h>

#include <math.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

#include <stdint.h>

#define MINI_MAP_TEXTURE_FLAGS          0x44
#define MINI_MAP_TEXTURE_ID             0xffffffff
#define MINI_MAP_FULL_VISIBILITY        0xff
#define MINI_MAP_LAND_PER_CELL          80.0f
#define MINI_MAP_CELLS_PER_LAND         (1.0f / MINI_MAP_LAND_PER_CELL)
#define MINI_MAP_BLOCKS_PER_SIDE        LAND_BLOCKS_SIDE
#define MINI_MAP_SOURCE_BLOCK_SPLIT     4
#define MINI_MAP_FIXED_POINT_SHIFT      8
#define MINI_MAP_SCALE_NUMERATOR        11.0f
#define MINI_MAP_UNSET_BLOCK            0x100
#define LH3D_LOW_RES_TEXTURE_FULL_WIDTH 0x100

// BW1W120 00797510 BW1M119 01541fa0
void MiniMap::Close()
{
	Material->texture = NULL;
	Texture->Release();
}

// BW1W120 00797530 BW1M119 01541ed0
void MiniMap::Init()
{
	memset(Cells, 0, sizeof(Cells));
	TextureFormat format;
	memset(&format, 0, sizeof(format));
	Texture = LH3DTexture::Create(NULL, MINI_MAP_TEXTURE_FLAGS, MINI_MAP_TEXTURE_ID, &format);
	Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, Texture);
	Material->Flags &= ~LH3DMaterial::FLAG_DOUBLE_SIDED;
	Material->Flags &= ~LH3DMaterial::FLAG_NEED_TILLING;
	field_0xc620 = MINI_MAP_FULL_VISIBILITY;
	field_0xc624 = MINI_MAP_FULL_VISIBILITY;
}

// The height of the map at a position of the land is the bilinear mix of the four cells around it.
// BW1W120 00797590 BW1M119 01541c30
LHPoint MiniMap::CalcPoint(float x, float z, float* map_height)
{
	float cell_x = x * MINI_MAP_CELLS_PER_LAND;
	float cell_z = z * MINI_MAP_CELLS_PER_LAND;
	float point_x = cell_x * Scale - OffsetX * Scale;
	float point_z = cell_z * Scale - OffsetZ * Scale;
	int   ix = (int)cell_x;
	int   iz = (int)cell_z;
	float fraction_x = cell_x - ix;
	float fraction_z = cell_z - iz;

	uint8_t heights[2][2];
	for (int dz = 0; dz < 2; dz++)
	{
		for (int dx = 0; dx < 2; dx++)
		{
			int  cx = ix + dx;
			int  cz = iz + dz;
			bool inside = cx >= 0 && cz >= 0 && cx <= MINI_MAP_SIZE && cz <= MINI_MAP_SIZE;
			heights[dz][dx] = inside ? (uint8_t)Cells[cz][cx].field_0x0 : 0;
		}
	}
	float north = heights[0][0] + fraction_x * (heights[0][1] - heights[0][0]);
	float south = heights[1][0] + fraction_x * (heights[1][1] - heights[1][0]);
	float height = north + fraction_z * (south - north);
	if (map_height != NULL)
	{
		*map_height = height;
	}
	return LHPoint(point_x, height * (LH3DIsland::g_height_unit * Scale * MINI_MAP_CELLS_PER_LAND), point_z);
}

// BW1W120 00797760
void MiniMap::MapPointToLand(const LHPoint& point, float* land_x, float* land_z)
{
	float z = (OffsetZ * Scale + point.z) / Scale * MINI_MAP_LAND_PER_CELL;
	if (land_x != NULL)
	{
		*land_x = (OffsetX * Scale + point.x) / Scale * MINI_MAP_LAND_PER_CELL;
	}
	if (land_z != NULL)
	{
		*land_z = z;
	}
}

// Copies the low resolution texture of every block of the land into its place on the texture of the map, and works
// out how much of the land the blocks that exist cover.
// BW1W120 00797f10 BW1M119 01540bf0
void MiniMap::BuildMapTex()
{
	LH3DSurfDesc map;
	Texture->Lock(&map);
	int      map_pitch = map.Pitch / 2;
	int      block_pixels = map.Width / MINI_MAP_BLOCKS_PER_SIDE;
	uint8_t* block_row = static_cast<uint8_t*>(map.Surface);
	int      block_row_bytes = block_pixels * map_pitch * sizeof(uint16_t);
	int      min_x = MINI_MAP_UNSET_BLOCK;
	int      max_x = 0;
	int      min_z = MINI_MAP_UNSET_BLOCK;
	int      max_z = 0;

	for (int bz = 0; bz < MINI_MAP_BLOCKS_PER_SIDE; bz++)
	{
		uint16_t* destination = reinterpret_cast<uint16_t*>(block_row);
		for (int bx = 0; bx < MINI_MAP_BLOCKS_PER_SIDE; bx++, destination += block_pixels)
		{
			LandBlock* block = NULL;
			uint32_t   index = LH3DIsland::g_index_block[bx][bz];
			if (index != 0)
			{
				block = LH3DIsland::g_ptr_blocks[index];
			}
			bool copied = false;
			if (block != NULL)
			{
				if (bx < min_x)
				{
					min_x = bx;
				}
				if (bx > max_x)
				{
					max_x = bx;
				}
				if (bz < min_z)
				{
					min_z = bz;
				}
				if (bz > max_z)
				{
					max_z = bz;
				}
				if (block->LowRes != NULL && block->LowRes->Texture != NULL)
				{
					LH3DTexture* low_res = block->LowRes->Texture;
					LH3DSurfDesc source;
					low_res->Lock(&source);
					if (source.Surface != NULL)
					{
						int shift = source.Width == LH3D_LOW_RES_TEXTURE_FULL_WIDTH ? 8 : 7;
						int step_x = source.Width / (block_pixels * MINI_MAP_SOURCE_BLOCK_SPLIT);
						int step_z = source.Height / (block_pixels * MINI_MAP_SOURCE_BLOCK_SPLIT);
						int v = ((block->LowResPixelV * source.Height) / (1 << MINI_MAP_FIXED_POINT_SHIFT) *
						             source.Height >>
						         shift) *
						        source.Width;
						int u =
							(block->LowResPixelU * source.Width) / (1 << MINI_MAP_FIXED_POINT_SHIFT) * source.Width >>
							shift;
						uint16_t* row_start = static_cast<uint16_t*>(source.Surface) + v + u;
						uint16_t* row = destination;
						for (int r = 0; r < block_pixels; r++)
						{
							uint16_t* from = row_start;
							for (int c = 0; c < block_pixels; c++)
							{
								row[c] = *from;
								from += step_x * source.Width;
							}
							row += map_pitch;
							row_start += step_z;
						}
						copied = true;
					}
					low_res->Unlock();
				}
			}
			if (!copied)
			{
				uint16_t* row = destination;
				for (int r = 0; r < block_pixels; r++)
				{
					memset(row, 0, block_pixels * sizeof(uint16_t));
					row += map_pitch;
				}
			}
		}
		block_row += block_row_bytes;
	}

	int dz = max_z - min_z;
	int dx = max_x - min_x;
	Scale = MINI_MAP_SCALE_NUMERATOR / sqrtf((float)(dz * dz + dx * dx));
	OffsetX = max_x + min_x + 1;
	OffsetZ = max_z + min_z + 1;
	Texture->Unlock();
	if (Texture->GetType() == LH3D_TEXTURE_TYPE_NAMED || Texture->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		Texture->ReloadPending = true;
	}
}
