#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "PlayerComputer.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Game.h"
#include "Spell.h"
#include "Utils.h"
#include "WorshipSpellIcon.h"
#include <windows.h> /* For min */

#define COMPUTER_PLAYER_SPELL_MAX_TURNS_TO_CREATE 2000.0f

// BW1W120 00665b90 BW1M119 014c8de0
bool32_t GComputerSpellCast::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WritePtr(field_0x14);
	file.WriteSafe(field_0x18);
	return true;
}

// BW1W120 00665c00 BW1M119 014c8cf0
bool32_t GComputerSpellCast::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadPtr(&field_0x14);
	file.ReadSafe(field_0x18);
	return true;
}

// BW1W120 00665c70 BW1M119 null
void GComputerPlayer::RemoveFinishedSpellCasts()
{
	LHLinkedNode<GComputerSpellCast*>* node = SpellCasts.GetStart();
	while (node != NULL)
	{
		GComputerSpellCast*                cast = node->payload;
		LHLinkedNode<GComputerSpellCast*>* next = node->next.Get();
		if ((cast->field_0x14->Flags & GAME_THING_FLAG_UNAVAILABLE) == GAME_THING_FLAG_UNAVAILABLE)
		{
			SpellCasts.Remove(cast);
			delete cast;
		}
		node = next;
	}
}

// BW1W120 00666820 BW1M119 014c7870
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type, const MapCoords& pos)
{
	WorshipSpellIcon* icon = NULL;
	float             desire = FindSpellIconAndReturnDesireToCast(type, pos, &icon);
	if (icon != NULL)
	{
		node.RelevantObject = icon;
	}
	return desire;
}

// BW1W120 00666850 BW1M119 014c7700
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(BestSpellToCastFunction best_spell, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	WorshipSpellIcon* bestIcon = NULL;
	float             bestDesire = 0.0f;
	for (int type = MAGIC_TYPE_NONE + 1; type < MAGIC_TYPE_LAST; type++)
	{
		float amount = (this->*best_spell)((MAGIC_TYPE)type, pos);
		if (amount != 0.0f)
		{
			WorshipSpellIcon* found = NULL;
			float             desire = FindSpellIconAndReturnDesireToCast((MAGIC_TYPE)type, pos, &found) * amount;
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestIcon = found;
			}
		}
	}
	*icon = bestIcon;
	return bestDesire;
}

// BW1W120 006668f0 BW1M119 014c7550
float GComputerPlayer::FindSpellIconAndReturnDesireToCast(MAGIC_TYPE type, const MapCoords& pos,
                                                          WorshipSpellIcon** icon)
{
	if (!GetPlayer()->IsMagicTypeEnabled(type))
	{
		return 0.0f;
	}
	WorshipSpellIcon* found;
	float             charge = min(GetSpellAvailableTimeDesireAndIcon(type, &found), 1.0f);
	if (found == NULL)
	{
		return 0.0f;
	}
	float turns = found->GetNumGameTurnsToCreate();
	if (turns < 0.0f)
	{
		return 0.0f;
	}
	float       modifier = GUtils::GetDistanceModifier(turns, COMPUTER_PLAYER_SPELL_MAX_TURNS_TO_CREATE);
	float       effectiveness = 1.0f;
	const void* position = &pos;
	if (position != NULL)
	{
		effectiveness = CastEffectivenessAtPos(pos, type);
	}
	*icon = found;
	return min(effectiveness * modifier * charge, 1.0f);
}

bool GComputerPlayer::IsSpellAtPos(const MapCoords& pos, MAGIC_TYPE type, float amount)
{
	for (LHLinkedNode<GComputerSpellCast*>* node = SpellCasts.GetStart(); node != NULL; node = node->next.Get())
	{
		Spell* spell = static_cast<Spell*>(node->payload->field_0x14);
		if (labs(spell->SpellCastPos.WholeX() - pos.WholeX()) < 0x2000 &&
		    labs(spell->SpellCastPos.WholeZ() - pos.WholeZ()) < 0x2000 && spell->magic_type == type &&
		    (spell->GetRadius() >= amount || amount == 0.0f))
		{
			return true;
		}
	}
	return false;
}

GComputerSpellCast::GComputerSpellCast(Spell* spell)
{
	field_0x14 = spell;
	field_0x18 = GGame::g_game->data.GameTurn;
}

