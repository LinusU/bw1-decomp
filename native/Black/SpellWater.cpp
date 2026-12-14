// Native, non-matching implementations of the SpellWater functions that upstream has not decompiled yet.
#include <Black/SpellWater.h>

#include <Black/GameOSFile.h>
#include <Black/MagicWaterInfo.h>
#include <Black/Object.h>
#include <Black/Map.h>
#include <Black/Rand.h>
#include <Black/Reaction.h>
#include <Black/SpellEventInfo.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/Water.h>

#include <math.h>

#define SPELL_WATER_SPLASH_RADIUS_RAND_LINE 172
#define SPELL_WATER_SPLASH_ANGLE_RAND_LINE  173
#define SPELL_WATER_RIPPLE_RAND_LINE        209
#define SPELL_WATER_MAP_UNITS_PER_METRE     6553.6f
#define SPELL_WATER_METRES_PER_MAP_UNIT     (10.0f / 65536.0f)
#define SPELL_WATER_SPLASH_RADIUS_SCALE     0.7f
#define SPELL_WATER_SPLASH_RADIUS_MINIMUM   0.3f
#define SPELL_WATER_SPLASH_HEIGHT           0.2f
#define SPELL_WATER_SPLASH_CELL_COUNT       9
#define SPELL_WATER_REACH_PER_POWER         2.5f
#define SPELL_WATER_CIRCLE_FRAME            0x30
#define SPELL_WATER_RIPPLE_COLOUR_COUNT     5

// BW1W120 00724ec0 BW1M119 01527090
void SpellWater::SetToZero()
{
	LastRippleAge = 0.0f;
	PuttingOutFireReaction = NULL;
}

// BW1W120 007253b0 BW1M119 015267e0
bool32_t SpellWater::Load(GameOSFile& file)
{
	if (!Spell::Load(file))
	{
		return false;
	}
	file.ReadIt(LastRippleAge);
	return true;
}

// BW1W120 00725420 BW1M119 01526700
bool32_t SpellWater::Save(GameOSFile& file)
{
	if (!Spell::Save(file))
	{
		return false;
	}
	file.WriteIt(LastRippleAge);
	return true;
}

// Puts a splash of the rain on the map and wets everything near it, then now and then leaves a ripple on the water.
// BW1W120 00724ed0 BW1M119 01526a80
uint32_t SpellWater::Process()
{
	static const uint32_t rippleColours[SPELL_WATER_RIPPLE_COLOUR_COUNT] = {0xff80cbc5, 0xff8599c5, 0xffba97b2,
	                                                                        0xffb9ca86, 0xffbd9c8a};

	uint32_t result = Spell::Process();
	if (PuttingOutFireReaction != NULL && PuttingOutFireReaction->IsAvailable() != true)
	{
		PuttingOutFireReaction = NULL;
	}
	if (ClosedDown)
	{
		return result;
	}

	GMagicWaterInfo* info = static_cast<GMagicWaterInfo*>(GetMagicInfo());
	LHPoint          splash(SpellCastPos.x * SPELL_WATER_METRES_PER_MAP_UNIT,
	                        SpellCastPos.altitude + LH3DIsland::GetAltitude(SpellCastPos),
	                        SpellCastPos.z * SPELL_WATER_METRES_PER_MAP_UNIT);
	float            splashRadius =
		GAME_FLOAT_RAND(SPELL_WATER_SPLASH_RADIUS_RAND_LINE, info->GetConeRadius()) * SPELL_WATER_SPLASH_RADIUS_SCALE +
		SPELL_WATER_SPLASH_RADIUS_MINIMUM;
	float splashAngle = GAME_FLOAT_RAND(SPELL_WATER_SPLASH_ANGLE_RAND_LINE, TWO_PI);
	splash.x += cosf(splashAngle) * splashRadius;
	splash.z += sinf(splashAngle) * splashRadius;

	MapCoords splashCell;
	splashCell.x = (int32_t)(splash.x * SPELL_WATER_MAP_UNITS_PER_METRE);
	splashCell.z = (int32_t)(splash.z * SPELL_WATER_MAP_UNITS_PER_METRE);
	splashCell.altitude = 0.0f;
	splash.y = LH3DIsland::GetAltitude(splashCell) + SPELL_WATER_SPLASH_HEIGHT;
	SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_ATOM, splash));

	MapCoords cell = splashCell;
	long      spiralX = 1;
	long      spiralZ = 1;
	for (int step = 0; step < SPELL_WATER_SPLASH_CELL_COUNT; step++)
	{
		for (SafeMapCellIterator it = cell.GetFirstSafeIterator(); it.object != NULL;)
		{
			Object* object = it.object;
			float   distance = object->Pos.GetDistance(splashCell) - object->GetRadius();
			if (GetPower() * SPELL_WATER_REACH_PER_POWER > distance)
			{
				object->ApplyWaterSpell(this);
			}
			it.object = it.next;
			if (it.object != NULL)
			{
				it.next = it.object->GetMapChild(*it.cell);
			}
			it.SafeMoveToMobileObsIfNeededAndPoss();
		}
		cell += *GUtils::Spiral(spiralX, spiralZ);
	}

	if (info->GetRippleEvery() < Age - LastRippleAge)
	{
		LastRippleAge = Age;
		uint32_t colour = rippleColours[GAME_RAND(SPELL_WATER_RIPPLE_RAND_LINE, SPELL_WATER_RIPPLE_COLOUR_COUNT)];
		float    angle = GAME_FLOAT_RAND(SPELL_WATER_RIPPLE_RAND_LINE, TWO_PI);
		float    scale = info->GetSplashScale();
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos = splash;
				GWater::g_circle[i].Growth = scale;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = 1.0f;
				GWater::g_circle[i].Frame = SPELL_WATER_CIRCLE_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = colour;
				GWater::g_circle[i].AgeSpeed = 1.0f;
				GWater::g_count_activated_circle++;
				break;
			}
		}
	}
	return result;
}
