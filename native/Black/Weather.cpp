// Native implementation of the climate objects that upstream has not decompiled yet.
#include <math.h>
#include <stdlib.h>
#include <stddef.h>

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h>

#include <Black/Climate.h>
#include <Black/ClimateInfo.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/GameOSFile.h>
#include <Black/MapCoords.h>
#include <Black/Rand.h>
#include <Black/Utils.h>
#include <Black/Weather.h>

namespace
{
enum
{
	CLIMATE_HOURS_PER_DAY = 24,
	CLIMATE_MONTHS_PER_YEAR = 12,
	CLIMATE_SAFE_OBJECT_SIZE = 0x88,
};

const float    CLIMATE_TURNS_RAINING_PER_UNIT = 100.0f;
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
const double   TEMPERATURE_STEP_PER_DEGREE = 0.1;
const double   RAIN_RANDOM_SCALE = 0.02;
const float    RAIN_MAX = 1.0f;
const float    WIND_RAIN_CENTRE = 0.5f;
const float    WIND_RAIN_SPREAD = 5.0f;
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

// Rain adjustments over the year and over the day, and the rain's own gain. The original reads them from a data
// block that nothing in the game ever fills, so they stay zero.
float RainMonthAdjustment[CLIMATE_MONTHS_PER_YEAR + 1];
float RainHourAdjustment[CLIMATE_HOURS_PER_DAY];
float RainGain;

// Temperature over the day, from midnight, and temperature scale over the year, from January.
const float DayTemperatureCurve[CLIMATE_HOURS_PER_DAY] = {
	0.5f, 0.4f, 0.3f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f,
	1.0f, 1.1f, 1.2f, 1.3f, 1.5f, 1.2f, 1.1f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f,
};
const float MonthTemperatureScale[CLIMATE_MONTHS_PER_YEAR + 1] = {
	0.0f, 0.1f, 0.0f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 0.7f, 0.4f, 0.3f, 0.2f,
};

int8_t ClipToByte(int value)
{
	return (int8_t)WeatherInfo::Clip(value);
}

int GetHourIndex()
{
	return (int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime());
}

float DayAndMonthTemperature(float min_temp, float max_temp)
{
	int hour = (int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime());
	int month = (int)GGameInfo::Info.GetMonth();
	return DayTemperatureCurve[hour] * MonthTemperatureScale[month] * (max_temp - min_temp) + min_temp;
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

// BW1W120 00770e80 BW1M119 015aa3f0
GWeather::~GWeather() {}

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

// BW1W120 00773d10 BW1M119 015aa600
RainInfo::RainInfo() : Rain(0.0f), TurnsSinceRain(0), TurnsRaining(0), Raining(0) {}

// BW1W120 00773d30 BW1M119 015aa5b0
void RainInfo::Init(float time_raining, float rain)
{
	TurnsRaining = (long)(time_raining * CLIMATE_TURNS_RAINING_PER_UNIT);
	Rain = rain;
}

// BW1W120 00773d50 BW1M119 015aa570
void RainInfo::Reset()
{
	TurnsSinceRain = 0;
	Rain = 0.0f;
}

// BW1W120 00773ec0 BW1M119 015aab40
TempInfo::TempInfo() : ActualTemp(0.0f), GoalTemp(0.0f) {}

// BW1W120 00773d60 BW1M119 010115a0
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

// BW1W120 00773ed0 BW1M119 015aaa30
void TempInfo::Init(float min_temp, float max_temp)
{
	ActualTemp = DayAndMonthTemperature(min_temp, max_temp);
	GoalTemp = ActualTemp;
}

// BW1W120 00773f40 BW1M119 0107a8d0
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

// BW1W120 00774aa0 BW1M119 01011750
void WindInfo::Process(float base_speed, float extra_speed, float rain)
{
	double deviation = (rain - WIND_RAIN_CENTRE) * WIND_RAIN_SPREAD;
	float  calm = (float)(long)exp(-deviation * deviation);
	float  cos_angle = cosf(Angle);
	float  sin_angle = sinf(Angle);
	float  base_x = base_speed * cos_angle;
	float  base_z = base_speed * sin_angle;
	float  extra_x = cos_angle * extra_speed;
	float  extra_z = sin_angle * extra_speed;
	X = extra_x - (extra_x - base_x) * calm + base_x;
	Z = extra_z - (extra_z - base_z) * calm + base_z;
}

// BW1W120 00774a80 BW1M119 015ac240
WindInfo::WindInfo() : X(0.0f), Z(0.0f), Angle(0.0f) {}

// BW1W120 00774a90 BW1M119 015ac210
void WindInfo::Init() {}

// BW1W120 00771020 BW1M119 inlined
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

// BW1W120 00771170 BW1M119 015a9970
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

// BW1W120 007713d0 BW1M119 015a9660
GClimate::~GClimate() {}

// BW1W120 00771300 BW1M119 015a96f0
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

// BW1W120 007713e0 BW1M119 015a9410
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

// BW1W120 00771490 BW1M119 01033540
WeatherInfo GClimate::GetWeather(const LHPoint& point, bool recalc)
{
	return ComputeWeather(point, recalc);
}

// BW1W120 007714b0 BW1M119 01026110
bool GClimate::IsRaining(const LHPoint& point)
{
	if (GetGlobalClimate() == NULL)
	{
		return false;
	}
	return GetWeather(point, false).Rain > 0;
}

// BW1W120 007714f0 BW1M119 010843b0
bool GClimate::IsSnowing(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return false;
	}
	return GetWeather(pos, false).Snow > 0;
}

// BW1W120 00771570 BW1M119 0108e620
float GClimate::GetRain(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return 0.0f;
	}
	return (float)GetWeather(pos, false).Rain;
}

