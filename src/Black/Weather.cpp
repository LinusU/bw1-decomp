#include "Weather.h"
#include "ClimateInfo.h"
#include "WeatherInfo.h"
#include "Climate.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Rand.h"
#include "Utils.h"

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>  /* For LH3DAtmos */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DSky.h>    /* For LH3DSky */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>  /* For LH3DStorm */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include <math.h>   /* For cos, exp, sin, sqrt */
#include <stddef.h> /* For NULL */
#include <string.h> /* For memcpy */

namespace
{
const float    CLIMATE_DEFAULT_RADIUS = 5120.0f;
const uint16_t CLIMATE_DEFAULT_CELL = 0x100;
const uint32_t CLIMATE_DEFAULT_FIELD_0x68 = 500;
const float    CLIMATE_DEFAULT_FIELD_0x70 = 1.0f;
const float    CLIMATE_DEFAULT_FIELD_0x74 = 5.0f;
const float    CLIMATE_DEFAULT_FIELD_0x78 = 60.0f;
const uint32_t CLIMATE_INITIAL_MAX_STORMS = 10;
const float    CLIMATE_STORMS_PER_RADIUS = 0.001f;
const double   CLIMATE_STORM_INTERVAL_SCALE = 1.0 / 30.0;
const double   CLIMATE_STORM_INTERVAL_BIAS = 0.5;
const float    WIND_UNITS_PER_METRE = 0.125f;
const float    CLIMATE_STORM_WIND_SCALE = 0.01f;
const double   CLIMATE_TURNS_RAINING_SCALE = 0.01;
const float    CLIMATE_RAIN_STORM_START = 1.0f;
const uint8_t  RAIN_FLAG_RAINING = 1;
const float    CLIMATE_STORM_START_HEIGHT = 300.0f;
const float    CLIMATE_STORM_FADE = 10.0f;
const float    CLIMATE_STORM_MIN_TIME = 20.0f;
const float    CLIMATE_STORM_INTENSITY = 1.0f;
const float    CLIMATE_STORM_TIME_PER_TURN = 10.0f;
const float    CLIMATE_STORM_OUTER_RADIUS_SCALE = 1.1f;
const uint32_t CLIMATE_STORM_MIN_RADIUS = 160;
const uint32_t CLIMATE_STORM_MAX_RADIUS = 900;
const uint32_t CLIMATE_GLOBAL_STORM_RADIUS_RANGE = 1000;
const float    CLIMATE_STORM_TEMPERATURE_CENTRE = 30.0f;
const float    CLIMATE_STORM_TEMPERATURE_SPREAD = 1.0f / 15.0f;
const float    CLIMATE_STORM_CLOUD_SPREAD = 0.2f;
const float    CLIMATE_STORM_PERCENT = 100.0f;
const float    CLIMATE_STORM_RADIUS_METRES_PER_CELL = 10.0f;
const float    CLIMATE_STORM_SPAWN_RADIUS_SCALE = 0.1f;
const uint32_t CLIMATE_STORM_GLOBAL_MAP_CELLS = 0x200;
const int      CLIMATE_STORM_PLACEMENT_ATTEMPTS = 20;
const int      CLIMATE_RAIN_PADDING_BYTES = 3;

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

const float WEATHER_THING_STORM_HEIGHT = 500.0f;

int8_t ReadInfoValue(const GWeatherInfo* info, WEATHER_THING_INFO_OFFSET offset)
{
	return (int8_t)*(int32_t*)&info->field_0x10[offset];
}

int8_t ClipToByte(int value)
{
	return (int8_t)WeatherInfo::Clip(value);
}

GClimate* GetGlobalClimate()
{
	return GGame::g_game->climate;
}

// The point on the landscape at the centre of the cell a climate sits in.
LHPoint GetClimateCentre(const GClimate* climate)
{
	return LHPoint((float)(climate->Pos.MapX() * MAP_COORDS_METRES_PER_CELL), 0.0f,
	               (float)(climate->Pos.MapZ() * MAP_COORDS_METRES_PER_CELL));
}

// How far into its life a storm may get before it has to start fading out.
float StormFadeOutLifetime(const LH3DStorm* storm)
{
	return storm->Info.Time - storm->Info.Fade * 2.0f;
}
} // namespace