void GComputerPlayer::AddSpellCast(Spell* spell)
{
	GComputerSpellCast* cast = NEW(92) GComputerSpellCast(spell);
	if (cast != NULL)
	{
		SpellCasts.Add(cast);
	}
}

bool GComputerPlayer::CastSpellFromGestureOrIcon(WorshipSpellIcon* icon)
{
	MAGIC_TYPE type = icon->GetMagicType();
	if (GUtils::GetDistanceInMetres(GetHandPos(), icon->Pos) < 200.0f)
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(119) PlayerSubActionArgument(icon)));
	}
	else
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_GESTURE,
		                          PlayerSubActionArgument::CreateList(NEW(124) PlayerSubActionArgument((int)type),
		                                                              NEW(125) PlayerSubActionArgument(0)));
	}
	ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_WORSHIPPERS_CHANT_FOR_SPELL,
	                          PlayerSubActionArgument::CreateList(NEW(129) PlayerSubActionArgument((int)type),
	                                                              NEW(130) PlayerSubActionArgument(icon)));
	return true;
}

bool GComputerPlayer::CastSpell(Object* object, WorshipSpellIcon* icon, float amount)
{
	MapCoords  edge = object->GetNearestEdgeToPos(GetHandPos());
	MAGIC_TYPE type = icon->GetMagicType();
	switch (type)
	{
	case MAGIC_TYPE_FIREBALL:
	case MAGIC_TYPE_FIREBALL_PU_ONE:
	case MAGIC_TYPE_FIREBALL_PU_TWO:
	case MAGIC_TYPE_LIGHTNING_BOLT:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO: {
		MapCoords approach = object->GetNearestEdgeToPos(GetHandPos());
		MapCoords nearest(0.0f, 0.0f, 0.0f);
		if (!GetPlayer()->FindNearestPosInsideInfluence(approach, nearest))
		{
			return true;
		}
		approach.GetDistance(nearest);
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(171) PlayerSubActionArgument(nearest.GetLHPoint())));
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_STOP_WHEN_OUT_OF_INFLUENCE,
			PlayerSubActionArgument::CreateList(NEW(174) PlayerSubActionArgument(approach.GetLHPoint())));
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_CAST_SPELL_TOWARD_POS,
			PlayerSubActionArgument::CreateList(NEW(177) PlayerSubActionArgument(approach.GetLHPoint()),
		                                        NEW(178) PlayerSubActionArgument((int)type),
		                                        NEW(179) PlayerSubActionArgument(icon)));
		break;
	}
	case MAGIC_TYPE_EXPLOSION_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_TWO:
	case MAGIC_TYPE_HEAL:
	case MAGIC_TYPE_HEAL_PU_ONE:
	case MAGIC_TYPE_TELEPORT:
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_FOOD:
	case MAGIC_TYPE_FOOD_PU_ONE:
	case MAGIC_TYPE_WOOD:
	case MAGIC_TYPE_WATER:
	case MAGIC_TYPE_WATER_PU_ONE:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(199) PlayerSubActionArgument(object),
		                                                              NEW(200) PlayerSubActionArgument((int)type),
		                                                              NEW(200) PlayerSubActionArgument(icon)));
		break;
	case MAGIC_TYPE_STORM_WIND_RAIN:
	case MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING:
	case MAGIC_TYPE_TORNADO:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(209) PlayerSubActionArgument(object->Pos.GetLHPoint())));
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
			PlayerSubActionArgument::CreateList(
				NEW(212) PlayerSubActionArgument(object->Pos.GetLHPoint()), NEW(213) PlayerSubActionArgument((int)type),
				NEW(214) PlayerSubActionArgument(amount), NEW(215) PlayerSubActionArgument(icon)));
		break;
	case MAGIC_TYPE_CREATURE_SPELL_FREEZE:
	case MAGIC_TYPE_CREATURE_SPELL_SMALL:
	case MAGIC_TYPE_CREATURE_SPELL_BIG:
	case MAGIC_TYPE_CREATURE_SPELL_WEAK:
	case MAGIC_TYPE_CREATURE_SPELL_STRONG:
	case MAGIC_TYPE_CREATURE_SPELL_FAT:
	case MAGIC_TYPE_CREATURE_SPELL_THIN:
	case MAGIC_TYPE_CREATURE_SPELL_INVISIBLE:
	case MAGIC_TYPE_CREATURE_SPELL_COMPASSION:
	case MAGIC_TYPE_CREATURE_SPELL_ANGRY:
	case MAGIC_TYPE_CREATURE_SPELL_HUNGRY:
	case MAGIC_TYPE_CREATURE_SPELL_FRIGHTENE:
	case MAGIC_TYPE_CREATURE_SPELL_TIRED:
	case MAGIC_TYPE_CREATURE_SPELL_ILL:
	case MAGIC_TYPE_CREATURE_SPELL_THIRSTY:
	case MAGIC_TYPE_CREATURE_SPELL_ITCHY:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(239) PlayerSubActionArgument(object),
		                                                              NEW(240) PlayerSubActionArgument((int)type),
		                                                              NEW(240) PlayerSubActionArgument(icon)));
		break;
	}
	return true;
}

