#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For GGame */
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

// BW1W120 00656e60 BW1M119 014b09b0
void GComputerPlayer::Init()
{
	// The original also builds the decision tree here (CPDecisionPlayer), as DecisionPlayer, when it is NULL. That tree
	// is not reconstructed: only an active computer player consults it.
	InitialiseComputerPlayer(this);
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

// The words of a computer player that the header only knows as bytes.
static uint32_t& ComputerPlayerWord(GComputerPlayer* computer, unsigned long offset)
{
	return *(uint32_t*)((uint8_t*)computer + offset);
}

#define COMPUTER_PLAYER_INITIALISED_OFFSET   0x64
#define COMPUTER_PLAYER_LAST_THOUGHT_OFFSET  0x1b4
#define COMPUTER_PLAYER_PAUSED_OFFSET        0x1bc
#define COMPUTER_PLAYER_THINKING_OFFSET      0x1c0
#define COMPUTER_PLAYER_BUSY_BEFORE_OFFSET   0x1c8
#define COMPUTER_PLAYER_THOUGHT_DELAY_TURNS  30
#define COMPUTER_PLAYER_MIN_DESIRE           0.001f
#define COMPUTER_PLAYER_SAVED_FILLER         (-1)

// BW1W120 00656a20 BW1M119 inlined
bool32_t GComputerSeen::IsTargetAvailable()
{
	return field_0x14->IsAvailable();
}

// BW1W120 00656a30 BW1M119 01070e10
void GComputerSeen::ValidateAll(LHLinkedList<GComputerSeen*>& list)
{
	LHLinkedNode<GComputerSeen*>* node = list.GetStart();
	while (node != NULL)
	{
		GComputerSeen* seen = node->payload;
		node = node->next.Get();
		if (!seen->IsTargetAvailable())
		{
			list.Remove(seen);
			seen->ToBeDeleted(0);
		}
	}
}

// BW1W120 00658290 BW1M119 null
bool32_t GComputerLookAndLearn::Update()
{
	if (GGame::g_game->data.GameTurn - StartTurn > Duration)
	{
		if (*Value == field_0x10 && *Value == LastValue)
		{
			Node->field_0x90 *= 0.5f;
		}
		return false;
	}
	if (Object != NULL && Object->IsAvailable())
	{
		if (*Value != LastValue)
		{
			Node->field_0x90 += LastValue - *Value;
			if (Node->field_0x90 < 0.0f)
			{
				Node->field_0x90 = 0.0f;
			}
			else if (Node->field_0x90 > 1.0f)
			{
				Node->field_0x90 = 1.0f;
			}
			LastValue = *Value;
		}
		return true;
	}
	if (field_0x1c == 0)
	{
		Node->field_0x90 *= 0.5f;
		return false;
	}
	Node->field_0x90 += 1.0f;
	if (Node->field_0x90 < 1.0f)
	{
		Node->field_0x90 = 1.0f;
	}
	return false;
}

// BW1W120 006581d0 BW1M119 01070f10
void GComputerPlayer::ValidateLookAndLearn()
{
	GComputerLookAndLearn* learn = LookAndLearn.head;
	while (learn != NULL)
	{
		GComputerLookAndLearn* next = learn->next;
		if (!learn->Update())
		{
			LookAndLearn.Remove(learn);
			delete learn;
		}
		learn = next;
	}
}

// BW1W120 006572c0 BW1M119 014ae930
void GComputerPlayer::Reset()
{
	if (Player != NULL && Player->type == PLAYER_TYPE_COMPUTER)
	{
		Player->type = PLAYER_TYPE_0;
	}
	Active = false;
	ComputerPlayerWord(this, COMPUTER_PLAYER_INITIALISED_OFFSET) = 0;
	if (ActionState != NULL)
	{
		ActionState->OnClearMap();
	}
	Seen.ToBeDeletedAll();
	SpellCasts.ToBeDeletedAll();
	ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET) = 0;
	LookAndLearn.DeleteEach();
	Queue.DeleteAll();
}

