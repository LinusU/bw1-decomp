// Native, non-matching implementations of the computer player functions that upstream has not decompiled yet.
// Only the machinery a human controlled player needs is implemented: the construction of the object and the
// per-turn update while it is not active. Everything that drives an active computer player stays trapped.
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/GameOSFile.h>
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

#define COMPUTER_PLAYER_SAVED_WORDS_OFFSET 0xc
#define COMPUTER_PLAYER_SAVED_WORD_COUNT   0x2a
#define COMPUTER_PLAYER_LAST_WORD_OFFSET   0xb4

// In the save file the bytes of this static follow the hand speed block; the game never reads it back.
static uint32_t SavedComputerPlayerPlaceholder = (uint32_t)-1;

// The computer player keeps its numeric state in blobs that only the save file touches.
template <typename T> static void WriteBlobField(GameOSFile& file, const uint8_t* field)
{
	T value;
	memcpy(&value, field, sizeof(value));
	file.WriteIt(value);
}

template <typename T> static void ReadBlobField(GameOSFile& file, uint8_t* field)
{
	T value;
	file.ReadIt(value);
	memcpy(field, &value, sizeof(value));
}

// BW1W120 00657640 BW1M119 014af650
bool32_t GComputerPlayer::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)Player);
	file.WritePtr((GameThing*)ActionState);
	file.WriteSafe(SpellCasts);
	file.WriteSafe(Seen);
	if (LookAndLearn.head != NULL)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::Save with look and learn records");
	}
	uint32_t lookAndLearnCount = 0;
	file.WriteIt(lookAndLearnCount);
	file.WriteIt(HandSpeed);
	WriteBlobField<float>(file, &field_0x5c[0]);
	WriteBlobField<uint32_t>(file, &field_0x5c[4]);
	WriteBlobField<uint32_t>(file, &field_0x5c[8]);
	file.WriteIt(SavedComputerPlayerPlaceholder);
	file.WriteArray((uint32_t*)&field_0x5c[COMPUTER_PLAYER_SAVED_WORDS_OFFSET], COMPUTER_PLAYER_SAVED_WORD_COUNT);
	WriteBlobField<uint32_t>(file, &field_0x5c[COMPUTER_PLAYER_LAST_WORD_OFFSET]);
	file.WriteIt(Active);
	WriteBlobField<int32_t>(file, &field_0x1bc[0]);
	WriteBlobField<int32_t>(file, &field_0x1bc[4]);
	file.WriteIt(CreatureSizeMode);
	file.WritePtrArray((GameThing**)AttitudeToPlayer, 8);
	if (DecisionPlayer != NULL)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::Save with a decision tree");
	}
	return true;
}

// BW1W120 006579a0 BW1M119 014ae9d0
bool32_t GComputerPlayer::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&Player);
	DecisionPlayer = NULL;
	file.ReadPtr((GameThing**)&ActionState);
	file.ReadSafe(SpellCasts);
	file.ReadSafe(Seen);
	long lookAndLearnCount;
	file.ReadIt(lookAndLearnCount);
	if (lookAndLearnCount > 0)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::Load with look and learn records");
	}
	file.ReadIt(HandSpeed);
	ReadBlobField<float>(file, &field_0x5c[0]);
	ReadBlobField<uint32_t>(file, &field_0x5c[4]);
	ReadBlobField<uint32_t>(file, &field_0x5c[8]);
	file.ReadIt(SavedComputerPlayerPlaceholder);
	file.ReadArray((uint32_t*)&field_0x5c[COMPUTER_PLAYER_SAVED_WORDS_OFFSET]);
	ReadBlobField<uint32_t>(file, &field_0x5c[COMPUTER_PLAYER_LAST_WORD_OFFSET]);
	file.ReadIt(Active);
	ReadBlobField<int32_t>(file, &field_0x1bc[0]);
	ReadBlobField<int32_t>(file, &field_0x1bc[4]);
	file.ReadIt(CreatureSizeMode);
	file.ReadPtrArray((GameThing**)AttitudeToPlayer);
	InitialiseComputerPlayer(this);
	return true;
}

// BW1W120 00656f20 BW1M119 014b06a0
void GComputerPlayer::ToBeDeleted(int delete_now)
{
	if (DecisionPlayer != NULL)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::ToBeDeleted with a decision tree");
	}
	if (ActionState != NULL)
	{
		ActionState->ToBeDeleted(delete_now);
		ActionState = NULL;
	}
	Seen.ToBeDeletedAll();
	for (int i = 0; i < static_cast<int>(sizeof(AttitudeToPlayer) / sizeof(AttitudeToPlayer[0])); i++)
	{
		if (AttitudeToPlayer[i] != NULL)
		{
			AttitudeToPlayer[i]->ToBeDeleted(0);
			AttitudeToPlayer[i] = NULL;
		}
	}
	if (GetPlayer() != NULL)
	{
		GetPlayer()->ComputerPlayer = NULL;
	}
	SpellCasts.ToBeDeletedAll();
	if (LookAndLearn.head != NULL)
	{
		BW1_UNIMPLEMENTED("GComputerPlayer::ToBeDeleted with look and learn records");
	}
	Queue.ToBeDeletedAvailable();
	Queue.Clear();
	GameThingWithPos::ToBeDeleted(delete_now);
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
