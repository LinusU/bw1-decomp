#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"     /* For class GPlayer */
#include "PlayerComputerInfo.h"
#include "Game.h" /* For GGame */

#define COMPUTER_PLAYER_SAVED_WORDS_OFFSET  0xc
#define COMPUTER_PLAYER_SAVED_WORD_COUNT    0x2a
#define COMPUTER_PLAYER_LAST_WORD_OFFSET    0xb4
#define COMPUTER_PLAYER_INITIALISED_OFFSET  0x64
#define COMPUTER_PLAYER_LAST_THOUGHT_OFFSET 0x1b4
#define COMPUTER_PLAYER_PAUSED_OFFSET       0x1bc
#define COMPUTER_PLAYER_THINKING_OFFSET     0x1c0
#define COMPUTER_PLAYER_BUSY_BEFORE_OFFSET  0x1c8
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Creature3D.h"
#include "Game3DObject.h"
#include "HelpSystem.h"
#include "LeashStatus.h"
#include "CreatureMental.h"
#include "InterfaceStatus.h"
#include "VirtualInfluence.h"
#include "CreaturePhysical.h"
#include "Influence.h"
#include "OneOffSpellSeed.h"
#include "Rand.h"
#include "ScriptMarker.h"
#include "Utils.h"

#include <string.h> /* For memcpy */

#define COMPUTER_PLAYER_SAVED_WORD_COUNT    0x2a
#define COMPUTER_PLAYER_THOUGHT_DELAY_TURNS 30
#define COMPUTER_PLAYER_MIN_DESIRE          0.001f
#define COMPUTER_PLAYER_SAVED_FILLER        (-1)

// BW1W120 00d47f68 BW1M119 null (initialised by _$E_00655A90)
CPDesireNodeInfo CPDecisionPlayerInfo("Master Decision Tree", NULL, NULL, NULL, 1.0f, 1.0f, 1.0f, 0);

