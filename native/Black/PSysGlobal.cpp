// The particle engine's global switches, which upstream has no definitions for yet.
#include <Black/PSysGlobal.h>

#include <Black/Game.h>
#include <Black/Script.h>
#include <Black/PSysInterface.h>
#include <Black/PSysUtilityPSys.h>
#include <Black/SpellPointInf.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>

// The intro movie, which the script can play as a sequence.
#define INTRO_VIDEO_PATH "data\\intro.bik"

// The intro movie fades out between these two points, given as multiples of its length.
#define INTRO_VIDEO_FADE_START_LENGTHS 58
#define INTRO_VIDEO_FADE_END_LENGTHS   60

// The screen is faded back to normal at once when a sequence starts.
#define SEQUENCE_SCREEN_FADE_TIME 0

// BW1W120 00c02978
long PSysGlobal::CitadelHeartBeamMesh = 530;
// BW1W120 00c0297c
long PSysGlobal::TownCentreBeamMesh = 530;
// BW1W120 00c0299c
bool32_t PSysGlobal::DrawParticles = true;
// BW1W120 00c029a0
bool32_t PSysGlobal::DrawSprites = true;
// BW1W120 00c029a4
bool32_t PSysGlobal::DrawObjects = true;
// BW1W120 00c029a8
bool32_t PSysGlobal::RotateSprites = true;
// BW1W120 00c029ac
bool32_t PSysGlobal::DrawManagers = true;
// BW1W120 00c029b0
bool32_t PSysGlobal::DrawChainTriangles = true;
// BW1W120 00c029b4
bool32_t PSysGlobal::DrawChains = true;
// BW1W120 00c029b8
bool32_t PSysGlobal::AnimateUVs = true;
// BW1W120 00c029bc
bool32_t PSysGlobal::ZSortObjects = true;
// BW1W120 00c029c0
bool32_t PSysGlobal::LightMeshesWithSun = true;
// BW1W120 00c029c4
bool32_t PSysGlobal::FaceCameraVolBlendMeshes = true;
// BW1W120 00c029c8
bool32_t PSysGlobal::DrawAtoms = true;
// BW1W120 00c029cc
bool32_t PSysGlobal::InterpolateAtoms = true;
// BW1W120 00c029d0
bool32_t PSysGlobal::SendSpellEvents = true;
// BW1W120 00c029d8
bool32_t PSysGlobal::UpdateParticles = true;
// BW1W120 00c029dc
bool32_t PSysGlobal::AnimateAtoms = true;
// BW1W120 00c029ec
bool32_t PSysGlobal::ExplosionsDestroyObjects = true;
// BW1W120 00c029f0
bool32_t PSysGlobal::RunGameLoop = true;
// BW1W120 00c029f4
bool32_t PSysGlobal::RunDrawLoop = true;
// BW1W120 00c029fc
bool32_t PSysGlobal::ProcessFire = true;
// BW1W120 00c02a00
bool32_t PSysGlobal::ProcessManaPath = true;
// BW1W120 00c02a04
bool32_t PSysGlobal::ProcessGesture = true;
// BW1W120 00d4ec00
bool32_t PSysGlobal::WireframeMeshes = false;
// BW1W120 00d4ec0c
long PSysGlobal::SpellEventMode = 0;
// BW1W120 00d4ec08
bool32_t PSysGlobal::FadeMeshEdges = false;
// BW1W120 00d4ec14
bool32_t PSysGlobal::ChainSharpJoints = false;
// BW1W120 00d4ec1c
bool32_t PSysGlobal::ChainUseUpVector = false;

// BW1W120 0068f450 BW1M119 01418b70
void PSysGlobal::StartAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	GGame* game = GGame::g_game;
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		game->KickOffFallingSpellVideo();
		GGame::g_game->script->SetupScreenFadeBackToNormal(SEQUENCE_SCREEN_FADE_TIME);
	}
	else if (sequence == SCRIPT_AVI_SEQUENCE_INTRO)
	{
		game->PlayIntro((char*)INTRO_VIDEO_PATH, NULL);
		if (GGame::g_game->VideoPlayer != NULL)
		{
			GGame::g_game->VideoFadeStartFrame =
				GGame::g_game->VideoPlayer->TotalFrames * INTRO_VIDEO_FADE_START_LENGTHS;
			GGame::g_game->VideoFadeEndFrame = GGame::g_game->VideoPlayer->TotalFrames * INTRO_VIDEO_FADE_END_LENGTHS;
			GGame::g_game->field_0x250530 = 1;
			GGame::g_game->script->SetupScreenFadeBackToNormal(SEQUENCE_SCREEN_FADE_TIME);
		}
	}
}

// BW1W120 0068f4f0 BW1M119 01418af0
void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
}

// The mana path leaves a sprite behind once this much has built up, which takes longer for a fainter path.
static const float MANA_PATH_SPRITE_INTERVAL = 10.0f;
static const float MANA_PATH_SPRITE_SPEED = 1.0f;
static const float MANA_PATH_ALPHA_SCALE = 255.0f;

// BW1W120 0068fb20 BW1M119 inlined
void PSysGlobal::AddManaPathSprite(const MapCoords& start, const MapCoords& end, LH3DColor color, float alpha)
{
	static float elapsed = 0.0f;
	elapsed += (float)LH3DTech::g_game_time_inc * alpha;
	if (elapsed <= MANA_PATH_SPRITE_INTERVAL)
	{
		return;
	}
	elapsed = 0.0f;
	uint32_t       scale = (uint8_t)(int)(alpha * MANA_PATH_ALPHA_SCALE);
	PSysInterface* psys = PSysUtilityPSys::Instance->GetOrCreateSpellPointPSys();
	if (psys == NULL)
	{
		return;
	}
	uint32_t word = *(uint32_t*)&color;
	uint32_t scaled = 0;
	for (int shift = 0; shift < 32; shift += 8)
	{
		scaled |= (((word >> shift) & 0xff) * scale >> 8) << shift;
	}
	psys->AddTarget(NEW(0x34) SpellPointInf(start.GetLHPoint(), MANA_PATH_SPRITE_SPEED, end.GetLHPoint(), scaled));
}
