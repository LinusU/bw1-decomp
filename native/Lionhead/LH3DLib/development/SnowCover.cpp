// Native implementation of the snow cover function that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/SnowCover.h>

// Positions are given in metres; the grid has one cell for every 40 of them.
static const float SNOW_COVER_GRID_CELL_SIZE_METRES = 40.0f;
// The edge of the circle is a little wider than the centre so that the fall off never divides by zero.
static const float SNOW_COVER_MIN_RADIUS_GAP = 0.01f;
// Cells just outside the circle's bounding box may still be touched by its rim.
static const float SNOW_COVER_RIM_MARGIN = 2.0f;
static const float SNOW_COVER_MAX_DEPTH = 255.0f;

// Piles snow onto the grid inside a circle: the full amount near the centre, less towards the rim. The melting blocks
// that each hold a few cells are told how much their snow changed, and the neighbouring blocks share in it.
// BW1W120 0086c2d0 BW1M119 010b4240 (LHCombined Release)
void SnowCover::AddSnow(float x, float z, float inner_radius, float outer_radius, float amount)
{
	x /= SNOW_COVER_GRID_CELL_SIZE_METRES;
	z /= SNOW_COVER_GRID_CELL_SIZE_METRES;
	inner_radius /= SNOW_COVER_GRID_CELL_SIZE_METRES;
	outer_radius /= SNOW_COVER_GRID_CELL_SIZE_METRES;
	if (outer_radius <= inner_radius)
	{
		outer_radius = inner_radius + SNOW_COVER_MIN_RADIUS_GAP;
	}
	int first_x = (int)(x - outer_radius);
	if (first_x >= SNOW_COVER_SIZE)
	{
		return;
	}
	if (first_x < 0)
	{
		first_x = 0;
	}
	int first_z = (int)(z - outer_radius);
	if (first_z >= SNOW_COVER_SIZE)
	{
		return;
	}
	if (first_z < 0)
	{
		first_z = 0;
	}
	int end_x = (int)(x + outer_radius + SNOW_COVER_RIM_MARGIN);
	if (end_x <= 0)
	{
		return;
	}
	if (end_x > SNOW_COVER_SIZE)
	{
		end_x = SNOW_COVER_SIZE;
	}
	int end_z = (int)(z + outer_radius + SNOW_COVER_RIM_MARGIN);
	if (end_z <= 0)
	{
		return;
	}
	if (end_z > SNOW_COVER_SIZE)
	{
		end_z = SNOW_COVER_SIZE;
	}
	float inner_squared = inner_radius * inner_radius;
	float outer_squared = outer_radius * outer_radius;
	float fall_off = amount / (outer_squared - inner_squared);
	for (int cell_z = first_z; cell_z < end_z; cell_z++)
	{
		for (int cell_x = first_x; cell_x < end_x; cell_x++)
		{
			float distance_squared = (cell_z - z) * (cell_z - z) + (cell_x - x) * (cell_x - x);
			if (!(distance_squared < outer_squared))
			{
				continue;
			}
			float  added = distance_squared <= inner_squared
			                   ? amount
			                   : (outer_squared - distance_squared - inner_squared) * fall_off;
			float& depth = Depth[cell_z * SNOW_COVER_SIZE + cell_x];
			float  value = added + depth;
			if (value < 0.0f)
			{
				value = 0.0f;
			}
			else if (value > SNOW_COVER_MAX_DEPTH)
			{
				value = SNOW_COVER_MAX_DEPTH;
			}
			float  change = value - depth;
			float* block =
				&BlockMelt[(cell_z / SNOW_COVER_BLOCK_SIZE) * SNOW_COVER_BLOCKS_SIDE + cell_x / SNOW_COVER_BLOCK_SIZE];
			*block += change;
			bool block_edge_x = cell_x % SNOW_COVER_BLOCK_SIZE == 0;
			bool block_edge_z = cell_z % SNOW_COVER_BLOCK_SIZE == 0 && cell_z > 1;
			if (block_edge_x && cell_x > 0)
			{
				block[-1] += change;
				if (block_edge_z)
				{
					block[-1 - SNOW_COVER_BLOCKS_SIDE] += change;
				}
			}
			else if (block_edge_z)
			{
				block[-SNOW_COVER_BLOCKS_SIDE] += change;
			}
			depth = value;
		}
	}
}