// BW1W120 00c24758
bool GWeather::StormCreationActive = true;
// BW1W120 00c24759
bool GWeather::ClimateActive = true;

// BW1W120 00c2475c
long GClimate::NextId = 1;
// BW1W120 00dcb8b8
long GClimate::LastDay;
// BW1W120 00dcb8bc
uint32_t GClimate::LastSeason;
// BW1W120 00dcb8c0
uint32_t GClimate::Season;

// BW1W120 00dcb8dc
float RainMonthAdjustment[CLIMATE_MONTHS_PER_YEAR + 1];
// BW1W120 00dcb910
float RainHourAdjustment[CLIMATE_HOURS_PER_DAY];
// BW1W120 00dcb970
float RainGain;

GWeatherInfo GWeatherInfo::Infos[WEATHER_INFO_LAST];
GClimateInfo GClimateInfo::Infos[CLIMATE_INFO_LAST];

GBaseInfo* GWeatherInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = WEATHER_INFO_LAST;
	return Infos;
}

GWeatherInfo::~GWeatherInfo() {}

GWeather::~GWeather() {}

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
	return NEW(63) GWeather(storm_info);
}

GBaseInfo* GClimateInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = CLIMATE_INFO_LAST;
	return Infos;
}

GClimateInfo::~GClimateInfo() {}

GClimate::GClimate(int unused)
{
	Pos.x = 0;
	Pos.z = 0;
	Pos.altitude = 0.0f;
	field_0x58 = 0;
	Storms.head.Clear();
	Storms.count = 0;
	if (GetGlobalClimate() != NULL)
	{
		GetGlobalClimate()->ToBeDeleted(0);
		GGame::g_game->climate = NULL;
	}
	Info = GClimateInfo::GetInfo();
	uint32_t season = GGameInfo::Info.GetSeason();
	Rain.Init(Info->RainTime[season], Info->Rain[season]);
	season = GGameInfo::Info.GetSeason();
	Temp.Init(Info->MinTemperature[season], Info->MaxTemperature[season]);
	Wind.Init();
	InnerRadius = CLIMATE_DEFAULT_RADIUS;
	OuterRadius = CLIMATE_DEFAULT_RADIUS;
	Pos.CellX = CLIMATE_DEFAULT_CELL;
	Pos.CellZ = CLIMATE_DEFAULT_CELL;
	Pos.altitude = 0.0f;
	Id = 0;
	Flags |= CLIMATE_FLAG_DISABLED;
	field_0x58 = CLIMATE_INITIAL_MAX_STORMS;
	GGame::g_game->climate = this;
	field_0x7c = CLIMATE_DEFAULT_FIELD_0x74;
	field_0x74 = CLIMATE_DEFAULT_FIELD_0x74;
	field_0x70 = CLIMATE_DEFAULT_FIELD_0x70;
	field_0x80 = CLIMATE_DEFAULT_FIELD_0x78;
	field_0x78 = CLIMATE_DEFAULT_FIELD_0x78;
	field_0x68 = CLIMATE_DEFAULT_FIELD_0x68;
	field_0x6c = (float)(Info->StormInterval[Season] * CLIMATE_STORM_INTERVAL_SCALE + CLIMATE_STORM_INTERVAL_BIAS);
}

GClimate::GClimate(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius,
                   float rotation, long id)
{
	Pos.x = coords.x;
	Pos.z = coords.z;
	Pos.altitude = coords.altitude;
	field_0x58 = 0;
	Storms.head.Clear();
	Storms.count = 0;
	Info = info;
	InnerRadius = inner_radius;
	OuterRadius = outer_radius;
	if (inner_radius > outer_radius)
	{
		InnerRadius = outer_radius;
		OuterRadius = inner_radius;
	}
	uint32_t season = GGameInfo::Info.GetSeason();
	Rain.Init(Info->RainTime[season], Info->Rain[season]);
	season = GGameInfo::Info.GetSeason();
	Temp.Init(Info->MinTemperature[season], Info->MaxTemperature[season]);
	Wind.Init();
	Wind.Angle = rotation;
	field_0x58 = (uint32_t)(outer_radius * CLIMATE_STORMS_PER_RADIUS + 1.0f);
	Flags &= ~CLIMATE_FLAG_DISABLED;
	if (NextId == id)
	{
		Id = NextId++;
	}
	else
	{
		if (NextId < id)
		{
			NextId = id + 1;
		}
		Id = id;
	}
	field_0x7c = CLIMATE_DEFAULT_FIELD_0x74;
	field_0x74 = CLIMATE_DEFAULT_FIELD_0x74;
	field_0x70 = CLIMATE_DEFAULT_FIELD_0x70;
	field_0x80 = CLIMATE_DEFAULT_FIELD_0x78;
	field_0x78 = CLIMATE_DEFAULT_FIELD_0x78;
	field_0x68 = CLIMATE_DEFAULT_FIELD_0x68;
	field_0x84 = 0;
	field_0x6c = (float)(Info->StormInterval[Season] * CLIMATE_STORM_INTERVAL_SCALE + CLIMATE_STORM_INTERVAL_BIAS);
}

