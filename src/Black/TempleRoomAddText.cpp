#include <ctype.h> /* For iswspace */

#include "TempleRoom.h"

#include <stdlib.h> /* For _wtoi */
#include <string.h> /* For memset, wcscat, wcscpy, wcslen, wcsncat, wcsncpy, wcsstr */

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include "BindableAction.h"    /* For struct BindableAction */
#include "ColourConstants.h"   /* For White */
#include "ControlMap.h"        /* For class ControlMap */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Setup.h"             /* For SCRIPT_TEXT_NON_BREAKING_SPACE */

#include <wchar.h>
#include "Alignment.h"
#include "ChallengeRoom.h"
#include "Creature.h"
#include "CreatureAttitudeToCreature.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "CreatureReceiveSpell.h"
#include "GameStats.h"
#include "HelpText.h"
#include "Temple.h"

#define TEMPLE_ROOM_PERCENT              100.0f
#define TEMPLE_ROOM_LEVEL_TEXT_COUNT     5
#define TEMPLE_ROOM_LEVEL_TEXT_SCALE     5.0f
#define TEMPLE_ROOM_WARMTH_OFFSET        1.0f
#define TEMPLE_ROOM_WARMTH_SCALE         0.5f
#define TEMPLE_ROOM_COLOUR_BUFFER_SIZE   0x100
#define TEMPLE_ROOM_STATISTIC_FORMAT     L"%s: %i"
#define TEMPLE_ROOM_DOMINANT_DESIRE_TEXT 0x248
#define TEMPLE_ROOM_SCROLL_TEXT_WIDTH    230

void TempleRoom::AddRawText(wchar_t* text, wchar_t* raw_text)
{
	if (wcslen(text) + wcslen(raw_text) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(raw_text, text);
		AddNewLine(text);
	}
}

