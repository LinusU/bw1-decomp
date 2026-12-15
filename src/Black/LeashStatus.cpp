#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "LeashStatus.h"

#include "ColourConstants.h" /* For White */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Player.h"          /* For class GPlayer */
#include "Creature.h"
#include "Game.h"
#include "Utils.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Audio.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature3D.h"
#include "CreatureMental.h"
#include "GestureSystem.h"
#include "Global.h"
#include "ShowNeeds.h"
#include "ShowNeedsVisuals.h"
#include "TownCentre.h"
#include "TownDesireFlags.h"
#include "WorshipTotem.h"
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

void GLeashStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

void GLeashStatus::ResolveLoad() {}

#define LEASH_TREE_LENGTH_PER_HEIGHT      6.0f
#define LEASH_TREE_MAX_LENGTH             40.0f
#define LEASH_OBJECT_DISTANCE_SCALE       1.5f
#define LEASH_OBJECT_MIN_LENGTH           180.0f
#define LEASH_OBJECT_MAX_LENGTH           360.0f
#define LEASH_HALF                        0.5f
#define LEASH_FREE_HALF_LENGTH_BASE       22.0f
#define LEASH_FREE_HALF_LENGTH_PER_HEIGHT 0.7f
#define LEASH_FREE_LENGTH_BASE            32.0f
#define LEASH_FREE_LENGTH_PER_HEIGHT      3.0f
#define LEASH_TOWN_CENTRE_DESIRE_SECONDS  120.0f

// BW1W120 inlined BW1M119 inlined
GLeashStatus::GLeashStatus()
{
	SetToZero();
}

// BW1W120 005e6940 BW1M119 01384450
void GLeashStatus::SetToZero()
{
	Activated = false;
	LeashWorks = true;
	LeashType = (LEASH_TYPE)2;
	AppliedForce = 0;
	ObjectAttachedTo = NULL;
	HalfLeashLength = 0;
	LeashLength = 0;
	InterfaceStatus = NULL;
	field_0x34 = 0;
}

// BW1W120 005e6b90 BW1M119 01070940
void GLeashStatus::Validate()
{
	if (ObjectAttachedTo != NULL && !ObjectAttachedTo->IsAvailable())
	{
		ObjectAttachedTo = NULL;
		InterfaceStatus->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
}

// BW1W120 005e7660 BW1M119 01382b40
void GLeashStatus::ResolveLoadForCreature()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && player->GetCreature() != NULL)
	{
		SetOn(player->GetCreature(), Activated);
	}
}

// BW1W120 005e7230 BW1M119 01382f70
bool32_t GLeashStatus::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Activated);
	file.WriteIt(LeashWorks);
	file.WriteIt(LeashType);
	file.WriteIt(player_number);
	file.WriteIt(AppliedForce);
	file.WritePtr((GameThing*)ObjectAttachedTo);
	file.WriteIt(HalfLeashLength);
	file.WriteIt(LeashLength);
	file.WritePtr((GameThing*)InterfaceStatus);
	file.WriteIt(field_0x34);
	return true;
}

// BW1W120 005e7430 BW1M119 01382c80
bool32_t GLeashStatus::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Activated);
	file.ReadIt(LeashWorks);
	file.ReadIt(LeashType);
	file.ReadIt(player_number);
	file.ReadIt(AppliedForce);
	file.ReadPtr((GameThing**)&ObjectAttachedTo);
	file.ReadIt(HalfLeashLength);
	file.ReadIt(LeashLength);
	file.ReadPtr((GameThing**)&InterfaceStatus);
	file.ReadIt(field_0x34);
	return true;
}

// BW1W120 005e7630 BW1M119 01382c20
GPlayer* GLeashStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(static_cast<uint32_t>(player_number));
}

