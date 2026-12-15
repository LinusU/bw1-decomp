#include "GameTimeConstants.h"
#include "WeatherThing.h"
#include "Climate.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "LHInetWeather.h"
#include "Landscape.h"
#include "Rand.h"
#include "Weather.h"
#include "WeatherInfo.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DSky.h>    /* For LH3DSky::OldSkoolTime2Time */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include <stdlib.h> /* For abs */

const float WEATHER_THING_WIND_STEP = 0.01f;
const float WEATHER_THING_METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;
const float WEATHER_THING_PERCENT = 100.0f;
const float WEATHER_THING_WIND_SCALE = 8.0f;
const int   WEATHER_THING_WIND_LIMIT = 127;

const double TEMPERATURE_STEP_PER_DEGREE = 0.1;

// Temperature over the day, from midnight, and temperature scale over the year, from January.
const float DayTemperatureCurve[CLIMATE_HOURS_PER_DAY] = {
	0.5f, 0.4f, 0.3f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f,
	1.0f, 1.1f, 1.2f, 1.3f, 1.5f, 1.2f, 1.1f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f,
};
const float MonthTemperatureScale[CLIMATE_MONTHS_PER_YEAR + 1] = {
	0.0f, 0.1f, 0.0f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 0.7f, 0.4f, 0.3f, 0.2f,
};

// BW1W120 00770ea0
LH3DStorm* CreateScriptStorm(const LHPoint& pos, float inner_radius, float outer_radius, float time,
                             const GWeatherInfo* info);

namespace
{
int8_t ClampWind(int value)
{
	if (value < -WEATHER_THING_WIND_LIMIT)
	{
		return (int8_t)-WEATHER_THING_WIND_LIMIT;
	}
	return (int8_t)min(WEATHER_THING_WIND_LIMIT, value);
}

float DayAndMonthTemperature(float min_temp, float max_temp)
{
	int hour = (int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime());
	int month = (int)GGameInfo::Info.GetMonth();
	return DayTemperatureCurve[hour] * MonthTemperatureScale[month] * (max_temp - min_temp) + min_temp;
}
} // namespace

TempInfo::TempInfo() : ActualTemp(0.0f), GoalTemp(0.0f) {}

void TempInfo::Init(float min_temp, float max_temp)
{
	ActualTemp = DayAndMonthTemperature(min_temp, max_temp);
	GoalTemp = ActualTemp;
}

void TempInfo::Process(float min_temp, float max_temp)
{
	GoalTemp = DayAndMonthTemperature(min_temp, max_temp);
	double step = abs((long)GoalTemp) * TEMPERATURE_STEP_PER_DEGREE;
	if (GoalTemp > ActualTemp)
	{
		ActualTemp = (float)(ActualTemp + step);
	}
	else
	{
		ActualTemp = (float)(ActualTemp - step);
	}
}

WeatherThing::WeatherThing(const MapCoords& coords, float inner_radius, float outer_radius, float time,
                           const GWeatherInfo* info)
	: Storm(NULL), AffectedByWind(0)
{
	LHPoint pos((float)coords.x * WEATHER_THING_METRES_PER_MAP_UNIT, LH3DIsland::GetAltitude(coords) + coords.altitude,
	            (float)coords.z * WEATHER_THING_METRES_PER_MAP_UNIT);
	GGame::g_game->GameLists.WeatherThings.AddToFirst(this);
	Storm = CreateScriptStorm(pos, inner_radius, outer_radius, time, info);
	if (Storm != NULL)
	{
		Info = Storm->Info;
	}
}

void WeatherThing::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.WeatherThings.Remove(this);
	if (Storm != NULL)
	{
		LH3DStorm::KillStorm(Storm);
		Storm = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

void WeatherThing::ProcessWeatherThings()
{
	bool32_t any_active = false;
	for (WeatherThing* thing = GGame::g_game->GameLists.WeatherThings.Get(); thing != NULL;)
	{
		WeatherThing* next = thing->next.Get();
		if (thing->IsAvailable())
		{
			any_active |= thing->Process();
		}
		thing = next;
	}
	// Scripted storms take over from the internet weather while any is alive.
	if (any_active != LHInetWeather::Weather.IsPaused())
	{
		LHInetWeather::Weather.SetCommand(any_active ? LH_INETWEATHER_COMMAND_PAUSE : LH_INETWEATHER_COMMAND_RESUME);
	}
}

WeatherThing* WeatherThing::Create(const MapCoords& coords, const GWeatherInfo* info, float inner_radius,
                                   float outer_radius, float time)
{
	return NEW(71) WeatherThing(coords, inner_radius, outer_radius, time, info);
}

bool32_t WeatherThing::Process()
{
	if (Storm != NULL)
	{
		Storm = LH3DStorm::ValidateStormPointer(Storm);
	}
	if (Storm == NULL)
	{
		if (!IsInScript())
		{
			ToBeDeleted(0);
		}
		return false;
	}
	if (AffectedByWind)
	{
		GClimate::MoveStormByWind(Storm, WEATHER_THING_WIND_STEP);
	}
	GLandscape::ConvertLandscapePointToMapCoord(Storm->Info.Pos, Pos);
	Info = Storm->Info;
	return true;
}

void WeatherThing::SetPos(const MapCoords& coords)
{
	if (Storm != NULL)
	{
		Storm->Info.Pos.y = LH3DIsland::GetAltitude(coords) + coords.altitude;
		Storm->Info.Pos.x = (float)coords.x * WEATHER_THING_METRES_PER_MAP_UNIT;
		Storm->Info.Pos.z = (float)coords.z * WEATHER_THING_METRES_PER_MAP_UNIT;
	}
	Pos = coords;
}

void WeatherThing::SetSize(float inner_radius, float outer_radius)
{
	Info.InnerRadius = inner_radius;
	Info.OuterRadius = outer_radius;
	UpdateStats();
}

SCRIPT_OBJECT_TYPE WeatherThing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_WEATHER_THING;
}