bool GComputerPlayer::CastSpell(const MapCoords& pos, WorshipSpellIcon* icon, float amount)
{
	MAGIC_TYPE type = icon->GetMagicType();
	float      angle = pos.GetAngle(GetHandPos());
	MapCoords  target = pos + GUtils::GetPosFromAngle(angle, amount);
	switch (type)
	{
	case MAGIC_TYPE_FIREBALL:
	case MAGIC_TYPE_FIREBALL_PU_ONE:
	case MAGIC_TYPE_FIREBALL_PU_TWO:
	case MAGIC_TYPE_LIGHTNING_BOLT:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO: {
		MapCoords nearest(0.0f, 0.0f, 0.0f);
		if (!GetPlayer()->FindNearestPosInsideInfluence(target, nearest))
		{
			return true;
		}
		target.GetDistance(nearest);
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(274) PlayerSubActionArgument(nearest.GetLHPoint())));
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_STOP_WHEN_OUT_OF_INFLUENCE,
			PlayerSubActionArgument::CreateList(NEW(277) PlayerSubActionArgument(target.GetLHPoint())));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_TOWARD_POS,
		                          PlayerSubActionArgument::CreateList(NEW(280)
		                                                                  PlayerSubActionArgument(target.GetLHPoint()),
		                                                              NEW(281) PlayerSubActionArgument((int)type),
		                                                              NEW(282) PlayerSubActionArgument(icon)));
		break;
	}
	case MAGIC_TYPE_EXPLOSION_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_TWO:
	case MAGIC_TYPE_HEAL:
	case MAGIC_TYPE_HEAL_PU_ONE:
	case MAGIC_TYPE_TELEPORT:
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_FOOD:
	case MAGIC_TYPE_FOOD_PU_ONE:
	case MAGIC_TYPE_WOOD:
	case MAGIC_TYPE_WATER:
	case MAGIC_TYPE_WATER_PU_ONE:
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SPELL_AT_POS,
		                          PlayerSubActionArgument::CreateList(NEW(301)
		                                                                  PlayerSubActionArgument(target.GetLHPoint()),
		                                                              NEW(302) PlayerSubActionArgument((int)type),
		                                                              NEW(303) PlayerSubActionArgument(icon)));
	case MAGIC_TYPE_STORM_WIND_RAIN:
	case MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING:
	case MAGIC_TYPE_TORNADO:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
	case MAGIC_TYPE_FLOCK_FLYING:
	case MAGIC_TYPE_FLOCK_GROUND:
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(315) PlayerSubActionArgument(pos.GetLHPoint())));
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
			PlayerSubActionArgument::CreateList(
				NEW(318) PlayerSubActionArgument(pos.GetLHPoint()), NEW(319) PlayerSubActionArgument((int)type),
				NEW(320) PlayerSubActionArgument(amount), NEW(321) PlayerSubActionArgument(icon)));
		break;
	}
	return true;
}

bool32_t GComputerPlayer::CastSpellOnObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	ValidateObject(icon != NULL, "No icon");
	ValidateObject(object != NULL, "No object to cast on");
	if (icon == NULL || object == NULL)
	{
		return 0;
	}
	AddLookAndLearn(&node, object, object->life, 1, 500);
	icon->GetMagicType();
	float     angle = object->GetYAngle();
	MapCoords unused = object->Pos + GUtils::GetPosFromAngle(angle, (float)(object->GetRadius() * 1.5));
	CastSpellFromGestureOrIcon(icon);
	CastSpell(object, icon, 0.0f);
	ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
	                          PlayerSubActionArgument::CreateList(NEW(32) PlayerSubActionArgument(8.0f)));
	ActionState->AddSubAction(PLAYER_SUB_ACTION_CLOSE_DOWN_CURRENT_SPELL, PlayerSubActionArgument::NullList());
	return 1;
}