GClimate* GClimate::Create(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius,
                           float rotation, long id)
{
	GClimate* climate;
	if (id == 0)
	{
		climate = NEW(212) GClimate(0);
	}
	else
	{
		climate = NEW(216) GClimate(coords, info, inner_radius, outer_radius, rotation, id);
	}
	if (climate != NULL)
	{
		GGame::g_game->GameLists.climates.Add(climate);
	}
	return climate;
}

GClimate::~GClimate() {}

void GClimate::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.climates.Remove(this);
	LHLinkedNode<LH3DStorm*>* node;
	while ((node = Storms.head.Get()) != NULL)
	{
		LH3DStorm* storm = node->payload;
		Storms.Remove(storm);
		if (storm != NULL)
		{
			delete storm;
		}
	}
	GameThing::ToBeDeleted(delete_now);
}

WeatherInfo GClimate::GetWeather(const LHPoint& point, bool recalc)
{
	return ComputeWeather(point, recalc);
}

bool GClimate::IsRaining(const LHPoint& point)
{
	if (GetGlobalClimate() == NULL)
	{
		return false;
	}
	return GetWeather(point, false).Rain > 0;
}

bool GClimate::IsSnowing(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return false;
	}
	return GetWeather(pos, false).Snow > 0;
}

float GClimate::GetRain(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return 0.0f;
	}
	return (float)GetWeather(pos, false).Rain;
}

float GClimate::GetSnow(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return 0.0f;
	}
	return (float)GetWeather(pos, false).SnowDepth;
}

float GClimate::GetMaxRainingOrSnowing(const LHPoint& point)
{
	WeatherInfo weather = GetWeather(point, false);
	return (float)max(weather.Rain, weather.SnowDepth);
}

WeatherInfo GClimate::ComputeWeather(const LHPoint& point, bool recalc)
{
	if (GetGlobalClimate() == NULL)
	{
		GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	WeatherInfo atmosphere = recalc ? LH3DAtmos::GetWeatherSmooth(point, 1) : LH3DAtmos::GetWeather(point, 1);
	GClimate*   global = GetGlobalClimate();

	WeatherInfo offset;
	memset(&offset, 0, sizeof(offset));
	offset.Temperature = (int8_t)(int)global->Temp.ActualTemp;
	offset.WindX = (int8_t)(int)(global->Wind.X + offset.WindX);
	offset.WindZ = (int8_t)(int)(global->Wind.Z + offset.WindZ);

	for (LHLinkedNode<GClimate*>* node = GGame::g_game->GameLists.climates.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		GClimate* climate = node->payload;
		if (climate == NULL)
		{
			continue;
		}
		float x = (float)climate->Pos.x * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		float z = (float)climate->Pos.z * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		if (x - climate->OuterRadius > point.x || x + climate->OuterRadius < point.x ||
		    z - climate->OuterRadius > point.z || z + climate->OuterRadius < point.z)
		{
			continue;
		}
		float dx = point.x - x;
		float dz = point.z - z;
		float distance_squared = dz * dz + dx * dx;
		if (distance_squared > climate->OuterRadius * climate->OuterRadius)
		{
			continue;
		}
		float influence;
		if (distance_squared <= climate->InnerRadius * climate->InnerRadius)
		{
			influence = 1.0f;
		}
		else
		{
			influence =
				1.0f - (sqrt(distance_squared) - climate->InnerRadius) / (climate->OuterRadius - climate->InnerRadius);
		}
		influence = min(1.0f, max(0.0f, influence));
		offset.Temperature = (int8_t)(int)((int)(int8_t)(int)climate->Temp.ActualTemp * influence + offset.Temperature);
		offset.WindX = (int8_t)(int)((int)(int8_t)(int)climate->Wind.X * influence + offset.WindX);
		offset.WindZ = (int8_t)(int)((int)(int8_t)(int)climate->Wind.Z * influence + offset.WindZ);
	}

	WeatherInfo result;
	result.Temperature = ClipToByte(atmosphere.Temperature + offset.Temperature);
	result.Rain = ClipToByte(atmosphere.Rain + offset.Rain);
	result.Snow = ClipToByte(atmosphere.Snow + offset.Snow);
	result.Cloud = ClipToByte(atmosphere.Cloud + offset.Cloud);
	result.WindX = ClipToByte(atmosphere.WindX + offset.WindX);
	result.WindZ = ClipToByte(atmosphere.WindZ + offset.WindZ);
	result.SnowDepth = ClipToByte(atmosphere.SnowDepth + offset.SnowDepth);
	result.Time = 0;
	return result;
}

void GClimate::MoveStormByWind(LH3DStorm* storm, float time)
{
	WeatherInfo weather = ComputeWeather(storm->Info.Pos, false);
	storm->Info.Pos.x += (float)weather.WindX * time;
	storm->Info.Pos.z += (float)weather.WindZ * time;
}

float GClimate::GetTemp(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).Temperature;
}

