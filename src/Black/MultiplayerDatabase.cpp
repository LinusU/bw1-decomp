#include "MultiplayerDatabase.h"

#include "ColourConstants.h" /* For White */
#include "CreatureDatabase.h"
#include "StatsDatabase.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHDatabase.h> /* For struct DBInfo */

MultiplayerDatabase::MultiplayerDatabase()
{
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	Transaction = NULL;
	info = NEW(22) DBInfo();
}

uint32_t MultiplayerDatabase::ReceiveReturnData()
{
	return 0;
}

CreatureDatabase::CreatureDatabase() {}

StatsDatabase::StatsDatabase() {}
