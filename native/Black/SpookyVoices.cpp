// Native, non-matching implementations of the parts of GSpookyVoices (the easter egg that speaks the
// player's name through the help spirits) that upstream has not decompiled yet.
#include <Black/SpookyVoices.h>

#include <time.h>

#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

#include <Black/Audio.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/HelpText.h>
#include <Black/HelpTextSamples.h>
#include <Black/InterfaceStatus.h>
#include <Black/LHNetBase.h>
#include <Black/PlayerProfile.h>
#include <Black/Rand.h>
#include <Black/SoundGuidance.h>

#define SPOOKY_FIRST_TEXT         4586
#define SPOOKY_TEXT_COUNT         100
#define SPOOKY_MAX_NAME_LENGTH    0x200
#define SPOOKY_REGISTRY_KEY       "Software\\Microsoft\\MS Setup (ACME)\\User Info"
#define SPOOKY_REGISTRY_VALUE     "DefName"
#define SPOOKY_VOLUME_JITTER_BASE 0.8f
#define SPOOKY_PITCH_JITTER_BASE  0.65f
#define SPOOKY_PITCH_SCALE        100.0f
#define SPOOKY_MAX_PAN            180
#define SPOOKY_PLAY_INTERVAL      100
#define SPOOKY_CHANCE_SCALE       1000.0f
#define SPOOKY_FIRST_QUIET_LAND   1
#define SPOOKY_LAST_QUIET_LAND    2

static GSpookyVoices SpookyVoices;

// BW1W120 0072e2a0 BW1M119 01150d90
void GSpookyVoices::Init()
{
	SpookyVoices.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
	SpookyVoices.Options = new LH_SamplePlayOptions;
	SpookyVoices.Options->Bank = SpookyVoices.Bank;
	SpookyVoices.Sample = SpookyVoices.GetName();
	SpookyVoices.TimesPlayed = 0;
	SpookyVoices.Countdown = SPOOKY_PLAY_INTERVAL;
}

// BW1W120 0072e280 BW1M119 01150e40
void GSpookyVoices::Close()
{
	delete SpookyVoices.Options;
}

// BW1W120 0072e870 BW1M119 01150520
void GSpookyVoices::GetPlayerName()
{
	SpookyVoices.Sample = SpookyVoices.GetName();
}

// BW1W120 0072e740 BW1M119 01150680
uint32_t GSpookyVoices::GetName()
{
	uint32_t sample = 0;
	if (TrySoundex(PlayerProfile::Profile.LoginName, sample))
		return sample;
	if (TrySoundex(LHNetBase::Instance.User->Name, sample))
		return sample;
	char          name[SPOOKY_MAX_NAME_LENGTH];
	unsigned long size = SPOOKY_MAX_NAME_LENGTH;
	if (RegistryRetrieveString(SPOOKY_REGISTRY_KEY, SPOOKY_REGISTRY_VALUE, name, &size) == LH_OK)
		TrySoundex(CHAR2WCHAR(name), sample);
	return sample;
}

// BW1W120 0072e7e0 BW1M119 01150590
bool32_t GSpookyVoices::TrySoundex(wchar_t* name, uint32_t& sample)
{
	if (name == NULL || *name == L'\0')
		return false;
	for (int i = 0; i < SPOOKY_TEXT_COUNT; i++)
	{
		uint32_t text = SPOOKY_FIRST_TEXT + i;
		if (SoundexOverlap((wchar_t*)HelpTextData::GetTextL(text), name))
		{
			sample = HelpTextSamples[text].Sample;
			return true;
		}
	}
	return false;
}

// BW1W120 0072e3b0 BW1M119 01150cb0
bool32_t GSpookyVoices::RightTime()
{
	time_t     now;
	struct tm* local;
	time(&now);
	local = localtime(&now);
	int hour = local->tm_hour;
	if (hour >= 23 || hour <= 5)
		return true;
	if (hour >= 20 && local->tm_min >= 45 && hour < 21)
		return true;
	return false;
}

// BW1W120 0072e3f0 BW1M119 01150b30
void GSpookyVoices::Play()
{
	float pitch = GRand::LocalFloatRand(SPOOKY_PITCH_JITTER_BASE);
	pitch = 1.0f + pitch * pitch * pitch;
	if (GRand::LocalRand(2) == 0)
		pitch = 1.0f / pitch;
	uint32_t pan = GRand::LocalRand(SPOOKY_MAX_PAN);
	float    volume = GRand::LocalFloatRand(SPOOKY_VOLUME_JITTER_BASE);
	volume = 1.0f + volume * volume * volume;
	if (GRand::LocalRand(2) == 0)
		volume = 1.0f / volume;
	Options->SampleNumber = Sample;
	Options->Pitch = (uint32_t)(pitch * SPOOKY_PITCH_SCALE);
	Options->Volume = (uint32_t)(Options->Volume * volume);
	Options->Pan = pan;
	Options->Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(Options);
	TimesPlayed = 0;
}

// BW1W120 0072e310 BW1M119 010913c0
void GSpookyVoices::Process()
{
	if (GGame::g_game->LandNumber == SPOOKY_FIRST_QUIET_LAND || GGame::g_game->LandNumber == SPOOKY_LAST_QUIET_LAND)
		return;
	if (SpookyVoices.Sample == 0)
		return;
	int countdown = SpookyVoices.Countdown;
	if (countdown == 0)
	{
		countdown = SPOOKY_PLAY_INTERVAL;
		if (SpookyVoices.RightTime())
		{
			float    chance = GRand::LocalFloatRand(1.0f);
			uint32_t threshold = (uint32_t)((1.0f - chance * chance * chance) * SPOOKY_CHANCE_SCALE);
			if (threshold < SpookyVoices.TimesPlayed)
				SpookyVoices.Play();
			else
				GGame::g_game->MyInterfaceStatus()->guidance->HelpSpritesSayOneOffGuidanceIfNecessary(
				    GGuidance::ONE_OFF_GUIDANCE_TYPE_SPOOKY_VOICE);
			SpookyVoices.TimesPlayed++;
		}
	}
	SpookyVoices.Countdown = countdown - 1;
}