void TempleRoom::SubstituteInteger(wchar_t* text, wchar_t* source, unsigned long value)
{
	wchar_t number[128];
	memset(number, 0, sizeof(number));
	wchar_t* rest = wcsstr(source, L"$I");
	if (rest == NULL)
	{
		rest = source + wcslen(source);
	}
	size_t length = wcslen(source);
	rest += 2;
	size_t  restLength = wcslen(rest);
	wchar_t line[64];
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(number, L"%i", value);
	wcscat(line, number);
	wcsncat(line, rest, restLength);
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SubstituteText(wchar_t* text, wchar_t* source, wchar_t* replacement)
{
	wchar_t* copy = NEW(733) wchar_t[wcslen(replacement) + 1];
	memset(copy, 0, wcslen(replacement) + 1);
	wchar_t* rest = wcsstr(source, L"$s");
	size_t   length = wcslen(source);
	rest += 2;
	size_t  restLength = wcslen(rest);
	wchar_t line[1024];
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(copy, L"%s", replacement);
	wcscat(line, copy);
	wcsncat(line, rest, restLength);
	delete copy;
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SeeIfAnyCuttingUpOfTheTextNeedsDoing(wchar_t* text, wchar_t* new_text)
{
	wchar_t line[1024];
	wcscpy(line, text);
	int gesture = -1;
	int key = -1;
	int length = wcslen(line);
	for (int i = 0; i < length; i++)
	{
		if (line[i] == L'$' || line[i] == L'/' || line[i] == L'\\')
		{
			if (line[i + 1] == L'g' || line[i + 1] == L'G')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				gesture = _wtoi(number);
			}
			else if (line[i + 1] == L'm' || line[i + 1] == L'M')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				key = _wtoi(number);
				if (key >= 0 && key < _BINDABLE_ACTION_SIZE)
				{
					wcscat(line, L"(");
					wchar_t keyText[256];
					wchar_t mouseText[256];
					keyText[0] = L'\0';
					mouseText[0] = L'\0';
					GGame::g_game->control_map->BindableActions[key].GetKeyText(keyText);
					GGame::g_game->control_map->BindableActions[key].GetMouseText(mouseText);
					if (keyText[0] != L'\0')
					{
						wcscat(line, keyText);
					}
					if (mouseText[0] != L'\0')
					{
						wchar_t* mouse = mouseText;
						while (iswspace(*mouse) && *mouse != L'\0')
						{
							mouse++;
						}
						if (*mouse == L'(')
						{
							mouse++;
						}
						if (mouse[wcslen(mouse) - 1] == L')')
						{
							mouse[wcslen(mouse) - 1] = L'\0';
						}
						if (*mouse != L'\0')
						{
							if (keyText[0] != L'\0')
							{
								wcscat(line, L" ");
							}
							wcscat(line, mouse);
						}
					}
					wcscat(line, L")");
				}
			}
			else
			{
				while (i < length && !iswspace(line[i]))
				{
					line[i] = SCRIPT_TEXT_NON_BREAKING_SPACE;
					i++;
				}
			}
		}
	}
	uint32_t width = TEMPLE_ROOM_SCROLL_TEXT_WIDTH;
	while (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
	{
		float textSize = ScrollLineHeight;
		width = ScrollFont->GetStringWidth(line, wcslen(line), textSize) * 1.75f;
		if (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
		{
			float    ratio = (float)TEMPLE_ROOM_SCROLL_TEXT_WIDTH / width;
			uint32_t cut = wcslen(line) * ratio;
			for (uint32_t j = 0; j < wcslen(line); j++)
			{
				if ((line[j] == L' ' || line[j] == SCRIPT_TEXT_NON_BREAKING_SPACE) && (float)j / wcslen(line) < ratio)
				{
					cut = j;
				}
			}
			wcsncat(new_text, line, cut);
			AddNewLine(new_text);
			if (line[cut] == L' ' || line[cut] == SCRIPT_TEXT_NON_BREAKING_SPACE)
			{
				cut++;
			}
			wcscpy(line, line + cut);
		}
		else
		{
			wcscat(new_text, line);
			AddNewLine(new_text);
		}
	}
	if (gesture >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_GESTURE;
		marker[1] = gesture + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
	if (key >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_KEY;
		marker[1] = key + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
}

static void AddInteger(wchar_t* text, unsigned long help_text, unsigned long value)
{
	TempleRoom::SubstituteInteger(text, HelpTextData::GetTextL(help_text), value);
	TempleRoom::AddNewLine(text);
}

static void AddString(wchar_t* text, unsigned long help_text, wchar_t* replacement)
{
	TempleRoom::SubstituteText(text, HelpTextData::GetTextL(help_text), replacement);
	TempleRoom::AddNewLine(text);
}

static void AddPercent(wchar_t* text, unsigned long help_text, float proportion)
{
	AddInteger(text, help_text, (long)(proportion * TEMPLE_ROOM_PERCENT));
}

// The text of the level that a value, scaled to the number of levels, is at.
static wchar_t* GetLevelText(unsigned long first_text, float level)
{
	unsigned long index = (unsigned long)(int)(level * TEMPLE_ROOM_LEVEL_TEXT_SCALE);
	if (index > TEMPLE_ROOM_LEVEL_TEXT_COUNT - 1)
	{
		index = TEMPLE_ROOM_LEVEL_TEXT_COUNT - 1;
	}
	return HelpTextData::GetTextL(first_text + index);
}

static wchar_t* GetAlignmentText(float alignment)
{
	return HelpTextData::GetTextL(HELP_TEXT_ALIGNMENT_01 + GAlignment::GetDiscreteAlignmentValue(alignment));
}

// Adds the text of a help text id to the text of a scroll, with the numbers and names that belong in it.
#ifdef VERSION_BW1WCI
void TempleRoom::AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index, Creature* creature)
#else
void TempleRoom::AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index)
#endif
{
	if (help_text == 0)
	{
		return;
	}
	GPlayer& player = GGame::g_game->players[GGame::g_game->PlayerIndex];
#ifdef VERSION_BW1WCI
	if (creature == NULL)
	{
		creature = player.creature.Get();
	}
#else
	Creature* creature = player.creature.Get();
#endif
	switch (help_text)
	{
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES:
		AddInteger(text, help_text, GGame::g_game->temple->GetNumberOfChallenges());
		return;
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES:
		AddInteger(text, help_text, GGame::g_game->temple->GetNumberOfCompletedChallenges());
		return;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NAME:
		if (creature != NULL)
		{
			AddString(text, help_text, creature->name);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AGE:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->physical->Age);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH:
		if (creature != NULL)
		{
			AddInteger(text, help_text, (long)(creature->GetLife() * (double)TEMPLE_ROOM_PERCENT));
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT:
		if (creature != NULL)
		{
			AddString(text, help_text, GetAlignmentText(creature->alignment->Value));
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->Energy);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->strength);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->Fatness);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->Exhaustion);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->Dehydration);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ITCHINESS:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->Itchiness);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->physical->AmountOfPoo);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumPeopleKilled);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumAnimalsKilled);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumCreaturesKilled);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumBattlesFought);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumBattlesWon);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumPoos);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->NumMushroomsEaten);
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH:
		if (creature != NULL)
		{
			float level = (creature->physical->Warmth + TEMPLE_ROOM_WARMTH_OFFSET) * TEMPLE_ROOM_WARMTH_SCALE;
			AddString(text, help_text, GetLevelText(HELP_TEXT_HOW_WARM_01, level));
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS:
		if (creature != NULL)
		{
			AddString(text, help_text, GetLevelText(HELP_TEXT_HOW_ILL_01, creature->physical->Illness));
			return;
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED:
		if (creature != NULL)
		{
			wchar_t* spell = HelpTextData::GetTextL(HELP_TEXT_DIALOG_ADDITION_101);
			for (int i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
			{
				if (creature->ReceiveSpell->data[i].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE)
				{
					spell = HelpTextData::GetTextL(HELP_TEXT_CREATURE_RECEIVED_SPELL_01 + i);
					break;
				}
			}
			AddString(text, help_text, spell);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_GREEDY:
	case HELP_TEXT_ROOM_PERSONALITY_LETHARGIC:
	case HELP_TEXT_ROOM_PERSONALITY_ANGRY:
	case HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE:
	case HELP_TEXT_ROOM_PERSONALITY_TERRIFIED:
	case HELP_TEXT_ROOM_PERSONALITY_PLAYFUL:
		if (creature != NULL)
		{
			CREATURE_DESIRES desire = CREATURE_DESIRE_HUNGER;
			switch (help_text)
			{
			case HELP_TEXT_ROOM_PERSONALITY_LETHARGIC:
				desire = CREATURE_DESIRE_TIREDNESS;
				break;
			case HELP_TEXT_ROOM_PERSONALITY_ANGRY:
				desire = CREATURE_DESIRE_ANGER;
				break;
			case HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE:
				desire = CREATURE_DESIRE_COMPASSION;
				break;
			case HELP_TEXT_ROOM_PERSONALITY_TERRIFIED:
				desire = CREATURE_DESIRE_FEAR;
				break;
			case HELP_TEXT_ROOM_PERSONALITY_PLAYFUL:
				desire = CREATURE_DESIRE_TO_PLAY;
				break;
			}
			AddString(text, help_text, creature->mind->desires.GetTextSummarisingAttitudeToDesire(desire));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER:
		if (creature != NULL)
		{
			AddString(text, help_text, GetAlignmentText(creature->mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME:
		if (creature != NULL)
		{
			float attention = 0.0f;
			if (creature->physical->NumGameTicksAlive != 0)
			{
				attention = (float)creature->mind->AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe /
				            (float)(int)creature->physical->NumGameTicksAlive;
			}
			AddString(text, help_text, GetLevelText(HELP_TEXT_HOW_MUCH_01, attention));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE:
		if (creature != NULL)
		{
			CREATURE_DESIRES desire =
				creature->mind->AttitudeToPlayer.PerceivedPlayerDesires.GetDominantDesire(creature);
			if (desire < NUM_CREATURE_DESIRES)
			{
				AddString(text, help_text, HelpTextData::GetTextL(TEMPLE_ROOM_DOMINANT_DESIRE_TEXT));
				return;
			}
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START:
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END:
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM:
		if (creature != NULL)
		{
			CreatureAttitudeToCreature* attitude = creature->mind->AttitudesToCreatures.GetAtPosition(creature_index);
			if (attitude != NULL)
			{
				if (help_text == HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START)
				{
					AddString(text, help_text, attitude->creature->name);
				}
				else if (help_text == HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END)
				{
					AddString(text, help_text, GetAlignmentText(attitude->HowNice));
				}
				else
				{
					AddString(text, help_text, GetLevelText(HELP_TEXT_HOW_MUCH_01, attitude->HowMuchAttentionPaidToMe));
				}
			}
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_TOWNS:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_TOWN));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->mind->AttitudesToCreatures.count);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_CITADEL));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FLOCK));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS:
		if (creature != NULL)
		{
			AddInteger(text, help_text, creature->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FOREST));
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_KINDNESS:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Niceness);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_AGGRESSION:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Aggression);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_LETHARGY:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Lethargy);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_FRIENDLINESS:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Friendliness);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_COMMUNICATIVENESS:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Communicativeness);
			return;
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_EXTROVERSION:
		if (creature != NULL)
		{
			AddPercent(text, help_text, creature->mind->InnatePersonality.Extroversion);
			return;
		}
		break;
	case HELP_TEXT_ROOM_TOTAL_POPULATION:
		AddInteger(text, help_text, GGame::g_game->data.WorldPopulation);
		return;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_BELIEVE_IN_YOU:
		AddPercent(text, help_text, player.GetProportionOfWorldPopulationWhoBelieveInMe());
		return;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_THAT_ARE_MALE:
		AddPercent(text, help_text, player.GetPercentageOfMalesInTheWorld());
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_DEATHS_IN_YOUR_REGION:
		AddInteger(text, help_text, player.GetTotalDeathsInWholeWorld());
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_BIRTHS_IN_YOUR_REGION:
		AddInteger(text, help_text, player.GetTotalBirthsInWholeWorld());
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDINGS_BUILT:
		if (player.game_stats != NULL)
		{
			AddInteger(text, help_text, player.game_stats->GetTotalBuildings());
			return;
		}
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_WONDERS_BUILT:
		if (player.game_stats != NULL)
		{
			AddInteger(text, help_text, player.game_stats->GetTotalWonders());
			return;
		}
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_DISCIPLES:
		AddInteger(text, help_text, player.GetTotalNumberOfDisciples());
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDERS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_BUILDER));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_BREEDERS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_BREEDER));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_FISHERMEN:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_FISHERMAN));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_FARMERS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_FARMER));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_FORESTERS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_FORESTER));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_PROTECTORS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_PROTECTION));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_MISSIONARIES:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_MISSIONARY));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_CRAFTSMEN:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_CRAFTSMAN));
		return;
	case HELP_TEXT_ROOM_NUMBER_OF_TRADERS:
		AddInteger(text, help_text, player.GetNumberOfDisciples(VILLAGER_DISCIPLE_TRADER));
		return;
	case HELP_TEXT_PLAYERTHANKS:
		SubstituteText(text, HelpTextData::GetTextL(help_text), L"");
		AddNewLine(text);
		return;
	case HELP_TEXT_PAUSE_STATS_108:
		if (player.game_stats != NULL)
		{
			wchar_t statistic[TEMPLE_ROOM_COLOUR_BUFFER_SIZE];
			memset(statistic, 0, sizeof(statistic));
			UNICODE_sprintf(statistic, TEMPLE_ROOM_STATISTIC_FORMAT, HelpTextData::GetTextL(help_text),
			                player.game_stats->TotalNumSacrifices);
			SeeIfAnyCuttingUpOfTheTextNeedsDoing(statistic, text);
		}
		break;
	default:
		if (wcslen(HelpTextData::GetTextL(help_text)) + wcslen(text) < TEMPLE_ROOM_MAX_TEXT)
		{
			wchar_t plain[TEMPLE_ROOM_MAX_TEXT];
			wcscpy(plain, HelpTextData::GetTextL(help_text));
			SeeIfAnyCuttingUpOfTheTextNeedsDoing(plain, text);
			AddNewLine(text);
		}
		return;
	}
	AddNewLine(text);
}