void WeatherThing::UpdateStats()
{
	if (Storm != NULL)
	{
		Storm->Info = Info;
	}
	else
	{
		Storm = NEW(63) GWeather(Info);
	}
	Storm->ForkTimer = GAME_FLOAT_RAND(153, Storm->Info.ForkLightningMax - Storm->Info.ForkLightningMin) +
	                   Storm->Info.ForkLightningMin;
	Storm->SheetTimer = GAME_FLOAT_RAND(154, Storm->Info.SheetLightningMax - Storm->Info.SheetLightningMin) +
	                    Storm->Info.SheetLightningMin;
}

void WeatherThing::SetProperties(float temperature, float rainfall, float snowfall, float overcast, float fall_speed)
{
	Info.Weather.Temperature = (int8_t)(int)temperature;
	Info.Weather.Rain = (int8_t)(int)(rainfall * WEATHER_THING_PERCENT);
	Info.Weather.Snow = (int8_t)(int)(snowfall * WEATHER_THING_PERCENT);
	Info.Weather.Cloud = (int8_t)(int)(overcast * WEATHER_THING_PERCENT);
	Info.FallSpeed = fall_speed;
	UpdateStats();
}

void WeatherThing::SetTimes(float time, float fade)
{
	Info.Time = time;
	Info.Fade = fade;
	UpdateStats();
}

void WeatherThing::SetMovement(const LHPoint& velocity)
{
	Info.Weather.WindX = ClampWind((int)(velocity.x * WEATHER_THING_WIND_SCALE));
	Info.Weather.WindZ = ClampWind((int)(velocity.z * WEATHER_THING_WIND_SCALE));
	UpdateStats();
}

void WeatherThing::SetClouds(float shade, int clouds, float height)
{
	Info.Shade = shade;
	Info.Clouds = clouds;
	Info.Height = height;
	UpdateStats();
}

void WeatherThing::SetLightning(float sheet_min, float sheet_max, float fork_min, float fork_max)
{
	Info.SheetLightningMin = sheet_min;
	Info.SheetLightningMax = sheet_max;
	Info.ForkLightningMin = fork_min;
	Info.ForkLightningMax = fork_max;
	UpdateStats();
}

void WeatherThing::SetMoveTo(const LHPoint& point)
{
	if (Storm != NULL)
	{
		Storm->Destination = point;
	}
}

void WeatherThing::SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed)
{
	if (Storm != NULL)
	{
		Storm->Speed = speed_in_metres;
	}
}

float WeatherThing::GetSpeed()
{
	return Storm != NULL ? Storm->Speed : 0.0f;
}

bool32_t WeatherThing::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WriteIt(Info);
	uint32_t hasStorm = Storm != NULL ? 1 : 0;
	file.WriteIt(hasStorm);
	if (Storm != NULL)
	{
		file.WriteIt(Storm->Info.Pos);
		file.WriteIt(Storm->Info);
		file.WriteIt(Storm->Lifetime);
		file.WriteIt(Storm->Speed);
		file.WriteIt(Storm->Destination);
	}
	file.WriteIt(AffectedByWind);
	return true;
}

bool32_t WeatherThing::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadIt(Info);
	uint32_t hasStorm;
	file.ReadIt(hasStorm);
	LH3DStorm* storm = NULL;
	if (hasStorm != 0)
	{
		storm = NEW(280) GWeather;
		file.ReadIt(storm->Info.Pos);
		file.ReadIt(storm->Info);
		file.ReadIt(storm->Lifetime);
		file.ReadIt(storm->Speed);
		file.ReadIt(storm->Destination);
	}
	Storm = storm;
	file.ReadIt(AffectedByWind);
	return true;
}
