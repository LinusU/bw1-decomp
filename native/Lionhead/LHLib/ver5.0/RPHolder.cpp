// Native, non-matching implementations of the route-plan holder basics that upstream has not decompiled
// yet. The holder buckets avoid circles into 8x8 map squares: `field_0x50028` has one entry per bucket
// (x = squares searched flag, y = first node), `field_0x54028` the nodes (x = avoid index, y = next node).
#include <Lionhead/LHLib/ver5.0/RPHolder.h>

#define RPHOLDER_BUCKETS_PER_ROW 64
#define RPHOLDER_BUCKET_COUNT 0x1000
#define RPHOLDER_BUCKET_SIZE 8
#define RPHOLDER_NO_NODE 0xffff

// BW1W120 00eddd14 BW1M119 012d1f60 (LHCombined Release)
void(__cdecl* RPHolder::SearchSquare)(int x, int z, RPHolder* holder) = NULL;
// BW1W120 00eddd18 BW1M119 012d1f5c (LHCombined Release)
void(__cdecl* RPHolder::AddSpecialObjects)(RPHolder* holder) = NULL;

// BW1W120 0083b300 BW1M119 1061e7c4
void RPHolder::InitialiseSystem(void(__cdecl* search_square)(int, int, RPHolder*), void(__cdecl* add_special_objects)(RPHolder*))
{
	SearchSquare = search_square;
	AddSpecialObjects = add_special_objects;
}

// BW1W120 0083b2e0 BW1M119 1061b374
RPHolder::RPHolder()
{
	Follow = NULL;
	Empty();
}

// BW1W120 0083b320 BW1M119 010aae50 (LHCombined Release)
void RPHolder::Init(RPFollow* follow)
{
	Follow = follow;
}

// BW1W120 0083b330 BW1M119 1061c58c
void RPHolder::Empty()
{
	IgnoredStart = NULL;
	IgnoredDest = NULL;
	field_0x5001c = 0;
	AvoidCount = 0;
	ObjectMargin = 0;
	field_0x64028 = 0;
	for (int i = 0; i < RPHOLDER_BUCKET_COUNT; i++)
	{
		field_0x50028[i].x = 0;
		field_0x50028[i].y = RPHOLDER_NO_NODE;
	}
}

// BW1W120 0083b380 BW1M119 010aac90 (LHCombined Release)
void RPHolder::SearchRPSquare(int x, int z)
{
	field_0x50028[z * RPHOLDER_BUCKETS_PER_ROW + x].x = 1;
	for (int dz = 0; dz < RPHOLDER_BUCKET_SIZE; dz++)
	{
		for (int dx = 0; dx < RPHOLDER_BUCKET_SIZE; dx++)
			SearchSquare(x * RPHOLDER_BUCKET_SIZE + dx, z * RPHOLDER_BUCKET_SIZE + dz, this);
	}
}

// BW1W120 0083b3e0 BW1M119 010aabb0 (LHCombined Release)
bool32_t RPHolder::SquareDoesNotContain(RPHandle object_id, int x, int z)
{
	uint16_t node = field_0x50028[(z >> 3) * RPHOLDER_BUCKETS_PER_ROW + (x >> 3)].y;
	while (node != RPHOLDER_NO_NODE)
	{
		const vec2u16& entry = field_0x54028[(int16_t)node];
		if (AvoidArray[(int16_t)entry.x].ObjectId == object_id)
			return false;
		node = entry.y;
	}
	return true;
}