float GClimate::GetWindX(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).WindX;
}

float GClimate::GetWindZ(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).WindZ;
}

LHPoint GClimate::GetWindAtPoint(const LHPoint* point, bool recalc)
{
	WeatherInfo weather = GetWeather(*point, recalc);
	return LHPoint((float)weather.WindX * WIND_UNITS_PER_METRE, 0.0f, (float)weather.WindZ * WIND_UNITS_PER_METRE);
}

void GClimate::ProcessAll()
{
	if (GetGlobalClimate() == NULL)
	{
		GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	if (GetGlobalClimate() == NULL)
	{
		return;
	}
	bool new_day = false;
	if (LastDay != (long)GGameInfo::Info.GetDay())
	{
		new_day = true;
		LastDay = (long)GGameInfo::Info.GetDay();
		if (LastSeason != GGameInfo::Info.GetSeason())
		{
			Season = GGameInfo::Info.GetSeason();
			LastSeason = Season;
		}
	}
	for (GClimate* climate = GGame::g_game->GameLists.climates.FindNext(NULL); climate != NULL;
	     climate = GGame::g_game->GameLists.climates.FindNext(climate))
	{
		climate->Process(new_day);
	}
}

void GClimate::Process(bool new_day)
{
	if (GetGlobalClimate() == NULL)
	{
		GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	if (GWeather::ClimateActive)
	{
		Temp.Process(Info->MinTemperature[Season], Info->MaxTemperature[Season]);
	}
	LH3DStorm* storm = Storms.GetHead();
	while (storm != NULL)
	{
		if (LH3DStorm::ValidateStormPointer(storm) == NULL)
		{
			Storms.Remove(storm);
			if (Storms.count > 0)
			{
				storm = Storms.GetHead();
			}
			else
			{
				Rain.Raining &= ~RAIN_FLAG_RAINING;
			}
		}
		else
		{
			WeatherInfo wind = LH3DAtmos::GetWeather(storm->Info.Pos, 1);
			storm->Info.Pos.x += (float)wind.WindX * CLIMATE_STORM_WIND_SCALE;
			storm->Info.Pos.z += (float)wind.WindZ * CLIMATE_STORM_WIND_SCALE;
			if (new_day)
			{
				if ((Flags & CLIMATE_FLAG_DISABLED) != 0)
				{
					// The global climate cuts short storms that wander into a local climate.
					for (GClimate* other = GGame::g_game->GameLists.climates.FindNext(NULL); other != NULL;
					     other = GGame::g_game->GameLists.climates.FindNext(other))
					{
						if (GUtils::GetDistance(GetClimateCentre(other), storm->Info.Pos) < other->OuterRadius &&
						    StormFadeOutLifetime(storm) > storm->Lifetime)
						{
							storm->Lifetime = StormFadeOutLifetime(storm);
							Rain.Rain = CLIMATE_RAIN_STORM_START;
							break;
						}
					}
				}
				else if (!(GUtils::GetDistance(GetClimateCentre(this), storm->Info.Pos) <= OuterRadius) &&
				         StormFadeOutLifetime(storm) > storm->Lifetime)
				{
					storm->Lifetime = StormFadeOutLifetime(storm);
					Rain.Rain = CLIMATE_RAIN_STORM_START;
				}
				if (Info->Rain[Season] < (double)Rain.TurnsRaining * CLIMATE_TURNS_RAINING_SCALE &&
				    StormFadeOutLifetime(storm) > storm->Lifetime)
				{
					storm->Lifetime = StormFadeOutLifetime(storm);
				}
			}
		}
		storm = Storms.FindNext(storm);
	}
	if (new_day && GWeather::ClimateActive)
	{
		Rain.Process(Info->RainTime[Season], Info->Rain[Season]);
		Wind.Process(Info->field_0x80[Season], Info->StormInterval[Season], Rain.Rain);
		if (Rain.Rain == CLIMATE_RAIN_STORM_START && GWeather::StormCreationActive)
		{
			CreateStorm();
		}
	}
}

MapCoords GClimate::FindWhereToCreateStorm()
{
	MapCoords coords;
	int       attempts = 0;
	bool      accepted;
	do
	{
		accepted = true;
		if ((Flags & CLIMATE_FLAG_DISABLED) == 0)
		{
			float angle = GAME_FLOAT_RAND(868, TWO_PI);
			float fraction = GAME_FLOAT_RAND(870, 1.0f);
			float distance = fraction * fraction * InnerRadius * CLIMATE_STORM_SPAWN_RADIUS_SCALE;
			coords.SetMapX((uint16_t)(int)(cos(angle) * distance + Pos.MapX()));
			coords.SetMapZ((uint16_t)(int)(sin(angle) * distance + Pos.MapZ()));
			coords.altitude = 0.0f;
		}
		else
		{
			coords.SetMapX((uint16_t)GAME_RAND(888, CLIMATE_STORM_GLOBAL_MAP_CELLS));
			coords.SetMapZ((uint16_t)GAME_RAND(889, CLIMATE_STORM_GLOBAL_MAP_CELLS));
			coords.altitude = 0.0f;
			LHPoint spot(coords.x * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL),
			             LH3DIsland::GetAltitude(coords) + coords.altitude,
			             coords.z * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL));
			for (GClimate* other = GGame::g_game->GameLists.climates.FindNext(NULL); other != NULL;
			     other = GGame::g_game->GameLists.climates.FindNext(other))
			{
				LHPoint centre(other->Pos.x * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL),
				               LH3DIsland::GetAltitude(other->Pos) + other->Pos.altitude,
				               other->Pos.z * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL));
				if (GUtils::GetDistance(centre, spot) < OuterRadius)
				{
					accepted = false;
					break;
				}
			}
		}
		attempts++;
	} while (accepted && attempts < CLIMATE_STORM_PLACEMENT_ATTEMPTS && coords.IsWater() == 1);
	return coords;
}

