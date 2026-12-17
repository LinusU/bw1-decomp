#define CP_OPAQUE_MEMBER_FUNCTIONS
#include "GameTimeConstants.h"
#include "PlayerComputer.h"
#include "PlayerComputerInfo.h"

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

// BW1W120 00655b70 BW1M119 014b2f20
int CPDesireNodeInfo::GetNumChildren()
{
	int count = 0;
	while (field_0x58[count] != -1)
	{
		++count;
		if (count >= 8)
		{
			break;
		}
	}
	return count;
}

// BW1W120 00655b90 BW1M119 014b2e00
CPDesireNode::CPDesireNode(CPDesireNodeInfo* info, CPDesireNode* parent)
{
	field_0x90 = 0.0f;
	Children.count = 0;
	Children.head.Clear();
	field_0x0 = 1.0f;
	Info = info;
	RelevantObject = NULL;
	RelevantChild = NULL;
	field_0x10 = 0;
	field_0x14 = 0;
	field_0xa4 = 0;
	if (Info != NULL)
	{
		field_0x4 = info->field_0x48;
	}
	Parent = parent;
	field_0x18 = 1;
}

// BW1W120 00655c20 BW1M119 inlined
CPDesireNode::~CPDesireNode()
{
	Children.DeleteAll();
}

// BW1W120 00656400 BW1M119 null
bool32_t CPDesireNode::Save(GameOSFile& file)
{
	file.WriteIt(field_0x0);
	file.WriteIt(field_0x4);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Save(file);
	}
	return true;
}

// BW1W120 006564b0 BW1M119 null
bool32_t CPDesireNode::Load(GameOSFile& file)
{
	file.ReadIt(field_0x0);
	file.ReadIt(field_0x4);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Load(file);
	}
	return true;
}

// BW1W120 00656820 BW1M119 014b1880
CPObject::CPObject(unsigned long action, unsigned long index, CPDesireNode* parent)
    : CPDesireNode(&CPObjectInfo::Infos[CPActionInfo::Infos[action].field_0x58[index]], parent)
{
}

