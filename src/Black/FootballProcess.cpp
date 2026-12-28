#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"

#include "Ball.h"
#include "Game.h"
#include "GameInfo.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "Reaction.h"
#include "Town.h"
#include "TownDesire.h"
#include "TownInfo.h"
#include "Utils.h"
#include "Villager.h"

#define FOOTBALL_DEBUG_CATEGORY           4
#define FOOTBALL_BALL_MAX_DISTANCE        100.0f
#define FOOTBALL_BALL_HELD_MAX_DISTANCE   80.0f
#define FOOTBALL_KICK_OFF_WAIT_SECONDS    30.0f
#define FOOTBALL_ABANDON_WAIT_SECONDS     180.0f
#define FOOTBALL_MIN_PLAYERS_PER_SIDE     2
#define FOOTBALL_MAX_AVAILABLE_TURNS      1800
#define FOOTBALL_GOAL_PAUSE_TURNS         70
#define FOOTBALL_MEXICAN_WAVE_PAUSE_TURNS 0x100
#define FOOTBALL_STATE_NAME_LENGTH        64
static char FootballStateNames[5][FOOTBALL_STATE_NAME_LENGTH] = {"WaitingForPlayers", "Playing", "Paused", "Scored",
                                                                 "Ended"};

uint32_t Football::Process()
{
	static uint32_t lastDebugTurn = 0;

	Ball* ball = GetBall();
	if (GUtils::GetDistanceInMetres(ball->Pos, Pos) > FOOTBALL_BALL_MAX_DISTANCE || ball->Pos.IsWater())
	{
		ball->ToBeDeleted(0);
		TheBall = NULL;
		GetBall();
		return 1;
	}
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		if (player->GetLeaderInterfaceStatus() != NULL &&
		    player->GetLeaderInterfaceStatus()->GetFirstObjectInCurrentHand() == ball)
		{
			if (GUtils::GetDistanceInMetres(ball->Pos, Pos) > FOOTBALL_BALL_HELD_MAX_DISTANCE)
			{
				ball->ToBeDeleted(0);
				TheBall = NULL;
				GetBall();
				return 1;
			}
		}
	}
	if (GGame::g_game->GetGameTurn() != lastDebugTurn)
	{
		lastDebugTurn = GGame::g_game->GetGameTurn();
		GGlobal::Global.debug.SetMessage(FOOTBALL_DEBUG_CATEGORY, "Football State: %s", FootballStateNames[PlayState]);
		GGlobal::Global.debug.SetMessage(FOOTBALL_DEBUG_CATEGORY, "Home (%d) v Away (%d)", HomeScore, AwayScore);
		if (MexicanWaveTimer == 0)
		{
			if (MexicanWave[MexicanWaveIndex].Get() != NULL && !MexicanWave[MexicanWaveIndex].Get()->IsMoving())
			{
				MexicanWave[MexicanWaveIndex].Get()->SetTopState(VILLAGER_STATE_FOOTBALL_MEXICAN_WAVE);
			}
			MexicanWaveIndex++;
			if (MexicanWaveIndex >= ARRAY_SIZE(MexicanWave))
			{
				MexicanWaveTimer = FOOTBALL_MEXICAN_WAVE_PAUSE_TURNS;
				MexicanWaveIndex = 0;
			}
		}
		else
		{
			MexicanWaveTimer--;
		}
		if (PlayState == FOOTBALL_STATES_0)
		{
			if (HomeTeam.count > FOOTBALL_MIN_PLAYERS_PER_SIDE && AwayTeam.count > FOOTBALL_MIN_PLAYERS_PER_SIDE)
			{
				TurnCounter++;
				if (TurnCounter > GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(FOOTBALL_KICK_OFF_WAIT_SECONDS))
				{
					if ((ball->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) == 0)
					{
						ball->MoveMapObject(Pos);
					}
					ReadyForKickOff = 1;
					TurnCounter = 0;
				}
				if (ReadyForKickOff == 1 && HasMostPlayersGotIntoPosition() == 1)
				{
					PlayState = FOOTBALL_STATES_IN_PLAY;
					PlayStateTimer = (uint32_t)(FOOTBALL_PLAY_STATE_SECONDS * GGameInfo::Info.NumGameTicksPerSecond());
					SortNearestToEnemyGoal();
					for (int sideA = 0; sideA < ARRAY_SIZE(NearestToEnemyGoal); sideA++)
					{
						AssignTeamMembersTasks(NearestToEnemyGoal[sideA]);
					}
				}
			}
			else
			{
				TurnCounter++;
				if (TurnCounter > GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(FOOTBALL_ABANDON_WAIT_SECONDS))
				{
					LHLinkedNode<Villager*>* node = HomeTeam.GetStart();
					while (node != NULL)
					{
						LHLinkedNode<Villager*>* next = node->next.Get();
						Villager*                villager = node->payload;
						if (node != NULL && villager != NULL)
						{
							villager->SetTopState(VILLAGER_STATE_GO_HOME);
						}
						node = next;
					}
					node = AwayTeam.GetStart();
					while (node != NULL)
					{
						LHLinkedNode<Villager*>* next = node->next.Get();
						Villager*                villager = node->payload;
						if (node != NULL && villager != NULL)
						{
							villager->SetTopState(VILLAGER_STATE_GO_HOME);
						}
						node = next;
					}
					if (TheBall != NULL)
					{
						Reaction::RemoveAllReactionsInitiatedByObject(TheBall);
					}
				}
			}
		}
		else if (PlayState == FOOTBALL_STATES_IN_PLAY)
		{
			if (HomeTeam.count == 0 || AwayTeam.count == 0 || (HomeTeam.count == 1 && AwayTeam.count == 1))
			{
				PlayState = FOOTBALL_STATES_0;
			}
			else
			{
				if (AvailableToVillagers == 1)
				{
					TurnCounter++;
					DesireSort* desire = GetTown()->desire.GetSortedDesire(0);
					if (desire->Type != TOWN_DESIRE_INFO_FOR_RELAXATION &&
					    desire->Type != TOWN_DESIRE_INFO_FOR_PLAYTIME && TurnCounter > FOOTBALL_MAX_AVAILABLE_TURNS)
					{
#if !defined(VERSION_BW1W100)
						LastMatchTurn = GGame::g_game->GetGameTurn();
#endif
						StopFootballGame();
					}
				}
				Ball* playBall = GetBall();
				if (playBall != NULL)
				{
					if (ProcessBall(playBall) != 1)
					{
						Villager* homeVillager = HomeTeam.GetStart() != NULL ? HomeTeam.GetStart()->payload : NULL;
						Villager* awayVillager = AwayTeam.GetStart() != NULL ? AwayTeam.GetStart()->payload : NULL;
						float homeDistance = (float)(uint32_t)GUtils::FastDistance(homeVillager->Pos, playBall->Pos);
						float awayDistance = (float)(uint32_t)GUtils::FastDistance(awayVillager->Pos, playBall->Pos);
						Villager* fetcher = homeVillager;
						if (!(awayDistance < homeDistance))
						{
							fetcher = awayVillager;
						}
						LHLinkedNode<Villager*>* node;
						for (node = HomeTeam.GetStart(); node != NULL; node = node->next.Get())
						{
							Villager* villager = node->payload;
							if (villager != fetcher && villager != BallChaser && PlayState != FOOTBALL_STATES_3 &&
							    villager->GetTopState() != VILLAGER_STATE_FOOTBALL_MATCH_PAUSED)
							{
								villager->SetTopState(VILLAGER_STATE_FOOTBALL_MATCH_PAUSED);
							}
						}
						for (node = AwayTeam.GetStart(); node != NULL; node = node->next.Get())
						{
							Villager* villager = node->payload;
							if (villager != fetcher && villager != BallChaser && PlayState != FOOTBALL_STATES_3 &&
							    villager->GetTopState() != VILLAGER_STATE_FOOTBALL_MATCH_PAUSED)
							{
								villager->SetTopState(VILLAGER_STATE_FOOTBALL_MATCH_PAUSED);
							}
						}
						if (BallChaser == NULL)
						{
							fetcher->StartMoveToObject(playBall, VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
							BallChaser = fetcher;
						}
					}
					else
					{
						BallChaser = NULL;
						SortList(HomeTeam, 0);
						SortList(AwayTeam, 1);
						SortNearestToEnemyGoal();
						if (PlayStateTimer >=
						    GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(FOOTBALL_PLAY_STATE_SECONDS))
						{
							for (int sideB = 0; sideB < ARRAY_SIZE(NearestToEnemyGoal); sideB++)
							{
								AssignTeamMembersTasks(NearestToEnemyGoal[sideB]);
							}
							PlayStateTimer = 0;
						}
						else
						{
							PlayStateTimer++;
						}
						for (int sideC = 0; sideC < ARRAY_SIZE(NearestToEnemyGoal); sideC++)
						{
							AssignTeamMembersSubTasks(NearestToEnemyGoal[sideC]);
						}
					}
				}
				field_0x20c = 0;
			}
		}
		else if (PlayState == FOOTBALL_STATES_3)
		{
			GoalTimer++;
			if (GoalTimer > FOOTBALL_GOAL_PAUSE_TURNS)
			{
				PlayState = FOOTBALL_STATES_IN_PLAY;
				PlayStateTimer = (uint32_t)(FOOTBALL_PLAY_STATE_SECONDS * GGameInfo::Info.NumGameTicksPerSecond());
			}
		}
	}

	if (TheBall != NULL && !TheBall->IsAvailable())
	{
		TheBall = NULL;
		StopGame();
	}
	for (int playerIndex = 0; playerIndex < ARRAY_SIZE(Players); playerIndex++)
	{
		if (Players[playerIndex] != NULL && !Players[playerIndex]->IsAvailable())
		{
			Players[playerIndex] = NULL;
		}
	}
	for (int thingIndex = 0; thingIndex < ARRAY_SIZE(Spectators); thingIndex++)
	{
		if (Spectators[thingIndex] != NULL && !Spectators[thingIndex]->IsAvailable())
		{
			Spectators[thingIndex] = NULL;
		}
	}
	if (field_0x140 != NULL && !field_0x140->IsAvailable())
	{
		field_0x140 = NULL;
	}
	if (Referee != NULL && !Referee->IsAvailable())
	{
		Referee = NULL;
	}
	LHLinkedNode<Villager*>* node = HomeTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
		{
			HomeTeam.Remove(node->payload);
		}
		node = next;
	}
	node = AwayTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
		{
			AwayTeam.Remove(node->payload);
		}
		node = next;
	}
	for (int sideD = 0; sideD < ARRAY_SIZE(NearestToEnemyGoal); sideD++)
	{
		node = NearestToEnemyGoal[sideD].GetStart();
		while (node != NULL)
		{
			LHLinkedNode<Villager*>* next = node->next.Get();
			if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
			{
				NearestToEnemyGoal[sideD].Remove(node->payload);
			}
			node = next;
		}
	}
	for (int sideE = 0; sideE < ARRAY_SIZE(MarkTargets); sideE++)
	{
		if (MarkTargets[sideE] != NULL && !MarkTargets[sideE]->IsAvailable())
		{
			MarkTargets[sideE] = NULL;
		}
		if (NearestDefenderToBall[sideE] != NULL && !NearestDefenderToBall[sideE]->IsAvailable())
		{
			NearestDefenderToBall[sideE] = NULL;
		}
	}
	if (BallChaser != NULL && !BallChaser->IsAvailable())
	{
		BallChaser = NULL;
	}
	for (int waveIndex = 0; waveIndex < ARRAY_SIZE(MexicanWave); waveIndex++)
	{
		if (MexicanWave[waveIndex].Get() != NULL && !MexicanWave[waveIndex].Get()->IsAvailable())
		{
			MexicanWave[waveIndex] = NULL;
		}
	}
	return 1;
}