// BW1W120 005e6980 BW1M119 01384380
void GLeashStatus::CalculateLeashLengthFromCreature(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		UpdateLeashLengthWhenAttachedToObject(creature, ObjectAttachedTo);
		return;
	}
	float height = creature->GetCreature3D()->GetStandingHeight();
	HalfLeashLength = LEASH_FREE_HALF_LENGTH_PER_HEIGHT * height + LEASH_FREE_HALF_LENGTH_BASE;
	LeashLength = LEASH_FREE_LENGTH_PER_HEIGHT * height + LEASH_FREE_LENGTH_BASE;
}

// BW1W120 005e69e0 BW1M119 inlined
void GLeashStatus::UpdateLeashLengthWhenAttachedToObject(Creature* creature, GameThingWithPos* object)
{
	if (creature == NULL || object == NULL)
	{
		return;
	}
	if (object->IsTree())
	{
		LeashLength = creature->GetHeight() * LEASH_TREE_LENGTH_PER_HEIGHT;
		if (LeashLength > LEASH_TREE_MAX_LENGTH)
		{
			LeashLength = LEASH_TREE_MAX_LENGTH;
		}
		HalfLeashLength = LeashLength * LEASH_HALF;
		return;
	}
	LeashLength = GUtils::GetDistanceInMetres(creature->Pos, object->Pos) * LEASH_OBJECT_DISTANCE_SCALE;
	if (LeashLength < LEASH_OBJECT_MIN_LENGTH)
	{
		LeashLength = LEASH_OBJECT_MIN_LENGTH;
	}
	else if (LeashLength > LEASH_OBJECT_MAX_LENGTH)
	{
		LeashLength = LEASH_OBJECT_MAX_LENGTH;
	}
	HalfLeashLength = LeashLength * LEASH_HALF;
}

// What the type of a leash changes in the player: the leash on the citadel heart, the mood of the creature.
// BW1W120 005e6b00 BW1M119 01383f90
void GLeashStatus::DoConsequencesOfTypeChange(LEASH_TYPE type, GPlayer* player)
{
	if (player == NULL)
	{
		return;
	}
	if (player->citadel.Get() != NULL && player->citadel->GetCitadelHeart() != NULL)
	{
		player->citadel->GetCitadelHeart()->SetLeash(type);
	}
	if (player->creature.Get() != NULL)
	{
		player->creature->UpdateMoodsFromLeash(type);
	}
	if (player == GGame::g_game->MyPlayer())
	{
		GGame::g_game->gesture_system->Reset();
	}
}

// BW1W120 005e6ae0 BW1M119 01384170
void GLeashStatus::SetType(LEASH_TYPE type, GPlayer* player)
{
	LeashType = type;
	DoConsequencesOfTypeChange(type, player);
}

// BW1W120 005e6f70 BW1M119 01383450
void GLeashStatus::SetOn(Creature* creature, bool32_t on)
{
	if (creature == NULL)
	{
		return;
	}
	if (on && creature->LeashEnabled[LEASH_TYPE_ROPE])
	{
		Activated = true;
		LH3DCreature* creature3d = creature->GetCreature3D();
		LHPoint       start_point;
		InterfaceStatus->GetInterface()->GetLeashStartPoint(&start_point, true);
		LHPoint* creature_point = &creature3d->SafeBuffer0[creature3d->HeadGrowBone].GetPos();
		InterfaceStatus->GetInterface()->LocalLeash->Init(creature_point, &start_point);
		DoConsequencesOfTypeChange(LeashType, creature->GetPlayer());
		CalculateLeashLengthFromCreature(creature);
		if (this == GGame::g_game->MyInterfaceStatus()->LeashStatus)
		{
			if (ObjectAttachedTo == NULL)
			{
				InterfaceStatus->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL,
				                                                IMM_EFFECT_DONT_CHANGE);
			}
			else
			{
				InterfaceStatus->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
			}
		}
		return;
	}

	Activated = false;
	ObjectAttachedTo = NULL;
	if (LeashType != LEASH_TYPE_ROPE)
	{
		CreatureDesires& desires = creature->mind->desires;
		if (desires.CheatDominantDesire != INVALID_CREATURE_DESIRE)
		{
			desires.UnsuppressAllDesires();
		}
		desires.CheatDominantDesire = INVALID_CREATURE_DESIRE;
	}
	creature->GetCreature3D()->LeashForce = 0.0f;
	creature->LeashControl = LEASH_CONTROL_NONE;
	creature->ConfinementRadius = 0.0f;
	for (int action = 0; action < NUM_CREATURE_ACTIONS; action++)
	{
		creature->mind->agenda.ActionUnavailableWhenConfined[action] = false;
	}
	InterfaceStatus->GetInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL);
	if (GetPlayer() == GGame::g_game->MyPlayer())
	{
		GGame::g_game->gesture_system->Reset();
	}
}

