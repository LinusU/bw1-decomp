// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/HelpSpritesGuidance.h>
#include <Black/SoundGuidance.h>

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For class LH_SamplePlayOptions */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                  /* For NEW */

#include <Black/Audio.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/Rand.h>

// BW1W120 00980188 BW1M119 01699580
extern const float DestroyBuildingGuidanceFraction = 0.4f;

// BW1W120 00d99bd8
GHelpSpritesGuidance GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LAST];

// BW1W120 0071ab10 BW1M119 0151a190
GGuidance::GGuidance() {}

extern bool32_t CreatureInTemple;

// BW1W120 00980190
static const struct
{
	int RepeatDelay;
	int field_0x4;
	int field_0x8;
} OneOffGuidanceInfos[33] = {
    {50, 1, 0},    {25, 1, 0},    {40, 1, 1},    {50, 1, 0},    {0, 0, 1},     {30, 1, 1},    {0, 1, 1},
    {0, 1, 1},     {100, 1, 1},   {1000, 2, 0},  {1500, 2, 0},  {2000, 3, 0},  {1000, 2, 0},  {1000, 3, 1},
    {2500, 3, 0},  {2500, 3, 0},  {1000, 4, 0},  {2500, 2, 0},  {3000, 3, 0},  {1000, 2, 0},  {1000, 2, 0},
    {200, 1, 1},   {1000, 2, 0},  {1000, 2, 0},  {500, 2, 0},   {5000, 2, 1},  {5000, 2, 1},  {600, 1, 0},
    {10000, 2, 0}, {10000, 2, 0}, {1000, 3, 1},  {0, 0, 1},     {0, 0, 1},
};

// BW1W120 0071ac70 BW1M119 01519d90
void GGuidance::Init(GInterfaceStatus& status)
{
	PlayOptions = NEW(252) LH_SamplePlayOptions();
	PlayOptions->Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	PlayOptions->Positional = false;
	PlayOptions->Follow = false;
	PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	for (int i = 0; i < 33; i++)
	{
		int turn = GGame::g_game->GetGameTurn() - GRand::LocalRand(OneOffGuidanceInfos[i].RepeatDelay);
		if (turn > 0)
		{
			turn = GGame::g_game->GetGameTurn() - GRand::LocalRand(OneOffGuidanceInfos[i].RepeatDelay);
		}
		else
		{
			turn = 0;
		}
		field_0xc[i] = turn;
	}
	lastThings.RemoveAll();
	field_0x98 = 0;
	field_0x9c = 0;
	field_0xa0 = 0;
	HeartBeatSFXFrequencyPerSecond = 0;
	field_0xb4 = 0;
	NonInterpedHeartBeatPulseValue = 0;
	PreviousHeartBeatPulseValue = 0;
	field_0xc4 = 0;
	field_0xc8 = 0;
	field_0xbc = 0;
	field_0xc0 = 0;
	field_0xa8 = 30.0f;
	InterfaceStatus = &status;
	memset(field_0xd0, 0, sizeof(field_0xd0));
	CreatureInTemple = true;
}