void Football::AssignTeamMembersTasks(LHLinkedList<Villager*>& team)
{
	unsigned long index = 0;
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		VILLAGER_STATES state;
		if (index == team.count - 1)
		{
			state = VILLAGER_STATE_FOOTBALL_GOALIE;
		}
		else if (index >= team.count / 2)
		{
			state = VILLAGER_STATE_FOOTBALL_DEFENDER;
			node->payload->FootballPositionIndex = index - team.count / 2;
		}
		else
		{
			state = VILLAGER_STATE_FOOTBALL_ATTACKER;
			node->payload->FootballPositionIndex = index;
		}
		Villager* villager = node->payload;
		if (villager->GetFinalState() != state)
		{
			Villager* player = node->payload;
			player->SetTopState(state);
			player->TurnsUntilNextStateChange = FOOTBALL_SUB_STATE_TURNS;
			player->FootballSubStateDone = true;
		}
		villager->AssignFootballSubState();
	}
}

void Football::AssignTeamMembersSubTasks(LHLinkedList<Villager*>& team)
{
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->AssignFootballSubState();
	}
}

// BW1W120 inlined BW1M119 inlined
static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager);

static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager)
{
	int index = 0;
	for (LHLinkedNode<Villager*>* node = list.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		if (node->payload == villager)
		{
			return index;
		}
	}
	return -1;
}

