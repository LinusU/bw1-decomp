#include "GameTimeConstants.h"
#include "VirtualInfluence.h"
#include "Audio.h"
#include "Citadel.h"
#include "CitadelInfo.h"
#include "ControlHand.h"
#include "GJUtils.h"
#include "Game.h"
#include "Global.h"
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "PSysGlobal.h"
#include "Player.h"
#include "Utils.h"
#include "WorshipSite.h"

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For struct LH_SamplePlayOptions */

static const float STRENGTH_GAIN = 0.1f;
static const float MAX_STRENGTH = 1.0f;
static const float MIN_STRENGTH = 0.1f;
static const float MAX_DISTANCE_PER_INFLUENCE_POWER = 0.2f;
static const float MAX_TIME_PER_INFLUENCE_POWER = 0.2f;
static const float INITIAL_FIELD_0X34 = 10.0f;
static const float SOUND_PITCH_PERCENT = 100.0f;

GVirtualInfluence::~GVirtualInfluence() {}

GVirtualInfluence::GVirtualInfluence(GInterfaceStatus* status)
{
	LastInfluenceTurn = 0;
	ManaPathStart.Clear();
	field_0x54 = 0.0f;
	ChantsFactor = 0.0f;
	field_0x5c = 0.0f;
	InterfaceStatus = status;
	field_0x34 = INITIAL_FIELD_0X34;
	Disabled = false;
	Strength = 1.0f;
	SoundStrength = 1.0f;
	SoundPlaying = false;
}

void GVirtualInfluence::Process()
{
	if (Disabled)
	{
		return;
	}
	CurrentPos = InterfaceStatus->Pos;
	StatusPos = InterfaceStatus->Pos;
	if (Influence::IsInAntiInfluence(CurrentPos, InterfaceStatus->GetPlayer()))
	{
		Strength = 0.0f;
		return;
	}
	if (Influence::IsInPlayerRawInfluence(CurrentPos, InterfaceStatus->GetPlayer()))
	{
		InfluencePos = CurrentPos;
		ManaPathStart.Clear();
		LastInfluenceTurn = GGame::g_game->GetGameTurn();
		Strength = min(Strength + STRENGTH_GAIN, MAX_STRENGTH);
		return;
	}

	float distance = InfluencePos.GetDistance(CurrentPos);
	float turns_since_influence = (float)(GGame::g_game->GetGameTurn() - LastInfluenceTurn);
	ChantsFactor = 1.0f / (TakeChants() / GetRadius() + 1.0f);
	float distance_modifier = GUtils::GetDistanceModifier(distance, GetMaximumDistance());
	float time_modifier = GUtils::GetDistanceModifier(ChantsFactor * turns_since_influence, GetMaximumTime());
	Strength -= 1.0f - distance_modifier * time_modifier;
	if (Strength < MIN_STRENGTH)
	{
		Strength = 0.0f;
	}
}

void GVirtualInfluence::StartSound(float strength)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = LH_SAMPLE_G_VIRTUALINFLUENCE_04;
	options.AttachedObject = (Base*)InterfaceStatus->GetPlayer();
	options.Positional = false;
	options.Follow = false;
	options.Pitch = (uint32_t)(strength * SOUND_PITCH_PERCENT);
	options.PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	SoundPlaying = true;
}

void GVirtualInfluence::StopSound()
{
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                              (uint32_t)InterfaceStatus->GetPlayer(), AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundPlaying = false;
}

void GVirtualInfluence::SetSoundFraction(float fraction)
{
	if (!GGlobal::Global.audio->IsSamplePlaying((unsigned long)InterfaceStatus->GetPlayer(),
	                                            LH_SAMPLE_G_VIRTUALINFLUENCE_04, AUDIO_SFX_BANK_TYPE_IN_GAME))
	{
		StartSound(fraction);
	}
	GGlobal::Global.audio->SampleSetPitch(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME),
	                                      (unsigned long)InterfaceStatus->GetPlayer(), LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                      (unsigned long)(fraction * SOUND_PITCH_PERCENT));
}

void GVirtualInfluence::Draw()
{
	if (InterfaceStatus != GGame::g_game->MyInterface()->status)
	{
		return;
	}
	CHand*    hand = InterfaceStatus->GetInterface()->hand.Get();
	MapCoords hand_coords(hand->position.x, hand->position.z);
	GPlayer*  player = InterfaceStatus->GetPlayer();
	bool      visible =
		Strength != 0.0f && InfluencePos.x != 0 && !Disabled && !Influence::IsInAntiInfluence(InfluencePos, player) &&
		Influence::IsInPlayerRawInfluence(InfluencePos, player) && !Influence::IsInAntiInfluence(hand_coords, player) &&
		!Influence::IsInPlayerRawInfluence(hand_coords, player);
	if (!visible)
	{
		if (SoundPlaying)
		{
			StopSound();
		}
		return;
	}
	float strength = min(Strength, 1.0f);
	if (!SoundPlaying)
	{
		SoundStrength = Strength;
		StartSound(Strength);
	}
	if (ManaPathStart.x == 0)
	{
		GJUtils::Linterp(hand_coords, InfluencePos, 0.5f, &ManaPathStart);
	}
	PSysGlobal sprites;
	sprites.AddManaPathSprite(ManaPathStart, hand_coords, player->GetPlayer3DColor(), strength);
	SetSoundFraction(max(Strength, SoundStrength));
}

float GVirtualInfluence::GetRadius()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceRadius;
}

float GVirtualInfluence::GetMaximumDistance()
{
	return InterfaceStatus->GetPlayer()->InfluencePower * MAX_DISTANCE_PER_INFLUENCE_POWER +
	       GCitadelInfo::GetInfo()->VirtualInfluenceMaxDistance;
}

float GVirtualInfluence::GetMaximumTime()
{
	return InterfaceStatus->GetPlayer()->InfluencePower * MAX_TIME_PER_INFLUENCE_POWER +
	       GCitadelInfo::GetInfo()->VirtualInfluenceMaxTime;
}

float GVirtualInfluence::TakeChants()
{
	float    total = 0.0f;
	Citadel* citadel = InterfaceStatus->GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int site = 0; site < MAX_WORSHIP_SITES; site++)
		{
			WorshipSite* worship_site = citadel->WorshipSites[site];
			if (worship_site != NULL)
			{
				float chants = worship_site->GetChantsAvailableForVirtualInfluence();
				worship_site->UseChants(chants);
				total += chants;
			}
		}
	}
	return total;
}

float GVirtualInfluence::GetClampedStrength()
{
	return min(Strength, 1.0f);
}

float GVirtualInfluence::GetInterfaceStatusInfluence(const MapCoords& coords, INFL_CALC_TYPE type)
{
	if (Influence::IsInAntiInfluence(coords, InterfaceStatus->GetPlayer()))
	{
		return 0.0f;
	}
	MapCoords hand_pos = InterfaceStatus->Pos;
	MapCoords query_pos = coords;
	bool      include_hand =
		type == INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND || (type == INFL_CALC_TYPE_DEFAULT && !GGame::g_game->InGameTurn);
	if (include_hand && InterfaceStatus == GGame::g_game->MyInterfaceStatus())
	{
		query_pos += hand_pos - InterfaceStatus->GetInterface()->Collide.pos;
	}
	if (GetEffectiveRadius() > hand_pos.GetDistance(query_pos))
	{
		return GetClampedStrength();
	}
	return 0.0f;
}

float GVirtualInfluence::GetEffectiveRadius()
{
	return GetClampedStrength() * field_0x34;
}
