// Native, non-matching implementations of the online statistics database classes. Upstream has only
// MultiplayerDatabase::ReceiveReturnData so far.
#include <Black/MultiplayerDatabase.h>
#include <Black/MusicMoodCallbacks.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHDatabase.h> /* For struct DBInfo */

#include <Black/CreatureDatabase.h>
#include <Black/StatsDatabase.h>

// BW1W120 00633400 BW1M119 01113a40
MultiplayerDatabase::MultiplayerDatabase()
{
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	field_0xc = NULL;
	info = NEW(22) DBInfo();
}

// BW1W120 00633480 BW1M119 01113960
MultiplayerDatabase::~MultiplayerDatabase()
{
	delete[] field_0xc;
	field_0xc = NULL;
	if (info != NULL)
	{
		info->Reset();
		delete info;
	}
}

// Cancels a request that is still in flight.
// BW1W120 006334c0 BW1M119 011138c0
void MultiplayerDatabase::Stop()
{
	if (Status == MULTIPLAYER_DATABASE_RESULT_PENDING)
	{
		info->Reset();
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		delete[] field_0xc;
		field_0xc = NULL;
	}
}

// Polls the request started by Send. Returns the new MULTIPLAYER_DATABASE_RESULT.
// BW1W120 00633620 BW1M119 011135b0
uint32_t MultiplayerDatabase::Refresh()
{
	if (Status == MULTIPLAYER_DATABASE_RESULT_IDLE)
		return MULTIPLAYER_DATABASE_RESULT_IDLE;

	DBSTATUS status = db_get_status_async(info);
	if (status == DBSTATUS_ERROR)
	{
		info->Reset();
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		delete[] field_0xc;
		field_0xc = NULL;
		return MULTIPLAYER_DATABASE_RESULT_ERROR;
	}
	if (status == DBSTATUS_COMPLETE)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		ReceiveReturnData();

		// The reply is not needed beyond the virtual call above: release it.
		unsigned long columns = 0;
		unsigned long rows = 0;
		char**        data = NULL;
		if (db_get_result(info, &columns, &rows, &data) == LH_OK && data != NULL)
			db_free_data(data);

		delete[] field_0xc;
		field_0xc = NULL;
		return MULTIPLAYER_DATABASE_RESULT_COMPLETE;
	}
	if (status == DBSTATUS_PENDING)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
		return MULTIPLAYER_DATABASE_RESULT_PENDING;
	}
	return MULTIPLAYER_DATABASE_RESULT_IDLE;
}

// BW1W120 006336b0 BW1M119 01113540
CreatureDatabase::CreatureDatabase() {}

// Uploads the team leader's creature to Lionhead's statistics server, which no longer exists: the upload is
// never started.
// BW1W120 006336d0 BW1M119 011132b0
uint32_t CreatureDatabase::Send()
{
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	return 0;
}

// BW1W120 006338d0 BW1M119 01113240
StatsDatabase::StatsDatabase() {}

// Uploads the game statistics to Lionhead's statistics server, which no longer exists: the upload is never
// started.
// BW1W120 006338f0 BW1M119 01113130
uint32_t StatsDatabase::Send()
{
	Stop();
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	return 0;
}

// BW1W120 00d410cc
void(__stdcall* MusicMoodCallbacks::SendPacket)(MusicMoodPacket packet);
// BW1W120 00d410c8
void(__stdcall* MusicMoodCallbacks::UpdateEmotion)(MusicEmotion& emotion);