int Football::GetHowCloseToBallIndex(Villager* villager)
{
	if (IsPlayerOnHomeTeam(villager))
	{
		return GetIndexInList(HomeTeam, villager);
	}
	return GetIndexInList(AwayTeam, villager);
}

int Football::GetHowCloseToGoalIndex(Villager* villager)
{
	bool32_t onHomeTeam = IsPlayerOnHomeTeam(villager);
	return GetIndexInList(NearestToEnemyGoal[!onHomeTeam], villager);
}

void Football::SetPlayState(FOOTBALL_STATES state)
{
	PlayState = state;
	PlayStateTimer = (uint32_t)(FOOTBALL_PLAY_STATE_SECONDS * GGameInfo::Info.NumGameTicksPerSecond());
}

void Football::SortList(LHLinkedList<Villager*>& list, unsigned long side)
{
	Ball* ball = GetBall();
	if (ball == NULL || !ball->IsAvailable())
	{
		CreateBall();
		ball = GetBall();
	}
	if (list.count > 0 && ball != NULL)
	{
		bool32_t sorted = false;
		while (!sorted)
		{
			LHLinkedNode<Villager*>* node = list.GetStart();
			sorted = true;
			for (unsigned long i = 0; i < list.count - 1; i++)
			{
				Villager*     current = node->payload;
				Villager*     next = node->next.Get()->payload;
				unsigned long distance = GUtils::FastDistance(current->Pos, ball->Pos);
				if (GUtils::FastDistance(next->Pos, ball->Pos) < distance)
				{
					node->payload = next;
					node->next.Get()->payload = current;
					sorted = false;
				}
				node = node->next.Get();
			}
		}

		unsigned long            nearest = 0xffffffff;
		LHLinkedNode<Villager*>* node;
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_ATTACKER && distance < nearest)
			{
				nearest = distance;
				MarkTargets[side] = villager;
			}
		}
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_DEFENDER && distance < nearest)
			{
				nearest = distance;
				NearestDefenderToBall[side] = villager;
			}
		}
	}
}

void Football::SortNearestToEnemyGoal()
{
	for (unsigned long side = 0; side < 2; side++)
	{
		LHLinkedList<Villager*>& list = NearestToEnemyGoal[side];
		list.RemoveAll();
		LHLinkedList<Villager*>& team = side == 0 ? HomeTeam : AwayTeam;
		MapCoords                goal = GetGoalPosition(!side);
		for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager* villager = node->payload;
			if (NearestToEnemyGoal[side].count == 0)
			{
				list.Add(villager);
				continue;
			}
			unsigned long            distance = GUtils::FastDistance(goal, villager->Pos);
			bool32_t                 inserted = false;
			LHLinkedNode<Villager*>* other;
			for (other = list.GetStart(); other != NULL; other = other->next.Get())
			{
				if (distance < GUtils::FastDistance(goal, other->payload->Pos))
				{
					LHLinkedNode<Villager*>* previous = NULL;
					for (LHLinkedNode<Villager*>* search = list.GetStart(); search != NULL && search != other;
					     search = search->next.Get())
					{
						previous = search;
					}
					list.InsertAfter(villager, previous);
					inserted = true;
					break;
				}
			}
			if (!inserted)
			{
				list.AddToLast(villager);
			}
		}
	}
}
