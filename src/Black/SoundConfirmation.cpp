#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "SoundConfirmation.h"
#include <math.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include "Audio.h"
#include "Game.h"
#include "Global.h"
#include "Rand.h"

#define CONFIRMATION_VOLUME            100

#define CONFIRMATION_PAN               90

#define CONFIRMATION_SLOWDOWN_INTERVAL 100

#define CONFIRMATION_SOUND_INTERVAL    20

#define CONFIRMATION_YES_FIRST_SAMPLE  1704

#define CONFIRMATION_YES_LAST_SAMPLE   1718

#define CONFIRMATION_NO_FIRST_SAMPLE   1689

#define CONFIRMATION_NO_LAST_SAMPLE    1703

#define CONFIRMATION_SLOWDOWN_SAMPLE   1686

// BW1W120 00c221cc
bool32_t CreatureInTemple = true;

static float*                Value = NULL;

static float                 Range = 0.0f;

static uint32_t              SlowdownTurn = 0;

static bool32_t              Active = false;

static uint32_t              SoundTurn = 0;

static LH_SamplePlayOptions* Options = NULL;

// The original keeps its state in this object; the source keeps it in the statics above.
// BW1W120 00d99ba0
static GConfirmation Confirmation;

static void PlaySample(uint32_t sample)
{
	Options->SampleNumber = sample;
	GGlobal::Global.audio->PlaySoundEffect(Options);
	SoundTurn = GGame::g_game->GetGameTurn();
}

static bool32_t RightMomentForSound(float amount)
{
	if (GGame::g_game->GetGameTurn() - SoundTurn <= CONFIRMATION_SOUND_INTERVAL)
		return false;
	return fabsf(amount) > GRand::LocalFloatRand(1.0f);
}

static bool32_t PlayYes(float amount)
{
	if (!RightMomentForSound(amount))
		return false;
	PlaySample(GRand::LocalRand(CONFIRMATION_YES_LAST_SAMPLE - CONFIRMATION_YES_FIRST_SAMPLE) +
	           CONFIRMATION_YES_FIRST_SAMPLE);
	return true;
}

static bool32_t PlayNo(float amount)
{
	if (!RightMomentForSound(amount))
		return false;
	PlaySample(GRand::LocalRand(CONFIRMATION_NO_LAST_SAMPLE - CONFIRMATION_NO_FIRST_SAMPLE) +
	           CONFIRMATION_NO_FIRST_SAMPLE);
	return true;
}

static bool32_t PlaySlowdown()
{
	PlaySample(CONFIRMATION_SLOWDOWN_SAMPLE);
	return true;
}

GConfirmation::GConfirmation() {}

GConfirmation::~GConfirmation() {}

// BW1W120 0071a560 BW1M119 01514920
void GConfirmation::Init()
{
	Options = new LH_SamplePlayOptions;
	Options->Volume = CONFIRMATION_VOLUME;
	Options->Pan = CONFIRMATION_PAN;
	Options->AttachedObject = NULL;
	Active = false;
	Options->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_HELP_SPRITES);
	Options->Positional = false;
	Options->Follow = false;
	SoundTurn = 0;
	Value = NULL;
	SlowdownTurn = 0;
}

// BW1W120 0071a5f0 BW1M119 015148c0
void GConfirmation::Close()
{
	delete Options;
}

// BW1W120 0071a610 BW1M119 01514860
void GConfirmation::Start(float* value, float range, int unused)
{
	Value = value;
	Range = range;
	Active = true;
	SoundTurn = 0;
	SlowdownTurn = 0;
}

// BW1W120 0071a640 BW1M119 01514820
void GConfirmation::Stop()
{
	Active = false;
}

// BW1W120 0071a650 BW1M119 0108ffe0
void GConfirmation::Process()
{
	if (!Active)
		return;
	float ratio = *Value / Range;
	if (ratio < -1.0f)
		ratio = -1.0f;
	else if (ratio > 1.0f)
		ratio = 1.0f;
	float amount = fabsf(ratio);
	if (amount == 1.0f)
	{
		if (GGame::g_game->GetGameTurn() - SlowdownTurn > CONFIRMATION_SLOWDOWN_INTERVAL)
		{
			PlaySlowdown();
			SlowdownTurn = GGame::g_game->GetGameTurn();
		}
	}
	else if (amount > 0.0f)
		PlayYes(amount);
	else if (amount < 0.0f)
		PlayNo(amount);
}