// BW1W120 00656720 BW1M119 014b1960
CPAction::CPAction(unsigned long desire, unsigned long index, CPDesireNode* parent)
    : CPDesireNode(&CPActionInfo::Infos[CPDesireInfo::Infos[desire].field_0x58[index]], parent)
{
	unsigned long action = CPDesireInfo::Infos[desire].field_0x58[index];
	for (int i = 0; i < CPActionInfo::Infos[action].GetNumChildren(); ++i)
	{
		CPObject* child = NEW(524) CPObject(action, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

// BW1W120 00656640 BW1M119 014b1af0
CPDesire::CPDesire(unsigned long top_layer, unsigned long index, CPDesireNode* parent)
    : CPDesireNode(&CPDesireInfo::Infos[CDesireTopLayerInfo::Infos[top_layer].field_0x58[index]], parent)
{
	unsigned long desire = CDesireTopLayerInfo::Infos[top_layer].field_0x58[index];
	for (int i = 0; i < CPDesireInfo::Infos[desire].GetNumChildren(); ++i)
	{
		CPAction* child = NEW(512) CPAction(desire, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

// BW1W120 00656580 BW1M119 014b1c90
CPDesireTopLayer::CPDesireTopLayer(unsigned long top_layer, CPDesireNode* parent)
    : CPDesireNode(&CDesireTopLayerInfo::Infos[top_layer], parent)
{
	for (int i = 0; i < CDesireTopLayerInfo::Infos[top_layer].GetNumChildren(); ++i)
	{
		CPDesire* child = NEW(500) CPDesire(top_layer, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

// BW1W120 00d47f68 BW1M119 null (initialised by _$E_00655A90)
CPDesireNodeInfo CPDecisionPlayerInfo("Master Decision Tree", 1.0f, 1.0f, 1.0f, 0, -1, -1, -1, -1, -1, -1, -1, -1);

// BW1W120 00656880 BW1M119 014b15f0
CPDecisionPlayer::CPDecisionPlayer() : CPDesireNode(&CPDecisionPlayerInfo, NULL)
{
	for (int i = 0; i < 6; ++i)
	{
		CPDesireTopLayer* child = NEW(558) CPDesireTopLayer(i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
	field_0xac[0] = 0;
	field_0xac[1] = 0;
	field_0xac[2] = 0;
	field_0xac[3] = 0;
	memset(&field_0xac[4], 0, 4);
	CurrentDesire = 0.0f;
}

// BW1W120 00656d40 BW1M119 014b0ad0
GComputerPlayer::GComputerPlayer(GPlayer* player, float param_2, float param_3, unsigned long param_4)
{
	Player = player;
	HandSpeed = param_2;
	memcpy(&field_0x5c[0], &param_3, sizeof(param_3));
	uint32_t time = (uint32_t)param_4;
	memcpy(&field_0x5c[4], &time, sizeof(time));
	ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET) = 0;
	ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_WORD_OFFSET + 0x5c) = 0;
	DecisionPlayer = NULL;
	ActionState = NULL;
	ComputerPlayerWord(this, COMPUTER_PLAYER_BUSY_BEFORE_OFFSET) = 1;
	ComputerPlayerWord(this, 0x1c4) = 0;
	ComputerPlayerWord(this, 0x1d4) = 0;
	Init();
	ComputerPlayerWord(this, COMPUTER_PLAYER_INITIALISED_OFFSET) = 0;
	Active = 0;
	ComputerPlayerWord(this, COMPUTER_PLAYER_PAUSED_OFFSET) = 0;
	ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET) = 0;
	memset(&ImpressiveMagicNeed, 0, 0xa0);
	memset(&field_0x5c[0xc], 0, 0xa8);
	for (int i = 0; i < 8; i++)
	{
		AttitudeToPlayer[i] = NEW(781) GComputerAttitudeToPlayer();
	}
}

// BW1W120 00656e60 BW1M119 014b09b0
void GComputerPlayer::Init()
{
	if (DecisionPlayer == NULL)
	{
		DecisionPlayer = NEW(789) CPDecisionPlayer;
	}
	if (ActionState == NULL)
	{
		ActionState = NEW(804) PlayerActionState(this, Player->GetPlayerNumber(), HandSpeed);
	}
	ComputerPlayerWord(this, 0x1c4) = 0;
	ComputerPlayerWord(this, COMPUTER_PLAYER_BUSY_BEFORE_OFFSET) = 1;
	ComputerPlayerWord(this, 0x1d4) = 0;
	ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_THOUGHT_OFFSET) = 0;
	field_0x30 = 1;
	CreatureSizeMode = -1;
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

// BW1W120 006579a0 BW1M119 014af3a0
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
	file.ReadSafe(Queue);
	file.ReadIt(HandSpeed);
	file.ReadIt(ComputerPlayerWord(this, 0x5c));
	file.ReadIt(ComputerPlayerWord(this, 0x60));
	file.ReadIt(ComputerPlayerWord(this, COMPUTER_PLAYER_INITIALISED_OFFSET));
	int filler;
	file.ReadIt(filler);
	file.ReadArray(&ComputerPlayerWord(this, COMPUTER_PLAYER_SAVED_WORDS_OFFSET + 0x5c));
	file.ReadIt(ComputerPlayerWord(this, COMPUTER_PLAYER_LAST_WORD_OFFSET + 0x5c));
	file.ReadIt(*(int*)&Active);
	file.ReadIt(*(int*)&ComputerPlayerWord(this, COMPUTER_PLAYER_PAUSED_OFFSET));
	file.ReadIt(*(int*)&ComputerPlayerWord(this, COMPUTER_PLAYER_THINKING_OFFSET));
	file.ReadIt(CreatureSizeMode);
	file.ReadPtrArray((GameThing**)AttitudeToPlayer);
	Init();
	if (DecisionPlayer != NULL)
	{
		DecisionPlayer->Load(file);
	}
	return true;
}

// BW1W120 00656f20 BW1M119 014b0460
void GComputerPlayer::ToBeDeleted(int param_1)
{
	if (DecisionPlayer != NULL)
	{
		delete DecisionPlayer;
		DecisionPlayer = NULL;
	}
	if (ActionState != NULL)
	{
		ActionState->ToBeDeleted(param_1);
		ActionState = NULL;
	}
	Seen.ToBeDeletedAll();
	for (int i = 0; i < 8; i++)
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
	for (GComputerLookAndLearn* learn = LookAndLearn.Get(); learn != NULL;)
	{
		GComputerLookAndLearn* next = learn->next;
		delete learn;
		learn = next;
	}
	LookAndLearn.Clear();
	for (GComputerPlayerQueue* queue = Queue.Get(); queue != NULL;)
	{
		GComputerPlayerQueue* next = queue->next.Get();
		if (!(queue->Flags & GAME_THING_FLAG_UNAVAILABLE))
		{
			queue->ToBeDeleted(0);
		}
		queue = next;
	}
	Queue.Clear();
	GameThingWithPos::ToBeDeleted(param_1);
}

// BW1W120 006588d0 BW1M119 014ace40
void GComputerPlayer::OnEndOfClearMap()
{
	Reset();
	Init();
}