// BW1W120 005e6ea0 BW1M119 013836f0
void GLeashStatus::SetOnHand(Creature* creature)
{
	static int attach_sound_toggle = 0;

	ObjectAttachedTo = NULL;
	SetOn(creature, true);
	if (creature != NULL && creature->GetPlayer() == GGame::g_game->MyPlayer() &&
	    InterfaceStatus == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.Follow = false;
		options.AttachedObject = NULL;
		options.Positional = false;
		attach_sound_toggle = !attach_sound_toggle;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + attach_sound_toggle;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

// BW1W120 005e6bd0 BW1M119 01383840
void GLeashStatus::SetOnObject(Creature* creature, GameThingWithPos* object)
{
	static int attach_sound_toggle = 0;

	if (object != NULL || ObjectAttachedTo != NULL)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.Follow = false;
		attach_sound_toggle = !attach_sound_toggle;
		options.SampleNumber = LH_SAMPLE_G_LEASHATTACH_01 + attach_sound_toggle;
		if (creature->GetPlayer() == GGame::g_game->MyPlayer() && InterfaceStatus == GGame::g_game->MyInterfaceStatus())
		{
			options.AttachedObject = NULL;
			options.Positional = false;
		}
		else
		{
			LHPoint pos = (object != NULL ? object : ObjectAttachedTo)->GetPos().GetLHPoint();
			options.XPos = pos.x;
			options.YPos = pos.y;
			options.ZPos = pos.z;
			options.AttachedObject = creature->GetPlayer();
			options.Positional = true;
		}
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}

	ObjectAttachedTo = object;
	field_0x34 = GGame::g_game->data.GameTurn;
	SetOn(creature, true);
	UpdateLeashLengthWhenAttachedToObject(creature, object);
	creature->LearnLessonFromLeashInstruction(static_cast<Object*>(object));

	CreatureMental*  mind = creature->mind;
	TownDesireFlags* desire_flags = dynamic_cast<TownDesireFlags*>(object);
	if (desire_flags != NULL)
	{
		mind->TownDesireToHelp = desire_flags->DesireType;
		if (CreatureDesireActionEntry::GetCompassionForTownActionTable()[mind->TownDesireToHelp].Actions[0] ==
		    CREATURE_ERROR)
		{
			mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			mind->CanChooseTownDesireToHelp = true;
		}
		else
		{
			mind->CanChooseTownDesireToHelp = false;
		}
	}
	if (dynamic_cast<TownCentre*>(object) != NULL && LeashType != LEASH_TYPE_EVIL)
	{
		mind->SetCheatDominantDesire(CREATURE_DESIRE_TO_IMPRESS, LEASH_TOWN_CENTRE_DESIRE_SECONDS, false);
	}
	ShowNeedsVisuals* visuals = dynamic_cast<ShowNeedsVisuals*>(object);
	if (visuals != NULL && visuals->game_thing.Get() != NULL)
	{
		ShowNeeds* needs = dynamic_cast<ShowNeeds*>(visuals->game_thing.Get());
		if (needs != NULL && needs->thing.Get() != NULL)
		{
			WorshipTotem* totem = dynamic_cast<WorshipTotem*>(needs->thing.Get());
			if (totem != NULL && totem->Site.Get() != NULL)
			{
				mind->agenda.ForcedActionFunction = &Creature::GiveFoodToWorshippers;
				mind->agenda.ForcedActionBelief = mind->AddBeliefAboutObject(creature, visuals);
			}
		}
	}
}