void GClimate::CreateStorm()
{
	if ((float)Rain.TurnsRaining * CLIMATE_TURNS_RAINING_SCALE >= Info->Rain[Season])
	{
		Rain.Reset();
		return;
	}
	if (Storms.count >= field_0x58)
	{
		return;
	}
	MapCoords spot = FindWhereToCreateStorm();
	LHPoint   storm_pos(spot.x * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL),
	                    LH3DIsland::GetAltitude(spot) + spot.altitude,
	                    spot.z * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL));
	LHPoint   climate_pos(Pos.x * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL),
	                      LH3DIsland::GetAltitude(Pos) + Pos.altitude,
	                      Pos.z * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL));
	uint32_t  radius = (Flags & CLIMATE_FLAG_DISABLED) != 0 ? GAME_RAND(969, CLIMATE_GLOBAL_STORM_RADIUS_RANGE)
	                                                        : (uint32_t)GUtils::GetDistance(storm_pos, climate_pos);
	radius = max(CLIMATE_STORM_MIN_RADIUS, min(radius, CLIMATE_STORM_MAX_RADIUS));
	LHPoint   start(spot.CellX * CLIMATE_STORM_RADIUS_METRES_PER_CELL, CLIMATE_STORM_START_HEIGHT,
	                spot.CellZ * CLIMATE_STORM_RADIUS_METRES_PER_CELL);
	StormInfo info(start, (float)radius, (float)(int)(radius * (double)CLIMATE_STORM_OUTER_RADIUS_SCALE));
	info.Fade = CLIMATE_STORM_FADE;
	info.Time = Info->Rain[Season] * CLIMATE_STORM_TIME_PER_TURN * CLIMATE_STORM_TIME_PER_TURN;
	if (Info->RainTime[Season] >= (float)Rain.TurnsRaining * CLIMATE_TURNS_RAINING_SCALE)
	{
		info.Time = ((double)Info->Rain[Season] * CLIMATE_STORM_PERCENT - (float)Rain.TurnsRaining) *
		            CLIMATE_STORM_TIME_PER_TURN;
	}
	info.Time = max(info.Time, CLIMATE_STORM_MIN_TIME);
	info.Intensity = CLIMATE_STORM_INTENSITY;
	int8_t temperature = (int8_t)(int)Temp.ActualTemp;
	info.Height = (float)field_0x68;
	info.FallSpeed = field_0x6c;
	double warmth = ((double)temperature - CLIMATE_STORM_TEMPERATURE_CENTRE) * CLIMATE_STORM_TEMPERATURE_SPREAD;
	info.Shade = (float)exp(-warmth * warmth);
	info.Weather.Temperature = temperature;
	if ((double)temperature > CLIMATE_STORM_TEMPERATURE_CENTRE || field_0x84 != 0)
	{
		info.SheetLightningMin = field_0x74;
		info.SheetLightningMax = field_0x78;
		info.ForkLightningMin = field_0x7c;
		info.ForkLightningMax = field_0x80;
		info.Shade = (float)field_0x84;
	}
	info.Weather.Cloud = (int8_t)(int)(info.Shade * CLIMATE_STORM_PERCENT);
	if (temperature < 0)
	{
		info.Weather.Snow = (int8_t)CLIMATE_STORM_PERCENT;
		info.Weather.Rain = 0;
	}
	else
	{
		double spread = (double)temperature * CLIMATE_STORM_CLOUD_SPREAD;
		int    snow = (int)(exp(-spread * spread) * CLIMATE_STORM_PERCENT);
		info.Weather.Snow = (int8_t)snow;
		info.Weather.Rain = (int8_t)((int)CLIMATE_STORM_PERCENT - snow);
	}
	info.Weather.WindX = (int8_t)(int)Wind.X;
	info.Weather.WindZ = (int8_t)(int)Wind.Z;
	LH3DStorm* storm = LH3DStorm::CreateStorm(info);
	if (storm != NULL)
	{
		Storms.head.Set(new LHLinkedNode<LH3DStorm*>(storm, Storms.head.Get()));
		Storms.count++;
	}
	Rain.Raining |= RAIN_FLAG_RAINING;
	Rain.Reset();
}

