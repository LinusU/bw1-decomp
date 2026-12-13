// Native implementation of the weather things that upstream has not decompiled yet.
#include <Black/Climate.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/LHInetWeather.h>
#include <Black/Landscape.h>
#include <Black/Rand.h>
#include <Black/Weather.h>
#include <Black/WeatherInfo.h>
#include <Black/WeatherThing.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <string.h>

#define WEATHER_THING_STORM_ALLOCATION_LINE 280

#define WEATHER_THING_ALLOCATION_LINE              71
#define WEATHER_THING_SCRIPT_STORM_ALLOCATION_LINE 63
#define WEATHER_THING_FORK_TIMER_LINE              153
#define WEATHER_THING_SHEET_TIMER_LINE             154

const float WEATHER_THING_WIND_STEP = 0.01f;
const float WEATHER_THING_METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;
const float WEATHER_THING_STORM_HEIGHT = 500.0f;
const float WEATHER_THING_PERCENT = 100.0f;
const float WEATHER_THING_WIND_SCALE = 8.0f;
const int   WEATHER_THING_WIND_LIMIT = 127;

// Where each atmosphere value sits in a GWeatherInfo record, one 32-bit word each.
enum WEATHER_THING_INFO_OFFSET
{
	WEATHER_THING_INFO_TEMPERATURE = 0x3c,
	WEATHER_THING_INFO_RAIN = 0x40,
	WEATHER_THING_INFO_SNOW = 0x44,
	WEATHER_THING_INFO_CLOUD = 0x48,
	WEATHER_THING_INFO_WIND_X = 0x4c,
	WEATHER_THING_INFO_WIND_Z = 0x50,
};

namespace
{
int8_t ReadInfoValue(const GWeatherInfo* info, WEATHER_THING_INFO_OFFSET offset)
{
	int32_t value;
	memcpy(&value, &info->field_0x10[offset], sizeof(value));
	return (int8_t)value;
}

int8_t ClampWind(int value)
{
	if (value < -WEATHER_THING_WIND_LIMIT)
	{
		return (int8_t)-WEATHER_THING_WIND_LIMIT;
	}
	return (int8_t)min(WEATHER_THING_WIND_LIMIT, value);
}

// BW1W120 00770ea0
LH3DStorm* CreateScriptStorm(const LHPoint& pos, float inner_radius, float outer_radius, float time,
                             const GWeatherInfo* info)
{
	StormInfo storm_info(pos, inner_radius, outer_radius);
	storm_info.Weather.Temperature = ReadInfoValue(info, WEATHER_THING_INFO_TEMPERATURE);
	storm_info.Weather.Rain = ReadInfoValue(info, WEATHER_THING_INFO_RAIN);
	storm_info.Weather.Snow = ReadInfoValue(info, WEATHER_THING_INFO_SNOW);
	storm_info.Weather.Cloud = ReadInfoValue(info, WEATHER_THING_INFO_CLOUD);
	storm_info.Weather.WindX = ReadInfoValue(info, WEATHER_THING_INFO_WIND_X);
	storm_info.Weather.WindZ = ReadInfoValue(info, WEATHER_THING_INFO_WIND_Z);
	storm_info.Height = WEATHER_THING_STORM_HEIGHT;
	storm_info.Time = time;
	return NEW(WEATHER_THING_SCRIPT_STORM_ALLOCATION_LINE) GWeather(storm_info);
}
} // namespace

// BW1W120 007741a0 BW1M119 01085420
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

// BW1W120 00774230 BW1M119 010215e0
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

// BW1W120 007745c0 BW1M119 01021ec0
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

// BW1W120 007747e0 BW1M119 01021a20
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
		storm = NEW(WEATHER_THING_STORM_ALLOCATION_LINE) GWeather;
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

// BW1W120 00774030 BW1M119 015abeb0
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

