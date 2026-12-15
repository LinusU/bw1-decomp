#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"     /* For class GPlayer */

SCRIPT_OBJECT_TYPE GComputerPlayer::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_COMPUTER_PLAYER;
}

void GComputerPlayer::Draw() {}

void GComputerPlayer::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GComputerAttitudeToPlayer::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerAttitudeToPlayer::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&field_0x14);
		file.ReadIt(field_0x18);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(field_0x14);
		file.WriteIt(field_0x18);
		return true;
	}
	return false;
}

#define COMPUTER_PLAYER_SAVED_WORDS_OFFSET 0xc
#define COMPUTER_PLAYER_SAVED_WORD_COUNT   0x2a
#define COMPUTER_PLAYER_LAST_WORD_OFFSET   0xb4

static void InitialiseComputerPlayer(GComputerPlayer* computer);

// BW1W120 00656d40 BW1M119 014b0ad0
GComputerPlayer::GComputerPlayer(GPlayer* player, float param_2, float param_3, unsigned long param_4)
{
	Player = player;
	DecisionPlayer = NULL;
	ActionState = NULL;
	HandSpeed = param_2;
	memset(field_0x5c, 0, sizeof(field_0x5c));
	memcpy(&field_0x5c[0], &param_3, sizeof(param_3));
	uint32_t time = (uint32_t)param_4;
	memcpy(&field_0x5c[4], &time, sizeof(time));
	ImpressiveMagicNeed = 0;
	CompassionateMagicNeed = 0;
	AggressiveMagicNeed = 0;
	memset(field_0x120, 0, sizeof(field_0x120));
	Active = 0;
	memset(field_0x1d1, 0, sizeof(field_0x1d1));
	InitialiseComputerPlayer(this);
	for (int i = 0; i < 8; i++)
	{
		AttitudeToPlayer[i] = NEW(781) GComputerAttitudeToPlayer();
	}
}

// BW1W120 00656e60 BW1M119 inlined
static void InitialiseComputerPlayer(GComputerPlayer* computer)
{
	// The decision tree (CPDecisionPlayer) is not built: only an active computer player consults it.
	if (computer->ActionState == NULL)
	{
		computer->ActionState =
			NEW(804) PlayerActionState(computer, computer->Player->GetPlayerNumber(), computer->HandSpeed);
	}
	memset(computer->field_0x1bc, 0, sizeof(computer->field_0x1bc));
	int one = 1;
	memcpy(&computer->field_0x1bc[0xc], &one, sizeof(one));
	computer->field_0x30 = 1;
	computer->CreatureSizeMode = -1;
}

// BW1W120 00657fe0 BW1M119 010572a0
MapCoords GComputerPlayer::GetHandPos()
{
	return ActionState->Pos;
}

// BW1W120 00658020 BW1M119 014ae250
void GComputerPlayer::SetCastRequested(MAGIC_TYPE type)
{
	uint32_t* requests = (uint32_t*)&field_0x5c[COMPUTER_PLAYER_SAVED_WORDS_OFFSET];
	requests[type]++;
}

// BW1W120 00658700 BW1M119 014ad1f0
float GComputerPlayer::CastEffectivenessAtPos(const MapCoords& pos, MAGIC_TYPE type)
{
	return ActionEffectivenessAtPos(pos);
}