// BW1W120 00655b70 BW1M119 014b2f20
int CPDesireNodeInfo::GetNumChildren()
{
	int count = 0;
	while (ChildIndices[count] != -1)
	{
		++count;
		if (count >= CP_DESIRE_NODE_MAX_CHILDREN)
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
	Suppression = 1.0f;
	Info = info;
	RelevantObject = NULL;
	RelevantChild = NULL;
	field_0x10 = 0;
	field_0x14 = 0;
	field_0xa4 = 0;
	if (Info != NULL)
	{
		Personality = info->IntensityMultiplier;
	}
	Parent = parent;
	field_0x18 = 1;
}

CPDesireNode::~CPDesireNode()
{
	Children.DeleteAll();
}

float CPDesireNode::CallProcessIntensity(GComputerPlayer* player)
{
	CPDesireNodeInfo* info = GetInfo();
	if (info != NULL && info->FindFunction != NULL)
	{
		return (player->*info->FindFunction)(*this);
	}
	return 0.0f;
}

GameThing* CPDesireNode::GetRelevantObject()
{
	if (RelevantObject != NULL)
	{
		return RelevantObject;
	}
	return GetParentObject();
}

GameThing* CPDesireNode::GetParentObject()
{
	if (Parent != NULL)
	{
		return Parent->GetRelevantObject();
	}
	return NULL;
}

CPDesireNode* CPDesireNode::GetRelevantChild()
{
	if (RelevantChild == this)
	{
		return NULL;
	}
	return RelevantChild;
}

GameThing* CPDesireNode::GetChildObject()
{
	CPDesireNode* node = this;
	while (node->RelevantChild != node)
	{
		node = node->RelevantChild;
	}
	return node->GetRelevantObject();
}

float CPDesireNode::Process(GComputerPlayer* player)
{
	UpdateSuppression();
	RelevantChild = NULL;
	RelevantObject = NULL;
	field_0x10 = GGame::g_game->data.GameTurn;
	field_0xa4 = 0.0f;
	if (IsCallProcessIntensity())
	{
		field_0xa4 += CallProcessIntensity(player);
		RelevantChild = this;
		field_0xa4 = field_0xa4 * Personality * Suppression;
		if (field_0xa4 == 0.0f && player->field_0x1c4 == 0)
		{
			return field_0xa4;
		}
	}
	else if (Parent != NULL)
	{
		RelevantObject = Parent->GetRelevantObject();
	}
	CallChildren(player);
	return field_0xa4;
}

void CPDesireNode::CallChildren(GComputerPlayer* player)
{
	LHLinkedNode<CPDesireNode*>* node = Children.GetStart();
	if (node == NULL)
	{
		return;
	}
	float best = 0.0f;
	for (; node != NULL; node = node->next.Get())
	{
		CPDesireNode* child = node->payload;
		if (!(Personality * Suppression < best) || player->field_0x1c4 != 0)
		{
			float desire = child->Process(player) * Personality * Suppression;
			if (desire > best)
			{
				best = desire;
				RelevantChild = child->RelevantChild;
			}
		}
	}
	if (IsCallProcessIntensity())
	{
		field_0xa4 = best * field_0xa4;
	}
	else
	{
		field_0xa4 = best;
	}
}

void CPDesireNode::UpdateSuppression()
{
	if (Suppression != 1.0f)
	{
		float elapsed = (float)(uint64_t)(uint32_t)(GGame::g_game->data.GameTurn - field_0x10);
		Suppression = ((GetInfo()->SuppressionRecoveryFactor - 1.0f) * elapsed + 1.0f) * Suppression;
		if (!(Suppression < 1.0f))
		{
			Suppression = 1.0f;
		}
	}
}

float CPDesireNode::ProcessWhenApplicable(GComputerPlayer* player)
{
	if (IsProcessedThisGameTurn())
	{
		return Process(player);
	}
	return 0.0f;
}

bool32_t CPDesireNode::IsProcessedThisGameTurn()
{
	if (GetInfo()->ProcessIntervalTurns != 0)
	{
		return GGame::g_game->data.GameTurn % GetInfo()->ProcessIntervalTurns == 0;
	}
	return true;
}

bool32_t CPDesireNode::PerformAction(GComputerPlayer* player)
{
	field_0x14 = GGame::g_game->data.GameTurn;
	if (IsCallPerformAction())
	{
		return CallPerformAction(player);
	}
	if (Parent != NULL)
	{
		return Parent->PerformAction(player);
	}
	return 0;
}

bool32_t CPDesireNode::IsCallProcessIntensity()
{
	return GetInfo() != NULL && GetInfo()->FindFunction != NULL;
}

bool32_t CPDesireNode::IsCallPerformAction()
{
	return GetInfo() != NULL && GetInfo()->PerformFunction != NULL;
}

bool32_t CPDesireNode::CallPerformAction(GComputerPlayer* player)
{
	if (GetInfo() != NULL && GetInfo()->PerformFunction != NULL)
	{
		player->ActionState->Clear();
		bool32_t result = (player->*GetInfo()->PerformFunction)(*this);
		if (result != 0)
		{
			Suppression = GetInfo()->SuppressionOnSuccess;
			player->ActionState->AllSubActionsAddedNow();
			return result;
		}
		Suppression = 0.01f;
	}
	return 0;
}

CPDesireNodeInfo* CPDesireNode::GetInfo() const
{
	return Info;
}

bool32_t CPDesireNode::IsChildren()
{
	return Children.count != 0;
}

bool32_t CPDesireNode::PerformDecidedAction(GComputerPlayer* player)
{
	if (RelevantChild != NULL)
	{
		return RelevantChild->PerformAction(player);
	}
	return 0;
}

bool32_t CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, GameThing* target, float desire)
{
	field_0xa4 = desire;
	RelevantObject = object;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			if (target == NULL)
			{
				CallChildren(player);
			}
			else
			{
				Children.GetHead()->RelevantObject = target;
				Children.GetHead()->RelevantChild = Children.GetHead();
				RelevantChild = Children.GetHead();
			}
		}
		else if (Parent != NULL)
		{
			Parent->RelevantObject = object;
			RelevantObject = target;
		}
	}
	else
	{
		CallChildren(player);
		if (RelevantChild == this)
		{
			return false;
		}
	}
	if (PerformDecidedAction(player) == 1)
	{
		player->field_0x1f8[0] = 1;
		return true;
	}
	return false;
}

