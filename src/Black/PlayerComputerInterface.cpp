#include "PlayerComputer.h"

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include <string.h> /* For strlen, strncpy, _strnicmp */

#include "Citadel.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Player.h"
#include "ScriptMarker.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

void GComputerPlayer::QueueAction(char* name, GameThing* object, GameThing* target)
{
	GComputerPlayerQueue::Create(*this, name, object, target);
}

void GComputerPlayer::ForceAction(char* name, GameThing* object, GameThing* target, float desire)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(name, 0);
	if (node == NULL)
	{
		return;
	}
	if (_strnicmp(name, "DIRECT", 6) == 0)
	{
		node->RelevantObject = object;
		node->Argument.Thing = dynamic_cast<GameThingWithPos*>(target);
		if (node->CallPerformAction(this) == 1)
		{
			field_0x1f8[0] = 1;
			return;
		}
	}
	ScriptMarker* marker = dynamic_cast<ScriptMarker*>(target);
	if (marker != NULL)
	{
		node->ForceAction(this, object, marker->Pos.GetLHPoint(), desire);
		return;
	}
	node->ForceAction(this, object, target, desire);
}

void GComputerPlayer::SetPersonality(char* name, float value)
{
	unsigned long index = 0;
	for (CPDesireNode* node = DecisionPlayer->FindDesireNode(name, index); node != NULL;
	     node = DecisionPlayer->FindDesireNode(name, index))
	{
		node->Personality = value;
		++index;
	}
}

void GComputerPlayer::SetSuppression(char* name, float value)
{
	unsigned long index = 0;
	for (CPDesireNode* node = DecisionPlayer->FindDesireNode(name, index); node != NULL;
	     node = DecisionPlayer->FindDesireNode(name, index))
	{
		node->Suppression = value;
		++index;
	}
}

CPDesireNode* CPDecisionPlayer::FindDesireNode(char* name, unsigned long index)
{
	return CPDesireNode::FindDesireNode(name, index);
}

CPDesireNode* CPDesireNode::FindDesireNode(char* name, unsigned long& index)
{
	char*  colon = strrchr(GetInfo()->Name, ':');
	size_t length;
	if (colon != NULL)
	{
		length = strlen(GetInfo()->Name) - strlen(colon);
	}
	else
	{
		length = strlen(GetInfo()->Name);
	}
	if (strncmp(GetInfo()->Name, name, length) == 0)
	{
		if (index == 0)
		{
			return this;
		}
		index--;
	}
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		CPDesireNode* found = node->payload->FindDesireNode(name, index);
		if (found != NULL)
		{
			return found;
		}
	}
	return NULL;
}

bool CPDesireNode::SaveNode(GameOSFile& file)
{
	file.Write(GetInfo()->Name, strlen(GetInfo()->Name) + 1, NULL);
	file.Write(&Personality, sizeof(Personality), NULL);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		if (!node->payload->SaveNode(file))
		{
			return false;
		}
	}
	return true;
}

bool CPDesireNode::LoadNode(GameOSFile& file)
{
	file.Read(GetInfo()->Name, strlen(GetInfo()->Name) + 1, NULL);
	file.Read(&Personality, sizeof(Personality), NULL);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		if (!node->payload->LoadNode(file))
		{
			return false;
		}
	}
	return true;
}

void GComputerPlayer::SavePersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return;
	}
	DecisionPlayer->SaveNode(file);
}

void GComputerPlayer::LoadPersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_READ_WRITE) != LH_FILE_RESULT_OK)
	{
		return;
	}
	DecisionPlayer->LoadNode(file);
}

GComputerPlayerQueue::GComputerPlayerQueue(char* name, GameThing* target, GameThing* target2)
{
	next = NULL;
	strncpy(Name, name, sizeof(Name));
	Target = target;
	Target2 = target2;
	field_0x120 = GGame::g_game->data.GameTurn;
}

GComputerPlayerQueue::~GComputerPlayerQueue() {}

void GComputerPlayerQueue::Add(GComputerPlayer& player)
{
	GComputerPlayerQueue* last = player.Queue.head;
	if (last != NULL)
	{
		while (last->next.Get() != NULL)
		{
			last = last->next.Get();
		}
		last->next = this;
	}
	else
	{
		player.Queue.head = this;
	}
	player.Queue.count++;
}

void GComputerPlayerQueue::Remove(GComputerPlayer& player)
{
	if (player.Queue.head == this)
	{
		player.Queue.head = next.Get();
	}
	else
	{
		GComputerPlayerQueue* previous = player.Queue.head;
		while (previous != NULL && previous->next.Get() != this)
		{
			previous = previous->next.Get();
		}
		if (previous == NULL)
		{
			return;
		}
		previous->next = next.Get();
	}
	player.Queue.count--;
}

GComputerPlayerQueue* GComputerPlayerQueue::Create(GComputerPlayer& player, char* name, GameThing* target,
                                                   GameThing* target2)
{
	GComputerPlayerQueue* queue = NEW(358) GComputerPlayerQueue(name, target, target2);
	if (queue != NULL)
	{
		queue->Add(player);
	}
	return queue;
}

void GComputerPlayerQueue::Destroy(GComputerPlayer& player)
{
	Remove(player);
}

bool GComputerPlayerQueue::ForceNext(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	if (queue == NULL)
	{
		return false;
	}
	player.ForceAction(queue->Name, queue->Target, queue->Target2, 1.0f);
	queue->Destroy(player);
	return true;
}