GClimate* GClimate::GetClimateWithId(long id)
{
	for (LHLinkedNode<GClimate*>* node = GGame::g_game->GameLists.climates.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		GClimate* climate = node->payload;
		if (climate == NULL)
		{
			return NULL;
		}
		if (climate->Id == id)
		{
			return climate;
		}
	}
	return NULL;
}

void GClimate::AttachRainInfo(RainInfo& info, long id)
{
	GClimate* climate;
	if (id == 0)
	{
		if (GetGlobalClimate() == NULL)
		{
			GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
		}
		climate = GetGlobalClimate();
	}
	else
	{
		climate = GetClimateWithId(id);
	}
	if (climate != NULL)
	{
		climate->Rain = info;
	}
}

void GClimate::AttachTempInfo(TempInfo& info, long id)
{
	GClimate* climate;
	if (id == 0)
	{
		if (GetGlobalClimate() == NULL)
		{
			GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
		}
		climate = GetGlobalClimate();
	}
	else
	{
		climate = GetClimateWithId(id);
	}
	if (climate != NULL)
	{
		climate->Temp = info;
	}
}

void GClimate::AttachWindInfo(WindInfo& info, long id)
{
	GClimate* climate;
	if (id == 0)
	{
		if (GetGlobalClimate() == NULL)
		{
			GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
		}
		climate = GetGlobalClimate();
	}
	else
	{
		climate = GetClimateWithId(id);
	}
	if (climate != NULL)
	{
		climate->Wind = info;
	}
}

