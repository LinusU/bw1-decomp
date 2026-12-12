// Native implementation of the weather things that upstream has not decompiled yet.
#include <Black/Climate.h>
#include <Black/Game.h>
#include <Black/LHInetWeather.h>
#include <Black/Landscape.h>
#include <Black/WeatherThing.h>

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
