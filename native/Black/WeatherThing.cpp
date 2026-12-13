// Native implementation of the weather things that upstream has not decompiled yet.
#include <Black/Climate.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/LHInetWeather.h>
#include <Black/Landscape.h>
#include <Black/Weather.h>
#include <Black/WeatherThing.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define WEATHER_THING_STORM_ALLOCATION_LINE 280

const float WEATHER_THING_WIND_STEP = 0.01f;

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