bool32_t GComputerPlayerQueue::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteArray(Name, sizeof(Name));
	file.WritePtr(Target);
	file.WritePtr(Target2);
	file.WriteIt(field_0x120);
	return true;
}

bool32_t GComputerPlayerQueue::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadArray(Name);
	file.ReadPtr(&Target);
	file.ReadPtr(&Target2);
	file.ReadIt(field_0x120);
	return true;
}

void GComputerPlayer::ClearActionAndQueue()
{
	ActionState->Clear();
	Queue.DeleteAll();
}

float GComputerPlayer::GetAttitudeToPlayer(GPlayer* player)
{
	return AttitudeToPlayer[player->GetPlayerNumber()]->Attitude;
}

void GComputerPlayer::SetAttitudeToPlayer(GPlayer* player, float attitude)
{
	AttitudeToPlayer[player->GetPlayerNumber()]->Attitude = attitude;
}

bool32_t GComputerPlayer::DirectPerformPickupAndDropObject(CPDesireNode& node)
{
	Object*       object = dynamic_cast<Object*>(node.GetRelevantObject());
	ScriptMarker* marker = dynamic_cast<ScriptMarker*>(node.Argument.Thing);
	if (ValidateObject(object != NULL, "No Pickup object") && ValidateObject(marker != NULL, "No Drop Pos") &&
	    ActionPickupObject(object))
	{
		PlayerSubActionArgument* speed = NEW(457) PlayerSubActionArgument(HandSpeed);
		PlayerSubActionArgument* position = NEW(456) PlayerSubActionArgument(marker->Pos.GetLHPoint());
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
		                          PlayerSubActionArgument::CreateList(position, speed));
		return 1;
	}
	return 0;
}

void GComputerPlayerQueue::ValidateAll(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	while (queue != NULL)
	{
		GComputerPlayerQueue* next = queue->next.Get();
		bool                  invalid = false;
		if (queue->Target != NULL && !queue->Target->IsAvailable())
		{
			invalid = true;
		}
		if ((queue->Target2 != NULL && !queue->Target2->IsAvailable()) || invalid)
		{
			queue->Destroy(player);
		}
		queue = next;
	}
}

// BW1W120 00664a50 BW1M119 014c7170
float GComputerPlayer::GetSpellAvailableTimeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	*icon = NULL;
	Citadel* citadel = GetPlayer()->citadel.Get();
	if (citadel == NULL)
	{
		return 0.0f;
	}
	SpellIcon* spellIcon = citadel->FindSpellIcon(type);
	if (spellIcon == NULL)
	{
		return 0.0f;
	}
	WorshipSpellIcon* found = spellIcon->GetWorshipSpellIcon();
	WorshipSite*      site = found->GetWorshipSite();
	float             desire = found->GetChargeUpSpeedDesire();
	SetCastRequested(type);
	if (desire < 1.0f)
	{
		if (site == NULL || !site->IsBuilt() || !site->IsRepaired() || site->GetNumberVillagersWorshipping() == 0)
		{
			return 0.0f;
		}
	}
	*icon = found;
	return desire;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeat(CPDesireNode& node)
{
	return 1.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayer(CPDesireNode& node)
{
	GPlayer* best_player = NULL;
	float    best = 0.0f;
	for (GPlayer* other = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); other != NULL;
	     other = GGame::g_game->GetNextActivePlayerAndNeutral(other))
	{
		if (other != GetPlayer() && !other->IsAllied(GetPlayer()))
		{
			float sensible = GetPlayer()->CalculateDesireToAttack(other);
			sensible = GetAttitudeToPlayer(other) * sensible;
			if (sensible > best || best_player == NULL)
			{
				best = sensible;
				best_player = other;
			}
		}
	}
	if (best_player != NULL)
	{
		node.RelevantObject = best_player;
	}
	if (best < 1.0f)
	{
		return best;
	}
	return 1.0f;
}

bool32_t GComputerPlayer::ThrowSomethingAtPlayer(CPDesireNode& node)
{
	node.GetRelevantObject();
	node.GetParentObject();
	return 0;
}

float GComputerPlayer::FindPlayerToGiveToAndReturnHowSensibleToGivePlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToTalkToAndReturnHowSensibleToTalkToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToThrowToAndReturnHowSensibleToThrowToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(CPDesireNode& node)
{
	for (GPlayer* other = GGame::g_game->GetNextActivePlayer(NULL); other != NULL;
	     other = GGame::g_game->GetNextActivePlayer(other))
	{
		if (other != GetPlayer() && !other->IsAllied(GetPlayer()))
		{
			node.RelevantObject = other;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfSpells(CPDesireNode& node)
{
	return FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(node);
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfWorshippers(
	CPDesireNode& node)
{
	unsigned long worshippers = GetPlayer()->GetTotalWorshipers();
	unsigned long population = GetPlayer()->GetTotalPopulation();
	float         own_ratio = ((float)worshippers + 0.0001f) / ((float)population + 0.0001f);
	float         best = own_ratio;
	float         reference = own_ratio;
	float         candidate = own_ratio;
	GPlayer*      best_player = NULL;
	for (GPlayer* other = GGame::g_game->GetNextActivePlayer(NULL); other != NULL;
	     other = GGame::g_game->GetNextActivePlayer(other))
	{
		if (other != GetPlayer() && !other->IsAllied(GetPlayer()))
		{
			other->GetTotalWorshipers();
			other->GetTotalPopulation();
			if (candidate > best)
			{
				best = candidate;
				best_player = other;
			}
		}
	}
	if (best_player == NULL)
	{
		return 0.0f;
	}
	node.RelevantObject = best_player;
	return best - reference;
}
