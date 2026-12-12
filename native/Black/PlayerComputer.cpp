// Native, non-matching implementations of the computer player functions that upstream has not decompiled yet.
// Only the machinery a human controlled player needs is implemented: the construction of the object and the
// per-turn update while it is not active. Everything that drives an active computer player stays trapped.
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/Player.h>
#include <Black/PlayerComputer.h>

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

// BW1W120 00657fe0 BW1M119 010572a0
MapCoords GComputerPlayer::GetHandPos()
{
	return ActionState->Pos;
}

// BW1W120 00657420 BW1M119 01057350
void GComputerPlayer::NewProcess()
{
	Pos = GetHandPos();
	if (Active)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::NewProcess for an active computer player");
	}
}

// BW1W120 006572c0 BW1M119 inlined
static void ClearComputerPlayer(GComputerPlayer* computer)
{
	computer->Active = 0;
	memset(&computer->field_0x5c[8], 0, sizeof(uint32_t));
	memset(&computer->field_0x120[0x94], 0, sizeof(uint32_t));
	if (computer->Player != NULL && computer->Player->type == PLAYER_TYPE_COMPUTER)
	{
		computer->Player->type = PLAYER_TYPE_0;
	}
	if (computer->ActionState != NULL)
	{
		computer->ActionState->OnClearMap();
	}
	computer->Seen.ToBeDeletedAll();
	computer->SpellCasts.ToBeDeletedAll();
	if (computer->LookAndLearn.head != NULL)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::OnEndOfClearMap with look and learn records");
	}
	computer->Queue.ToBeDeletedAvailable();
	computer->Queue.Clear();
}

// BW1W120 006588d0 BW1M119 014ace40
void GComputerPlayer::OnEndOfClearMap()
{
	ClearComputerPlayer(this);
	InitialiseComputerPlayer(this);
}