// BW1W120 00657420 BW1M119 01057350
void GComputerPlayer::NewProcess()
{
	Pos = GetHandPos();
	RemoveFinishedSpellCasts();
	ValidateLookAndLearn();
	GComputerSeen::ValidateAll(Seen);
	GComputerPlayerQueue::ValidateAll(*this);
	if (ActionState != NULL)
	{
		ActionState->CheckForDeletedObjectsInAgenda();
	}
	if (!Active || ComputerPlayerWord(this, COMPUTER_PLAYER_PAUSED_OFFSET) || IsGameInPause())
	{
		return;
	}
	if (ComputerPlayerWord(this, COMPUTER_PLAYER_INITIALISED_OFFSET) == 0)
	{
		InGameInit();
	}
	ProcessSeen();
	ProcessLeashes();
	ProcessDebug();
	if (field_0x30 == 0)
	{
		if (ActionState->IsBusy())
		{
			ProcessActionState();
			return;
		}
		if (ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET) == 0)
		{
			return;
		}
		if (GComputerPlayerQueue::ForceNext(*this))
		{
			return;
		}
		if (DecisionPlayer->NewProcessOneGameTurn(this) < COMPUTER_PLAYER_MIN_DESIRE)
		{
			return;
		}
		DecisionPlayer->PerformDecidedAction(this);
	}
	else if (field_0x30 == 1)
	{
		if (ActionState->IsBusy() || ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET) != 0)
		{
			ProcessActionState();
			ComputerPlayerWord(this, COMPUTER_PLAYER_BUSY_BEFORE_OFFSET) = 1;
			if (ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET) == 0)
			{
				float desire = DecisionPlayer->GetBestDesire(this);
				if (!ActionState->field_0x88)
				{
					if (desire - DecisionPlayer->CurrentDesire > DecisionPlayer->CurrentDesire)
					{
						DecisionPlayer->PerformDecidedAction(this);
					}
				}
			}
			return;
		}
		if (GComputerPlayerQueue::ForceNext(*this))
		{
			return;
		}
		uint32_t lastThought = ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET);
		if ((lastThought != 0 && GGame::g_game->data.GameTurn - lastThought < COMPUTER_PLAYER_THOUGHT_DELAY_TURNS) ||
		    ComputerPlayerWord(this, COMPUTER_PLAYER_BUSY_BEFORE_OFFSET) != 0)
		{
			ComputerPlayerWord(this, COMPUTER_PLAYER_BUSY_BEFORE_OFFSET) = 0;
			return;
		}
		if (DecisionPlayer->NewProcessOneGameTurn(this) > 0.0f)
		{
			ActionState->field_0x88 = false;
			DecisionPlayer->PerformDecidedAction(this);
			ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET) = 0;
		}
		else
		{
			ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET) = GGame::g_game->data.GameTurn;
		}
	}
}

// BW1W120 00657640 BW1M119 014af650
bool32_t GComputerPlayer::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WritePtr(Player);
	file.WritePtr(ActionState);
	file.WriteSafe(SpellCasts);
	file.WriteSafe(Seen);
	file.WriteSafe(Queue);
	file.WriteIt(HandSpeed);
	file.WriteIt(ComputerPlayerWord(this, 0x5c));
	file.WriteIt(ComputerPlayerWord(this, 0x60));
	file.WriteIt(ComputerPlayerWord(this, COMPUTER_PLAYER_INITIALISED_OFFSET));
	static int filler = COMPUTER_PLAYER_SAVED_FILLER;
	file.WriteIt(filler);
	file.WriteArray(&ComputerPlayerWord(this, COMPUTER_PLAYER_SAVED_WORDS_OFFSET + 0x5c), COMPUTER_PLAYER_SAVED_WORD_COUNT);
	file.WriteIt(ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_WORD_OFFSET + 0x5c));
	file.WriteIt(*(int*)&Active);
	file.WriteIt(*(int*)&ComputerPlayerWord(this, COMPUTER_PLAYER_PAUSED_OFFSET));
	file.WriteIt(*(int*)&ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET));
	file.WriteIt(CreatureSizeMode);
	file.WritePtrArray((GameThing**)AttitudeToPlayer, 8);
	if (DecisionPlayer != NULL)
	{
		DecisionPlayer->Save(file);
	}
	return true;
}

// BW1W120 006588d0 BW1M119 014ace40
void GComputerPlayer::OnEndOfClearMap()
{
	Reset();
	Init();
}