bool32_t GClimate::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Pos);
	file.WriteIt(InnerRadius);
	file.WriteIt(OuterRadius);
	file.WriteIt(Id);
	file.WriteIt(NextId);
	file.WriteInfo((const GBaseInfo*)Info);
	file.WriteIt(LastDay);
	file.WriteIt(Season);
	file.WriteIt(LastSeason);
	file.WriteIt(Rain.Rain);
	file.WriteIt(Rain.TurnsSinceRain);
	file.WriteIt(Rain.TurnsRaining);
	file.WriteIt(Rain.Raining);
	uint8_t padding[CLIMATE_RAIN_PADDING_BYTES];
	memset(padding, 0, sizeof(padding));
	file.WriteIt(padding);
	file.WriteIt(Temp.ActualTemp);
	file.WriteIt(Temp.GoalTemp);
	file.WriteIt(Wind.X);
	file.WriteIt(Wind.Z);
	file.WriteIt(Wind.Angle);
	file.WriteIt(field_0x58);
	uint8_t flags = (uint8_t)Flags;
	file.WriteIt(flags);
	uint32_t count = 0;
	for (LHLinkedNode<LH3DStorm*>* count_node = Storms.head.Get(); count_node != NULL;
	     count_node = count_node->next.Get())
	{
		count++;
	}
	file.WriteIt(count);
	for (LHLinkedNode<LH3DStorm*>* storm_node = Storms.head.Get(); storm_node != NULL;
	     storm_node = storm_node->next.Get())
	{
		LH3DStorm* storm = storm_node->payload;
		file.WriteIt(storm->Info.Pos);
		file.WriteIt(storm->Info);
		file.WriteIt(storm->Lifetime);
		file.WriteIt(storm->Speed);
		file.WriteIt(storm->Destination);
	}
	file.WriteIt(field_0x68);
	file.WriteIt(field_0x6c);
	file.WriteIt(field_0x70);
	file.WriteIt(field_0x74);
	file.WriteIt(field_0x78);
	file.WriteIt(field_0x7c);
	file.WriteIt(field_0x80);
	file.WriteIt(field_0x84);
	return true;
}

bool32_t GClimate::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Pos);
	file.ReadIt(InnerRadius);
	file.ReadIt(OuterRadius);
	file.ReadIt(Id);
	file.ReadIt(NextId);
	file.ReadInfo((const GBaseInfo**)&Info);
	file.ReadIt(LastDay);
	file.ReadIt(Season);
	file.ReadIt(LastSeason);
	file.ReadIt(Rain.Rain);
	file.ReadIt(Rain.TurnsSinceRain);
	file.ReadIt(Rain.TurnsRaining);
	file.ReadIt(Rain.Raining);
	uint8_t padding[CLIMATE_RAIN_PADDING_BYTES];
	file.ReadIt(padding);
	file.ReadIt(Temp.ActualTemp);
	file.ReadIt(Temp.GoalTemp);
	file.ReadIt(Wind.X);
	file.ReadIt(Wind.Z);
	file.ReadIt(Wind.Angle);
	file.ReadIt(field_0x58);
	uint8_t flags;
	file.ReadIt(flags);
	Flags = flags;
	uint32_t count;
	file.ReadIt(count);
	for (uint32_t i = 0; i < count; i++)
	{
		LHPoint position;
		file.ReadIt(position);
		StormInfo info(position, 0.0f, 0.0f);
		file.ReadIt(info);
		LH3DStorm* storm = LH3DStorm::CreateStorm(info);
		file.ReadIt(storm->Lifetime);
		file.ReadIt(storm->Speed);
		file.ReadIt(storm->Destination);
		Storms.AddToEnd(storm);
	}
	file.ReadIt(field_0x68);
	file.ReadIt(field_0x6c);
	file.ReadIt(field_0x70);
	file.ReadIt(field_0x74);
	file.ReadIt(field_0x78);
	file.ReadIt(field_0x7c);
	file.ReadIt(field_0x80);
	file.ReadIt(field_0x84);
	return true;
}
