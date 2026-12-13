// Native implementation of the miniature of the land that the world room of the citadel shows.
#include <Black/MiniMap.h>

#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

#define MINI_MAP_TEXTURE_FLAGS   0x44
#define MINI_MAP_TEXTURE_ID      0xffffffff
#define MINI_MAP_FULL_VISIBILITY 0xff
#define MINI_MAP_LAND_PER_CELL   80.0f
#define MINI_MAP_CELLS_PER_LAND  (1.0f / MINI_MAP_LAND_PER_CELL)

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