// BW1W120 007715b0 BW1M119 010675f0
float GClimate::GetSnow(const LHPoint& pos)
{
	if (GetGlobalClimate() == NULL)
	{
		return 0.0f;
	}
	return (float)GetWeather(pos, false).SnowDepth;
}

// BW1W120 00771600 BW1M119 015a9070
float GClimate::GetMaxRainingOrSnowing(const LHPoint& point)
{
	WeatherInfo weather = GetWeather(point, false);
	return (float)max(weather.Rain, weather.SnowDepth);
}

// BW1W120 00771640 BW1M119 010496b0
WeatherInfo GClimate::ComputeWeather(const LHPoint& point, bool recalc)
{
	if (GetGlobalClimate() == NULL)
	{
		GGame::g_game->climate = Create(MapCoords(), NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	WeatherInfo atmosphere = recalc ? LH3DAtmos::GetWeatherSmooth(point, 1) : LH3DAtmos::GetWeather(point, 1);
	GClimate*   global = GetGlobalClimate();

	WeatherInfo offset = {};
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
				1.0f - (sqrtf(distance_squared) - climate->InnerRadius) / (climate->OuterRadius - climate->InnerRadius);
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

// BW1W120 00771a80 BW1M119 01084450
float GClimate::GetTemp(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).Temperature;
}

// BW1W120 00771ab0 BW1M119 010844f0
float GClimate::GetWindX(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).WindX;
}

// BW1W120 00771ae0 BW1M119 01084590
float GClimate::GetWindZ(const LHPoint* pos)
{
	return (float)ComputeWeather(*pos, false).WindZ;
}

// BW1W120 00771b10 BW1M119 015a8970
LHPoint GClimate::GetWindAtPoint(const LHPoint* point, bool recalc)
{
	WeatherInfo weather = GetWeather(*point, recalc);
	return LHPoint((float)weather.WindX * WIND_UNITS_PER_METRE, 0.0f, (float)weather.WindZ * WIND_UNITS_PER_METRE);
}

// BW1W120 00771a30 BW1M119 015a8e80
void GClimate::MoveStormByWind(LH3DStorm* storm, float time)
{
	WeatherInfo weather = ComputeWeather(storm->Info.Pos, false);
	storm->Info.Pos.x += (float)weather.WindX * time;
	storm->Info.Pos.z += (float)weather.WindZ * time;
}

// BW1W120 007731b0 BW1M119 015a7480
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

// BW1W120 00773200 BW1M119 015a7350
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

// BW1W120 00773290 BW1M119 015a72a0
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

// BW1W120 007732d0 BW1M119 015a71e0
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

// BW1W120 00771be0 BW1M119 01053390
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

// BW1W120 00772330 BW1M119 0107aa40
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

// The rain state ends in a byte followed by this much padding in the save file.
#define CLIMATE_RAIN_PADDING_BYTES 3

// BW1W120 00773320 BW1M119 015a6820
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
	uint8_t padding[CLIMATE_RAIN_PADDING_BYTES] = {};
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
	for (LHLinkedNode<LH3DStorm*>* node = Storms.head.Get(); node != NULL; node = node->next.Get())
	{
		count++;
	}
	file.WriteIt(count);
	for (LHLinkedNode<LH3DStorm*>* node = Storms.head.Get(); node != NULL; node = node->next.Get())
	{
		LH3DStorm* storm = node->payload;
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

// BW1W120 007736e0 BW1M119 015a5f50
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

// The cell a storm is sent to: inside a local climate's radius, or anywhere on the map for the global climate as long as
// no local climate is close by. A spot on the water is tried again a few times.
// BW1W120 00772be0 BW1M119 015a7b90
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
			coords.SetMapX((uint16_t)(int)(cosf(angle) * distance + Pos.MapX()));
			coords.SetMapZ((uint16_t)(int)(sinf(angle) * distance + Pos.MapZ()));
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

// Starts a storm over the climate while the rain has not yet gone on for its full time.
// BW1W120 00772e00 BW1M119 015a7540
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