bool32_t CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, LHPoint point, float desire)
{
	Argument.PointValue = point;
	RelevantObject = object;
	field_0xa4 = desire;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			Children.GetHead()->Argument.PointValue = point;
			RelevantChild = Children.GetHead();
		}
	}
	else
	{
		CallChildren(player);
	}
	if (PerformDecidedAction(player) == 1)
	{
		player->field_0x1f8[0] = 1;
		return true;
	}
	return false;
}

bool32_t CPDesireNode::Save(GameOSFile& file)
{
	file.WriteIt(Suppression);
	file.WriteIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Save(file);
	}
	return true;
}

bool32_t CPDesireNode::Load(GameOSFile& file)
{
	file.ReadIt(Suppression);
	file.ReadIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Load(file);
	}
	return true;
}

// BW1W120 00656820 BW1M119 014b1880
CPObject::CPObject(unsigned long action, unsigned long index, CPDesireNode* parent)
	: CPDesireNode(&CPObjectInfo::Infos[CPActionInfo::Infos[action].ChildIndices[index]], parent)
{
}

// BW1W120 00656720 BW1M119 014b1960
CPAction::CPAction(unsigned long desire, unsigned long index, CPDesireNode* parent)
	: CPDesireNode(&CPActionInfo::Infos[CPDesireInfo::Infos[desire].ChildIndices[index]], parent)
{
	unsigned long action = CPDesireInfo::Infos[desire].ChildIndices[index];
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
	: CPDesireNode(&CPDesireInfo::Infos[CDesireTopLayerInfo::Infos[top_layer].ChildIndices[index]], parent)
{
	unsigned long desire = CDesireTopLayerInfo::Infos[top_layer].ChildIndices[index];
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

// The words of a computer player that the header only knows as bytes.
static uint32_t& ComputerPlayerWord(GComputerPlayer* computer, unsigned long offset)
{
	return *(uint32_t*)((uint8_t*)computer + offset);
}

// BW1W120 00656d40 BW1M119 014b0ad0
GComputerPlayer::GComputerPlayer(GPlayer* player, float param_2, float param_3, unsigned long param_4)
{
	Player = player;
	HandSpeed = param_2;
	field_0x5c = param_3;
	field_0x60 = param_4;
	LastThoughtTurn = 0;
	field_0x110 = 0;
	DecisionPlayer = NULL;
	ActionState = NULL;
	BusyBefore = 1;
	field_0x1c4 = 0;
	field_0x1d4 = 0;
	Init();
	Initialised = 0;
	Active = 0;
	Paused = 0;
	Thinking = 0;
	memset(&ImpressiveMagicNeed, 0, 0xa0);
	memset(CastRequested, 0, sizeof(CastRequested));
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
	field_0x1c4 = 0;
	BusyBefore = 1;
	field_0x1d4 = 0;
	LastThoughtTurn = 0;
	field_0x30 = 1;
	CreatureSizeMode = -1;
}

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
		file.ReadPtr((GameThing**)&Target);
		file.ReadIt(field_0x18);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(Target);
		file.WriteIt(field_0x18);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::IsTargetAvailable()
{
	return Target->IsAvailable();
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
bool32_t GComputerLookAndLearn::UpdateAndValidate()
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

MapCoords GComputerPlayer::GetHandPos()
{
	return ActionState->Pos;
}

// BW1W120 00658020 BW1M119 014ae250
void GComputerPlayer::SetCastRequested(MAGIC_TYPE type)
{
	CastRequested[type]++;
}

// BW1W120 00658700 BW1M119 014ad1f0
float GComputerPlayer::CastEffectivenessAtPos(const MapCoords& pos, MAGIC_TYPE type)
{
	return ActionEffectivenessAtPos(pos);
}

void GComputerPlayer::ValidateLookAndLearn()
{
	GComputerLookAndLearn* learn = LookAndLearn.head;
	while (learn != NULL)
	{
		GComputerLookAndLearn* next = learn->next;
		if (!learn->UpdateAndValidate())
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
	Initialised = 0;
	if (ActionState != NULL)
	{
		ActionState->OnClearMap();
	}
	Seen.ToBeDeletedAll();
	SpellCasts.ToBeDeletedAll();
	LastThoughtTurn = 0;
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
	if (!Active || Paused || IsGameInPause())
	{
		return;
	}
	if (Initialised == 0)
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
		if (Thinking == 0)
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
		if (ActionState->IsBusy() || Thinking != 0)
		{
			ProcessActionState();
			BusyBefore = 1;
			if (Thinking == 0)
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
		uint32_t lastThought = LastThoughtTurn;
		if ((lastThought != 0 && GGame::g_game->data.GameTurn - lastThought < COMPUTER_PLAYER_THOUGHT_DELAY_TURNS) ||
		    BusyBefore != 0)
		{
			BusyBefore = 0;
			return;
		}
		if (DecisionPlayer->NewProcessOneGameTurn(this) > 0.0f)
		{
			ActionState->field_0x88 = false;
			DecisionPlayer->PerformDecidedAction(this);
			LastThoughtTurn = 0;
		}
		else
		{
			LastThoughtTurn = GGame::g_game->data.GameTurn;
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
	file.WriteIt(field_0x5c);
	file.WriteIt(field_0x60);
	file.WriteIt(Initialised);
	static int filler = COMPUTER_PLAYER_SAVED_FILLER;
	file.WriteIt(filler);
	file.WriteArray(CastRequested, COMPUTER_PLAYER_SAVED_WORD_COUNT);
	file.WriteIt(field_0x110);
	file.WriteIt(Active);
	file.WriteIt(Paused);
	file.WriteIt(Thinking);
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
	file.ReadIt(field_0x5c);
	file.ReadIt(field_0x60);
	file.ReadIt(Initialised);
	int filler;
	file.ReadIt(filler);
	file.ReadArray(CastRequested);
	file.ReadIt(field_0x110);
	file.ReadIt(Active);
	file.ReadIt(Paused);
	file.ReadIt(Thinking);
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

void GComputerPlayer::OnEndOfClearMap()
{
	Reset();
	Init();
}

float CPDecisionPlayer::NewProcessOneGameTurn(GComputerPlayer* player)
{
	player->field_0x1cc = 1;
	return Process(player);
}

bool32_t CPDecisionPlayer::PerformDecidedAction(GComputerPlayer* player)
{
	if (CPDesireNode::PerformDecidedAction(player))
	{
		CurrentDesire = field_0xa4;
		return 1;
	}
	return 0;
}

float CPDecisionPlayer::GetBestDesire(GComputerPlayer* player)
{
	float best = 0.0f;
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		CPDesireNode* child = node->payload;
		float         desire = child->ProcessWhenApplicable(player);
		if (desire > best)
		{
			best = desire;
			field_0xa4 = desire;
			RelevantChild = child->RelevantChild;
		}
	}
	return best;
}

GComputerSeen::GComputerSeen(GameThing* target)
{
	Target = target;
	field_0x18 = GGame::g_game->data.GameTurn;
}

void GComputerSeen::CleanList(LHLinkedList<GComputerSeen*>& list, unsigned long max_age)
{
	uint32_t now = GGame::g_game->data.GameTurn;
	for (LHLinkedNode<GComputerSeen*>* node = list.GetStart(); node != NULL;)
	{
		GComputerSeen*                seen = node->payload;
		LHLinkedNode<GComputerSeen*>* next = node->next.Get();
		if (now - seen->field_0x18 > max_age)
		{
			list.Remove(seen);
			seen->ToBeDeleted(0);
		}
		node = next;
	}
}

GComputerSeen* GComputerSeen::GetComputerSeen(LHLinkedList<GComputerSeen*>& list, GameThing* thing)
{
	if (thing != NULL && thing->IsAvailable())
	{
		GComputerSeen* seen = thing->GetComputerSeen();
		if (seen != NULL && seen->IsAvailable())
		{
			for (LHLinkedNode<GComputerSeen*>* node = list.GetStart(); node != NULL; node = node->next.Get())
			{
				if (node->payload->Target == seen)
				{
					return NULL;
				}
			}
			return seen;
		}
	}
	return NULL;
}

void GComputerPlayer::InGameInit()
{
	Initialised = 1;
	GPlayer* player = GetPlayer();
	if (player != NULL && player->citadel.Get() != NULL)
	{
		ActionState->HandPoint = player->citadel.Get()->Pos.GetLHPoint();
		if (player->citadel.Get() != NULL && player->citadel.Get()->GetCitadelHeart() != NULL &&
		    GetPlayer()->creature.Get() == NULL && GGame::g_game->SkirmishGame != 0 &&
		    !GGame::g_game->IsMultiplayerGame())
		{
			MapCoords coords;
			coords.Clear();
			coords = player->citadel.Get()->GetCitadelHeart()->Pos;
			coords.SetMetersX(coords.MetersX() + 50.0f);
			if (player->citadel.Get()->GetCitadelHeart() != NULL)
			{
				LHPoint position;
				player->citadel.Get()->GetCitadelHeart()->Game3dObject->GetExtraPos(0xf, &position);
				GLandscape::ConvertLandscapePointToMapCoord(position, coords);
			}
			CreateCreatureFromFile((CREATURE_TYPE)GAME_RAND(897, 0x11), coords, "ComputerControlledCreature");
		}
	}
	else
	{
		ActionState->HandPoint.x = 2150.0f;
		ActionState->HandPoint.y = 0.0f;
		ActionState->HandPoint.z = 2620.0f;
	}
	if (player != NULL && player != GGame::g_game->MyPlayer() && player->creature.Get() != NULL)
	{
		if (CreatureSizeMode >= 0 && GGame::g_game->MyPlayer()->creature.Get() != NULL)
		{
			float size = GGame::g_game->MyPlayer()->creature.Get()->GetCreature3D()->Size1;
			size = (GAME_FLOAT_RAND(914, 0.3f) + 0.9f) * size;
			player->creature.Get()->GetCreature3D()->SetSize(size);
			player->creature.Get()->physical->Size = size;
		}
		if (GetCreature() != NULL && player->type == PLAYER_TYPE_COMPUTER)
		{
			GetCreature()->BalanceKnowlegeForComputerPlayer();
		}
	}
	LastThoughtTurn = 0;
}

void GComputerPlayer::ProcessDebug() {}

void GComputerPlayer::ProcessActionState()
{
	if (!ActionState->Process() && DecisionPlayer->RelevantChild != NULL)
	{
		DecisionPlayer->RelevantChild->Suppression *= 0.5f;
	}
	if (!ActionState->IsBusy())
	{
		field_0x1f8[0] = 0;
	}
}

void GComputerPlayer::ProcessSeen()
{
	if (Seen.count > field_0x60 && GGame::g_game->data.GameTurn % 500 == 0)
	{
		GComputerSeen::CleanList(Seen, 8000);
	}
	MapCoords handPos = GetHandPos();
	MapCoords coords = handPos;
	long      spiralX = 1;
	long      spiralZ = 1;
	int       count = 99999;
	do
	{
		if (coords.InBounds() && coords.ToMap() != NULL)
		{
			if (!(GUtils::GetDistanceInMetres(handPos, coords) < 10.0f + field_0x5c))
			{
				return;
			}
			for (Object* object = coords.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = coords.FindType(OBJECT_TYPE_ANY, object))
			{
				OneOffSpellSeed* seed = dynamic_cast<OneOffSpellSeed*>(object);
				if (seed != NULL)
				{
					object = seed;
				}
				GComputerSeen* toSee = GComputerSeen::GetComputerSeen(Seen, object);
				if (toSee != NULL)
				{
					GComputerSeen* seen = NEW(1248) GComputerSeen(toSee);
					Seen.Add(seen);
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	} while (count != 0);
}

bool32_t GComputerPlayer::GiveChildGameThingToGameThing(CPDesireNode& node)
{
	GameThingWithPos* relevant = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThingWithPos* child = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	if (!ValidateObject(child != NULL, "No from object") || !ValidateObject(relevant != NULL, "No to object"))
	{
		return 0;
	}
	if (ActionPickupObject(child))
	{
		PlayerSubActionArgument* argument = NEW(1322) PlayerSubActionArgument(relevant);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(argument));
	}
	return 1;
}

bool32_t GComputerPlayer::GiveChildObjectToRelevantObject(CPDesireNode& node)
{
	GameThingWithPos* child = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	GameThingWithPos* relevant = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (child != NULL && relevant != NULL && ActionPickupObject(child))
	{
		PlayerSubActionArgument* argument = NEW(1341) PlayerSubActionArgument(relevant);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(argument));
		return 1;
	}
	return 0;
}

void GComputerPlayer::AddLookAndLearn(CPDesireNode* node, GameThing* object, float& value, int count,
                                      unsigned long time)
{
}

bool32_t GComputerPlayer::ValidateObject(bool32_t valid, char* failure_text)
{
	return ActionState->ValidateSetup(valid, failure_text);
}

void GComputerPlayer::SetSpeed(float speed)
{
	HandSpeed = speed;
	if (ActionState != NULL)
	{
		ActionState->HandSpeed = speed;
	}
}

void GComputerPlayer::ForceComputerPlayerToPointAndPause(LHPoint& point)
{
	if (ActionState != NULL)
	{
		ActionState->Clear();
		ActionState->HandSpeed = HandSpeed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1475) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_SET_HAND_TO_POS, PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		field_0x1f8[0] = 1;
		Thinking = 1;
	}
}

void GComputerPlayer::ForceComputerPlayerToPointAndPauseDirectY(LHPoint& point)
{
	if (ActionState != NULL)
	{
		ActionState->Clear();
		ActionState->HandSpeed = HandSpeed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1490) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_SET_HAND_TO_POS_DIRECT_Y,
		                          PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		field_0x1f8[0] = 1;
		Thinking = 1;
	}
}

void GComputerPlayer::ForceComputerPlayerToMoveToPointAndPause(LHPoint& point, float hand_speed)
{
	if (ActionState != NULL)
	{
		ActionState->Clear();
		ActionState->HandSpeed = hand_speed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1505) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS, PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		field_0x1f8[0] = 1;
		Thinking = 1;
	}
}

void GComputerPlayer::ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(LHPoint& point, float hand_speed)
{
	if (ActionState != NULL)
	{
		ActionState->Clear();
		ActionState->HandSpeed = hand_speed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1520) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_DIRECT_Y_INTERPOLATION,
		                          PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		field_0x1f8[0] = 1;
		Thinking = 1;
	}
}

void GComputerPlayer::Pause(int pause)
{
	Paused = pause;
	Thinking = pause;
	SetSpeed(HandSpeed);
}

float GComputerPlayer::ActionEffectivenessAtPos(const MapCoords& pos)
{
	if (Influence::CalculatePlayerInfluence(pos, GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, 1) > 0.0f)
	{
		return 1.0f;
	}
	MapCoords nearest(0.0f, 0.0f, 0.0f);
	if (!GetPlayer()->FindNearestPosInsideInfluence(pos, nearest))
	{
		return 0.0f;
	}
	float distance = pos.GetDistance(nearest);
	float modifier = GUtils::GetDistanceModifier(
		distance, GetPlayer()->GetTempFirstInterfaceStatus()->influence->GetMaximumDistance());
	if (modifier < 0.01)
	{
		return 0.0f;
	}
	return modifier * modifier;
}

void GComputerPlayer::ProcessLeashes()
{
	Creature* creature = GetCreature();
	if (creature == NULL)
	{
		return;
	}
	GameThingWithPos* leashed_to = GetObjectCreatureLeashedTo();
	if (leashed_to == NULL)
	{
		return;
	}
	GLeashStatus* leash = GetCreature()->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
	if (leash->LeashType != LEASH_TYPE_EVIL)
	{
		return;
	}
	Creature* target = leashed_to->CastCreature();
	if (target == NULL)
	{
		return;
	}
	if (Influence::CalculatePlayerInfluence(target->Pos, GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, 1) <= 0.0f ||
	    GetCreature()->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_TO_RESTORE_HEALTH)
	{
		leash->ObjectAttachedTo = NULL;
		leash->SetOn(creature, 0);
	}
}

bool GComputerPlayer::ActionPickupObject(GameThingWithPos* object)
{
	if (object->Flags &
	    (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND))
	{
		return false;
	}
	PlayerSubActionArgument* speed_argument = NEW(1713) PlayerSubActionArgument(HandSpeed);
	PlayerSubActionArgument* object_argument = NEW(1712) PlayerSubActionArgument(object);
	ActionState->AddSubAction(PLAYER_SUB_ACTION_PICK_UP_OBJECT,
	                          PlayerSubActionArgument::CreateList(object_argument, speed_argument));
	return true;
}

bool GComputerPlayer::IsGameInPause()
{
	HelpSystem* help = GGame::g_game->help_system;
	bool32_t    widescreen = help->WideScreen && help->WideScreenControl;
	if (Queue.count != 0 || field_0x1f8[0] != 0)
	{
		return false;
	}
	return (help->WideScreen | widescreen) != 0;
}

float GComputerPlayer::GetDesireToUseCreature()
{
	Creature* creature = GetCreature();
	if (creature == NULL)
	{
		return 0.0f;
	}
	GInterfaceStatus* interface_status = creature->GetInterfaceStatusLeashOn();
	if (interface_status == NULL)
	{
		return 1.0f;
	}
	float leashed_time = (float)(uint32_t)(GGame::g_game->data.GameTurn - interface_status->LeashStatus->TimeAttached);
	if (leashed_time <= 450.0f || creature->IsFighting())
	{
		return 0.0f;
	}
	leashed_time = (leashed_time - 450.0f) * (1.0f / 450.0f);
	float             life = creature->GetLife() > 0.5f ? 1.0f : creature->GetLife();
	CreaturePhysical* body = creature->physical;
	float             rest = body->Exhaustion < 0.5f ? 1.0f : 1.0f - body->Exhaustion;
	float             energy = body->Energy > 0.5f ? 1.0f : body->Energy;
	float             desire = life * energy * rest;
	if (creature->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_TO_RESTORE_HEALTH)
	{
		desire = 0.0f;
	}
	desire *= leashed_time;
	return desire < 1.0f ? desire : 1.0f;
}

float GComputerPlayer::ActionEffectivenessAtPosTowards(const MapCoords& towards, const MapCoords& pos)
{
	float angle = pos.GetAngle(towards);
	return ActionEffectivenessAtPos(pos + GUtils::GetPosFromAngle(angle, HandSpeed * 2.0f));
}
