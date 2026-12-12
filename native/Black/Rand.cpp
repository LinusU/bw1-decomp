// Native implementations of the game's random number entry points. Upstream has no bodies for them yet.
#include <Black/Rand.h>

#include <Black/Game.h> /* For GGame::g_game */

#include <Lionhead/LHLib/ver5.0/LHRand.h> /* For LHRand */

#define LOCAL_FLOAT_RAND_RANGE 0xffff

// BW1W120 006de510 BW1M119 014d2790
uint32_t GRand::GameRand(uint32_t max, const char* src_file, uint32_t src_line)
{
	return GGame::g_game->data.Rand(max, src_file, src_line);
}

// BW1W120 006de530 BW1M119 014d26d0
float GRand::GameFloatRand(float scale, const char* src_file, uint32_t src_line)
{
	if (scale == 0.0f)
		return 0.0f;
	return GGame::g_game->data.FloatRand(scale, src_file, src_line);
}

// BW1W120 006de570 BW1M119 01047590
uint32_t GRand::LocalRand(long max)
{
	if (max == 0)
		return 0;
	unsigned long seed = GGame::g_game->data.InitialRandSeed;
	uint32_t      result = LHRand(max, seed);
	GGame::g_game->data.InitialRandSeed = (uint32_t)seed;
	return result;
}

// BW1W120 006de590 BW1M119 01099e80
float GRand::LocalFloatRand(float scale)
{
	if (scale == 0.0f)
		return 0.0f;
	unsigned long seed = GGame::g_game->data.InitialRandSeed;
	float         result = LHRand(LOCAL_FLOAT_RAND_RANGE, seed) * scale * (1.0f / LOCAL_FLOAT_RAND_RANGE);
	GGame::g_game->data.InitialRandSeed = (uint32_t)seed;
	return result;
}