// BW1W120 007741f0 BW1M119 015abb60
WeatherThing* WeatherThing::Create(const MapCoords& coords, const GWeatherInfo* info, float inner_radius,
                                   float outer_radius, float time)
{
	return NEW(WEATHER_THING_ALLOCATION_LINE) WeatherThing(coords, inner_radius, outer_radius, time, info);
}

// BW1W120 00774130 BW1M119 015abd50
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

// BW1W120 007742e0 BW1M119 015ab980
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

// BW1W120 00774340 BW1M119 015ab920
void WeatherThing::SetSize(float inner_radius, float outer_radius)
{
	Info.InnerRadius = inner_radius;
	Info.OuterRadius = outer_radius;
	UpdateStats();
}

// BW1W120 00774370 BW1M119 015ab790
void WeatherThing::UpdateStats()
{
	if (Storm != NULL)
	{
		Storm->Info = Info;
	}
	else
	{
		Storm = NEW(WEATHER_THING_SCRIPT_STORM_ALLOCATION_LINE) GWeather(Info);
	}
	Storm->ForkTimer =
		GAME_FLOAT_RAND(WEATHER_THING_FORK_TIMER_LINE, Storm->Info.ForkLightningMax - Storm->Info.ForkLightningMin) +
		Storm->Info.ForkLightningMin;
	Storm->SheetTimer =
		GAME_FLOAT_RAND(WEATHER_THING_SHEET_TIMER_LINE, Storm->Info.SheetLightningMax - Storm->Info.SheetLightningMin) +
		Storm->Info.SheetLightningMin;
}

// BW1W120 00774400 BW1M119 015ab6e0
void WeatherThing::SetProperties(float temperature, float rainfall, float snowfall, float overcast, float fall_speed)
{
	Info.Weather.Temperature = (int8_t)(int)temperature;
	Info.Weather.Rain = (int8_t)(int)(rainfall * WEATHER_THING_PERCENT);
	Info.Weather.Snow = (int8_t)(int)(snowfall * WEATHER_THING_PERCENT);
	Info.Weather.Cloud = (int8_t)(int)(overcast * WEATHER_THING_PERCENT);
	Info.FallSpeed = fall_speed;
	UpdateStats();
}

// BW1W120 00774460 BW1M119 015ab680
void WeatherThing::SetTimes(float time, float fade)
{
	Info.Time = time;
	Info.Fade = fade;
	UpdateStats();
}

// BW1W120 00774480 BW1M119 015ab5b0
void WeatherThing::SetMovement(const LHPoint& velocity)
{
	Info.Weather.WindX = ClampWind((int)(velocity.x * WEATHER_THING_WIND_SCALE));
	Info.Weather.WindZ = ClampWind((int)(velocity.z * WEATHER_THING_WIND_SCALE));
	UpdateStats();
}

// BW1W120 00774500 BW1M119 015ab550
void WeatherThing::SetClouds(float shade, int clouds, float height)
{
	Info.Shade = shade;
	Info.Clouds = clouds;
	Info.Height = height;
	UpdateStats();
}

// BW1W120 00774520 BW1M119 015ab4e0
void WeatherThing::SetLightning(float sheet_min, float sheet_max, float fork_min, float fork_max)
{
	Info.SheetLightningMin = sheet_min;
	Info.SheetLightningMax = sheet_max;
	Info.ForkLightningMin = fork_min;
	Info.ForkLightningMax = fork_max;
	UpdateStats();
}

// BW1W120 00774550 BW1M119 015ab470
void WeatherThing::SetMoveTo(const LHPoint& point)
{
	if (Storm != NULL)
	{
		Storm->Destination = point;
	}
}

// BW1W120 00774580 BW1M119 015ab420
void WeatherThing::SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed)
{
	if (Storm != NULL)
	{
		Storm->Speed = speed_in_metres;
	}
}

// BW1W120 007745a0 BW1M119 015ab3d0
float WeatherThing::GetSpeed()
{
	return Storm != NULL ? Storm->Speed : 0.0f;
}
