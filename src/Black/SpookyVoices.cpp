#include "SpookyVoices.h"

#include <ctype.h>
#include <time.h>

#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

#include "Audio.h"
#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "Global.h"
#include "HelpText.h"
#include "HelpTextSamples.h"
#include "InterfaceStatus.h"
#include "LHNetBase.h"
#include "PlayerProfile.h"
#include "Rand.h"
#include "SoundGuidance.h"
#include "SpookyVoiceInfo.h"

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

GSpookyVoiceInfo GSpookyVoiceInfo::Infos[NUM_SPOOKY_NAMES];

GBaseInfo* GSpookyVoiceInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = NUM_SPOOKY_NAMES;
	return Infos;
}

GSpookyVoices::~GSpookyVoices() {}

int GSpookyVoices::SoundExCode(wchar_t* text)
{
	if (!isalpha(*text))
	{
		return SOUNDEX_CODE_NONE;
	}
	switch (*text | SOUNDEX_CHARACTER_MASK)
	{
	case L'b':
	case L'f':
	case L'p':
	case L'v':
		return SOUNDEX_CODE_BFPV;
	case L'c':
	case L'g':
	case L'j':
	case L'k':
	case L'q':
	case L's':
	case L'x':
	case L'z':
		return SOUNDEX_CODE_CGJKQSXZ;
	case L'd':
	case L't':
		return SOUNDEX_CODE_DT;
	case L'l':
		return SOUNDEX_CODE_L;
	case L'm':
	case L'n':
		return SOUNDEX_CODE_MN;
	case L'r':
		return SOUNDEX_CODE_R;
	case L'a':
	case L'e':
	case L'i':
	case L'o':
	case L'u':
		return SOUNDEX_CODE_NONE;
	}
	return *text;
}

int GSpookyVoices::GetNextSoundexCode(wchar_t*& text)
{
	int code;
	do
	{
		if (*text == L'\0')
		{
			return SOUNDEX_CODE_NONE;
		}
		if (*text == L' ')
		{
			return SOUNDEX_CODE_NONE;
		}
		code = SoundExCode(text++);
	} while (code == SOUNDEX_CODE_NONE);
	while (SoundExCode(text) == code)
	{
		code++;
	}
	return code;
}

bool GSpookyVoices::PerformSoundexComparison(wchar_t* first, wchar_t* second)
{
	if (*first != *second)
	{
		return false;
	}
	if (*first == L'\0')
	{
		return false;
	}
	first++;
	second++;
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	if (GetNextSoundexCode(first) != GetNextSoundexCode(second))
	{
		return false;
	}
	return true;
}

bool GSpookyVoices::SoundexOverlap(wchar_t* name, wchar_t* words)
{
	while (*words != L'\0')
	{
		if (PerformSoundexComparison(name, words))
		{
			return true;
		}
		while (*words != L'\0' && *words != L' ')
		{
			words++;
		}
		if (*words != L'\0')
		{
			words++;
		}
	}
	return false;
}

GSpookyVoiceInfo::~GSpookyVoiceInfo() {}

void GSpookyVoices::Close()
{
	delete SpookyVoices.Options;
}

void GSpookyVoices::Init()
{
	SpookyVoices.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
	SpookyVoices.Options = new LH_SamplePlayOptions;
	SpookyVoices.Options->Bank = SpookyVoices.Bank;
	SpookyVoices.Sample = SpookyVoices.GetName();
	SpookyVoices.TimesPlayed = 0;
	SpookyVoices.Countdown = SPOOKY_PLAY_INTERVAL;
}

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

void GSpookyVoices::GetPlayerName()
{
	SpookyVoices.Sample = SpookyVoices.GetName();
}
