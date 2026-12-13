// Native, non-matching implementations of GVirtualInfluence functions that upstream has not decompiled yet.
#include <string.h>

#include <Black/Citadel.h>
#include <Black/ControlHand.h>
#include <Black/GJUtils.h>
#include <Black/Global.h>
#include <Black/PSysGlobal.h>
#include <Black/Audio.h>
#include <Black/CitadelInfo.h>
#include <Black/Game.h>
#include <Black/Influence.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/Player.h>
#include <Black/Utils.h>
#include <Black/VirtualInfluence.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

// Each turn spent inside the player's influence raises the strength by this much.
static const float STRENGTH_GAIN = 0.1f;
static const float MAX_STRENGTH = 1.0f;
// Below this strength the influence is dropped altogether.
static const float MIN_STRENGTH = 0.1f;
static const float MAX_DISTANCE_PER_INFLUENCE_POWER = 0.2f;
static const float MAX_TIME_PER_INFLUENCE_POWER = 0.2f;
static const float INITIAL_FIELD_0X34 = 10.0f;
// The sound's strength is played as a pitch, in percent.
static const float SOUND_PITCH_PERCENT = 100.0f;

// BW1W120 0076cca0 BW1M119 011628d0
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

// BW1W120 0076d230 BW1M119 01067490
float GVirtualInfluence::GetRadius()
{
	return GCitadelInfo::GetInfo()->VirtualInfluenceRadius;
}

// BW1W120 0076d240 BW1M119 010698c0
float GVirtualInfluence::GetMaximumDistance()
{
	return InterfaceStatus->GetPlayer()->InfluencePower * MAX_DISTANCE_PER_INFLUENCE_POWER +
	       GCitadelInfo::GetInfo()->VirtualInfluenceMaxDistance;
}

// BW1W120 0076d260 BW1M119 010699f0
float GVirtualInfluence::GetMaximumTime()
{
	return InterfaceStatus->GetPlayer()->InfluencePower * MAX_TIME_PER_INFLUENCE_POWER +
	       GCitadelInfo::GetInfo()->VirtualInfluenceMaxTime;
}

// BW1W120 0076d2a0 BW1M119 01064750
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

// BW1W120 0076cd40 BW1M119 01052220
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

// BW1W120 0076d310 BW1M119 inlined
float GVirtualInfluence::GetClampedStrength()
{
	return min(Strength, 1.0f);
}

// BW1W120 0076d420 BW1M119 inlined
float GVirtualInfluence::GetEffectiveRadius()
{
	return GetClampedStrength() * field_0x34;
}

// BW1W120 0076d330 BW1M119 0104cf50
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

// Shows the player how far the hand is from the influence it last had, while the hand is outside any.
// BW1W120 0076d000 BW1M119 010761e0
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

// BW1W120 0076ced0 BW1M119 01162690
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

// BW1W120 0076cf60 BW1M119 inlined
void GVirtualInfluence::StopSound()
{
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                              (uint32_t)(uintptr_t)InterfaceStatus->GetPlayer(),
	                                              AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundPlaying = false;
}

// BW1W120 0076cf90 BW1M119 01162590
void GVirtualInfluence::SetSoundFraction(float fraction)
{
	if (!GGlobal::Global.audio->IsSamplePlaying((unsigned long)(uintptr_t)InterfaceStatus->GetPlayer(),
	                                            LH_SAMPLE_G_VIRTUALINFLUENCE_04, AUDIO_SFX_BANK_TYPE_IN_GAME))
	{
		StartSound(fraction);
	}
	GGlobal::Global.audio->SampleSetPitch(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME),
	                                      (unsigned long)(uintptr_t)InterfaceStatus->GetPlayer(),
	                                      LH_SAMPLE_G_VIRTUALINFLUENCE_04,
	                                      (unsigned long)(fraction * SOUND_PITCH_PERCENT));
}
