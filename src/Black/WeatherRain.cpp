#include "Climate.h"
#include "GameInfo.h"
#include "Rand.h"

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For LH3DSky::OldSkoolTime2Time */

namespace
{
const float   CLIMATE_TURNS_RAINING_PER_UNIT = 100.0f;
const uint8_t RAIN_FLAG_RAINING = 1;
const double  RAIN_RANDOM_SCALE = 0.02;
const float   RAIN_MAX = 1.0f;

int GetHourIndex()
{
	return (int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime());
}
} // namespace

RainInfo::RainInfo() : Rain(0.0f), TurnsSinceRain(0), TurnsRaining(0), Raining(0) {}

void RainInfo::Init(float time_raining, float rain)
{
	TurnsRaining = (long)(time_raining * CLIMATE_TURNS_RAINING_PER_UNIT);
	Rain = rain;
}

void RainInfo::Reset()
{
	TurnsSinceRain = 0;
	Rain = 0.0f;
}

void RainInfo::Process(float time_raining, float rain)
{
	if ((Raining & RAIN_FLAG_RAINING) != 0)
	{
		TurnsRaining++;
		return;
	}
	TurnsSinceRain++;
	TurnsRaining--;
	if (TurnsRaining < 0)
	{
		TurnsRaining = 0;
	}
	float month_adjustment = RainMonthAdjustment[(int)GGameInfo::Info.GetMonth()];
	float hour_adjustment = RainHourAdjustment[GetHourIndex()];
	float random_time = GAME_FLOAT_RAND(61, (float)(time_raining * RAIN_RANDOM_SCALE));
	float random_rain = GAME_FLOAT_RAND(61, (float)(rain * RAIN_RANDOM_SCALE));
	Rain = (RainGain + 1.0f) * Rain + (random_rain + random_time) + hour_adjustment + month_adjustment;
	if (Rain > RAIN_MAX)
	{
		Rain = RAIN_MAX;
	}
}
