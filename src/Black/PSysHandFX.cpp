#include "GameTimeConstants.h"
#include "PSysHandFX.h"

#include "ColourConstants.h" /* For White */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_game_time_inc */
#include "Audio.h"
#include "ControlHand.h"
#include "Creature3D.h"
#include "Game.h"
#include "Global.h"
#include "GJPrimitive.h"
#include "HelpText.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "PowerSpin.h"
#include "PSysGlobal.h" /* For PSysGlobal */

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
// BW1W120 00c029e4
bool32_t PSysGlobal::ProcessLightningStrikes = true;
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

void HandGlow::SetScale(float scale)
{
	Scale = scale;
}

#define MILLISECONDS_TO_SECONDS  0.001f
#define HAND_FX_HELD_OBJECT_GLOW 0.8f
#define HAND_FX_GLOW_VISIBLE     0.01f

#define HAND_FX_BAND_SCALE              10.0f
#define HAND_FX_BAND_FIELD_0X10         100.0f
#define HAND_FX_BAND_SPIN_SPEED         12.0f
#define HAND_FX_BAND_HEIGHT             10.0f
#define HAND_FX_BAND_SPACING            40.0f
#define HAND_FX_CHARGE_END_ALPHA_WEAK   15
#define HAND_FX_CHARGE_START_ALPHA_WEAK 3
#define HAND_FX_CHARGE_END_ALPHA_FULL   50
#define HAND_FX_CHARGE_START_ALPHA_FULL 5
#define HAND_FX_CHARGE_DURATION_WEAK    3.5f
#define HAND_FX_CHARGE_DURATION_FULL    1.0f
#define HAND_FX_CHARGE_INTERVAL_WEAK    6.0f
#define HAND_FX_CHARGE_INTERVAL_FULL    0.3f
#define HAND_FX_TEMP_BAND_END_ALPHA     120
#define HAND_FX_TEMP_BAND_START_ALPHA   20
#define HAND_FX_PERM_BAND_END_ALPHA     130
#define HAND_FX_PERM_BAND_START_ALPHA   20
#define HAND_FX_BAND_DURATION           0.85f
#define HAND_FX_BAND_START_DISTANCE     4.0f
#define HAND_FX_BAND_START_SCALE        0.5f
#define HAND_FX_GLOW_SCROLL_SPEED       -20.0f
#define HAND_FX_GLOW_FRAME_COUNT        0x20

#define HAND_FX_BAND_SPIN_STAGGER     0.2f
#define HAND_FX_BAND_PULSE_SPACING    0.1f
#define HAND_FX_PU_PULSE_DURATION     2.4f
#define HAND_FX_PU_PULSE_DELAY        2.1f
#define HAND_FX_OPAQUE                0xff000000
#define HAND_FX_BAND_COLOUR_SCALE     255.0f
#define HAND_FX_BAND_ROTATED_ROWS     3
#define HAND_FX_BAND_NEAR_CLIP_MARGIN 0.1f
#define HAND_FX_MATRIX_ENTRIES        12
#define HAND_FX_HEART_THRESHOLD       0.1f
#define HAND_FX_GLOW_TEXTURE_PATH     ".\\data\\textures\\S_Hand_Flow.raw"
#define HAND_FX_GLOW_FRAMES_PER_ROW   8
#define HAND_FX_GLOW_FRAME_SIZE       0.125f
#define HAND_FX_COLOUR_MAX            255.0f
#define HAND_FX_MAX_PU_LEVEL          5
#define HAND_FX_SHAKE_SAMPLE          LH_SAMPLE_G_SHAKEHAND_01

#define HAND_GLOW_MESH                  0x20d
#define HAND_GLOW_MATERIAL_TYPE         3
#define HAND_GLOW_INTENSITY             2.0f
#define HAND_GLOW_U_SPEED               2.0f
#define HAND_GLOW_V_SPEED               0.2f
#define HAND_GLOW_HEAD_SPIN_SPEED       1.0f
#define HAND_GLOW_HEAD_HEIGHT           1.3f
#define HAND_GLOW_HEAD_HEIGHT_PER_SIZE  15.0f
#define HAND_GLOW_SHADOW_SCALE          1.0f
#define HAND_GLOW_MIRROR                -1.0f
#define HAND_GLOW_ROTATION_ENTRIES      9
#define HAND_GLOW_MIRRORED_ENTRIES_FROM 6
#define HAND_GLOW_LEVELS                5
#define HAND_GLOW_LEVEL_STEP            0.25f
#define HAND_GLOW_POWER_PER_LEVEL       2.0f
#define HAND_GLOW_FULL_SCALE            1.0f
#define HAND_GLOW_FULL_TIME             1.0f

enum HAND_GLOW_BODY_PART
{
	HAND_GLOW_BODY_PART_LEFT_HAND = HAND_GLOW_TYPE_0,
	HAND_GLOW_BODY_PART_BELLY = HAND_GLOW_TYPE_1,
	HAND_GLOW_BODY_PART_RIGHT_HAND = HAND_GLOW_TYPE_2,
	HAND_GLOW_BODY_PART_HEAD = HAND_GLOW_TYPE_3,
};

static wchar_t* GetTribePowerText(TRIBE_TYPE tribe)
{
	if (tribe < 0 || tribe >= TRIBE_TYPE_LAST)
	{
		return NULL;
	}
	return HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TRIBEPOWER_01 + tribe);
}

// BW1W120 0068c9d0 BW1M119 01417a90
HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* fx = NEW(147) PHandFX();
	fx->LoadBandMesh();
	return (HandFX*)fx;
}

// BW1W120 0068ca10 BW1M119 014179e0
void PHandFX::Release()
{
	if (this != NULL)
	{
		this->~PHandFX();
		operator delete(this);
	}
}

// BW1W120 0068ca30 BW1M119 014178a0
PHandFX__Band::PHandFX__Band(LH3DMesh* mesh, long index, float delay, bool attached, float duration,
                             uint8_t start_alpha, uint8_t end_alpha, bool reversed, uint32_t start_colour,
                             uint32_t end_colour)
{
	Previous = NULL;
	Next = NULL;
	Index = index;
	Delay = delay;
	Attached = attached;
	Duration = duration;
	StartAlpha = start_alpha;
	EndAlpha = end_alpha;
	StartColour = start_colour;
	EndColour = end_colour;
	Reversed = reversed;
	Object = NULL;
	Angle = 0.0f;
	Age = 0.0f;
	Finished = false;
	field_0x45 = 0;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(mesh, NULL, NULL);
}

// BW1W120 0068cac0 BW1M119 inlined
PHandFX__Band::~PHandFX__Band()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
}

// BW1W120 0068cb10 BW1M119 01417680
PHandFX::PHandFX()
{
	BandMesh = NULL;
	TribalPowerRing = NULL;
	BandScale = HAND_FX_BAND_SCALE;
	field_0x10 = HAND_FX_BAND_FIELD_0X10;
	BandSpinSpeed = HAND_FX_BAND_SPIN_SPEED;
	BandHeight = HAND_FX_BAND_HEIGHT;
	BandSpacing = HAND_FX_BAND_SPACING;
	ChargeEndAlphaWeak = HAND_FX_CHARGE_END_ALPHA_WEAK;
	ChargeStartAlphaWeak = HAND_FX_CHARGE_START_ALPHA_WEAK;
	ChargeEndAlphaFull = HAND_FX_CHARGE_END_ALPHA_FULL;
	ChargeStartAlphaFull = HAND_FX_CHARGE_START_ALPHA_FULL;
	ChargeDurationWeak = HAND_FX_CHARGE_DURATION_WEAK;
	ChargeDurationFull = HAND_FX_CHARGE_DURATION_FULL;
	ChargeIntervalWeak = HAND_FX_CHARGE_INTERVAL_WEAK;
	ChargeIntervalFull = HAND_FX_CHARGE_INTERVAL_FULL;
	TempBandEndAlpha = HAND_FX_TEMP_BAND_END_ALPHA;
	TempBandStartAlpha = HAND_FX_TEMP_BAND_START_ALPHA;
	PermBandEndAlpha = HAND_FX_PERM_BAND_END_ALPHA;
	PermBandStartAlpha = HAND_FX_PERM_BAND_START_ALPHA;
	BandDuration = HAND_FX_BAND_DURATION;
	BandStartDistance = HAND_FX_BAND_START_DISTANCE;
	BandStartScale = HAND_FX_BAND_START_SCALE;
	HandGlowAmount = 0.0f;
	GlowScroll = 0.0f;
	GlowScrollSpeed = HAND_FX_GLOW_SCROLL_SPEED;
	GlowFrameCount = HAND_FX_GLOW_FRAME_COUNT;
	GlowTexture = NULL;
	GlowMaterial = NULL;
	ChargeTimer = 0.0f;
	WasCharging = false;
	IsCharging = false;
}

// BW1W120 0068cbc0 BW1M119 inlined
PHandFX::~PHandFX()
{
	if (BandMesh != NULL)
	{
		BandMesh = NULL;
	}
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
	while (Bands.First != NULL)
	{
		Bands.DeleteFromList(Bands.First);
	}
}

// BW1W120 0068cc70 BW1M119 inlined
void PHandFX::LoadBandMesh()
{
	if (BandMesh == NULL)
	{
		MaterialProperties props = {true, false, true, true, true};
		BandMesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
	}
}

// BW1W120 0068ccb0 BW1M119 01417640
uint32_t PHandFX::GetPULevel()
{
	return PermBands.Count;
}

// BW1W120 0068ccc0 BW1M119 inlined
void PHandFX::AddPermBand(float delay)
{
	PHandFX__Band* band = NEW(269) PHandFX__Band(BandMesh, PermBands.Count + 1, delay, true, BandDuration,
	                                             PermBandStartAlpha, PermBandEndAlpha, false, 0, 0);
	PermBands.InsertIntoList(band);
}

// BW1W120 0068cd30 BW1M119 inlined
void PHandFX::AddTempBand(float delay)
{
	PHandFX__Band* band = NEW(274) PHandFX__Band(BandMesh, Bands.Count, delay, false, BandDuration, TempBandStartAlpha,
	                                             TempBandEndAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

// BW1W120 0068cda0 BW1M119 inlined
void PHandFX::AddChargeBand(float fraction)
{
	float          duration = ChargeDurationWeak + (ChargeDurationFull - ChargeDurationWeak) * fraction;
	float          startAlpha = ChargeStartAlphaWeak + (ChargeStartAlphaFull - ChargeStartAlphaWeak) * fraction;
	float          endAlpha = ChargeEndAlphaWeak + (ChargeEndAlphaFull - ChargeEndAlphaWeak) * fraction;
	PHandFX__Band* band = NEW(283) PHandFX__Band(BandMesh, Bands.Count, 0.0f, false, duration,
	                                             (uint8_t)(long)startAlpha, (uint8_t)(long)endAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

// BW1W120 0068ce90 BW1M119 01417500
void PHandFX::DoRemoveFromHandVisual()
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.Positional = false;
	options.SampleNumber = HAND_FX_SHAKE_SAMPLE;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	PHandFX__Band* band = NEW(304) PHandFX__Band(BandMesh, Bands.Count, 0.0f, false, ChargeDurationFull,
	                                             ChargeStartAlphaFull, ChargeEndAlphaFull, true, 0, 0);
	Bands.InsertIntoList(band);
}

// BW1W120 0068d000 BW1M119 inlined
void PHandFX::RemovePermBand()
{
	if (PermBands.Count != 0)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

// BW1W120 0068d060 BW1M119 014174a0
void PHandFX::RemoveAllPermBands()
{
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

// BW1W120 0068d0c0 BW1M119 0107cc90
void PHandFX::Draw(float time)
{
	GInterface*       my_interface = GGame::g_game->MyInterface();
	GInterfaceStatus* status = my_interface->status;
	CHand*            hand = my_interface->hand.Get();
	GPlayer*          player = status->GetPlayer();
	LHMatrix          handMatrix = hand->TransformedMatrices[0];

	HandGlowAmount = 0.0f;
	if (status->HandHoldingSomething)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
		    object->IsSpellSeed() != NULL)
		{
			HandGlowAmount = HAND_FX_HELD_OBJECT_GLOW;
		}
	}

	WasCharging = IsCharging;
	IsCharging = player->GetHasSpellCharging(status);
	bool startedCharging = false;
	if (!WasCharging && IsCharging)
	{
		startedCharging = true;
	}
	else if (WasCharging && !IsCharging)
	{
		my_interface->StopImmersion(IMMERSION_EFFECT_TYPE_MISC_HEART);
	}

	if (IsCharging)
	{
		ChargeTimer += time;
		float fraction = player->GetSpellChargingFraction(status);
		if (fraction <= 0.0f)
		{
			fraction = 0.0f;
		}
		else if (fraction >= 1.0f)
		{
			fraction = 1.0f;
		}
		if (startedCharging || (ChargeIntervalFull - ChargeIntervalWeak) * fraction + ChargeIntervalWeak < ChargeTimer)
		{
			ChargeTimer = 0.0f;
			AddChargeBand(fraction);
		}
		if (!my_interface->IsImmersionPlaying(IMMERSION_EFFECT_TYPE_MISC_HEART))
		{
			float heart = fraction - HAND_FX_HEART_THRESHOLD;
			if (heart < 0.0f)
			{
				heart = 0.0f;
			}
			my_interface->SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE_MISC_HEART, heart);
			my_interface->StartImmersion(IMMERSION_EFFECT_TYPE_MISC_HEART, 1);
		}
	}

	if (HandGlowAmount > HAND_FX_GLOW_VISIBLE)
	{
		if (GlowMaterial == NULL)
		{
			GlowTexture = GJUtils::CreateSharedTexture(HAND_FX_GLOW_TEXTURE_PATH);
			GlowMaterial = LH3DRender::CreateMaterial(
				LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, GlowTexture);
		}

		float wrap = (float)(GlowFrameCount * 2);
		float scroll = time * GlowScrollSpeed + GlowScroll;
		GlowScroll = scroll;
		if (GlowScrollSpeed > 0.0f)
		{
			if (scroll > wrap)
			{
				GlowScroll = fmodf(scroll, wrap);
			}
		}
		else if (GlowScrollSpeed < 0.0f)
		{
			GlowScroll = fmodf(scroll, wrap) + wrap;
		}

		long  frame = (long)FloatToInt(GlowScroll) % GlowFrameCount;
		float uOffset = (frame % HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;
		float vOffset = (frame / HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;

		LH3DComplexObject*       handObject = hand->DynamicShadow;
		LH3DMesh*                mesh = handObject->GetMesh();
		static GJVector<UVCoord> savedUVs;
		long                     vertexTotal = 0;
		for (int i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				vertexTotal += submesh->primitives_[j]->NumVertices;
			}
		}
		savedUVs.SetSize(vertexTotal);

		long saved = 0;
		for (i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				LH3DPrimitive* primitive = submesh->primitives_[j];
				for (int k = 0; k < primitive->NumVertices; k++)
				{
					LH3DVertex* vertex = &primitive->Vertices[k];
					savedUVs[saved].U = vertex->uv.x;
					savedUVs[saved].V = vertex->uv.y;
					saved++;
					vertex->uv.x = vertex->uv.x * HAND_FX_GLOW_FRAME_SIZE + uOffset;
					vertex->uv.y = vertex->uv.y * HAND_FX_GLOW_FRAME_SIZE + vOffset;
				}
			}
		}

		uint32_t savedColour = handObject->color;
		handObject->color = ((uint32_t)(long)(HandGlowAmount * HAND_FX_COLOUR_MAX) & 0xff) << 24 |
		                    (player->GetPlayerColour() & 0xffffff);
		LH3DRender::SetMaterial(GlowMaterial, 0);
		LH3DRender::g_b_do_update_material = false;
		handObject->Draw();
		LH3DRender::g_b_do_update_material = true;
		handObject->color = savedColour;

		saved = 0;
		for (i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				LH3DPrimitive* primitive = submesh->primitives_[j];
				for (int k = 0; k < primitive->NumVertices; k++)
				{
					LH3DVertex* vertex = &primitive->Vertices[k];
					vertex->uv.x = savedUVs[saved].U;
					vertex->uv.y = savedUVs[saved].V;
					saved++;
				}
			}
		}
	}

	if (BandMesh == NULL)
	{
		LoadBandMesh();
	}
	if (BandMesh != NULL)
	{
		for (PHandFX__Band* permBand = PermBands.First; permBand != NULL; permBand = permBand->Next)
		{
			permBand->Draw(this, time, handMatrix);
		}
		PHandFX__Band* band = Bands.First;
		while (band != NULL)
		{
			PHandFX__Band* next = band->Next;
			if (band->Finished == true)
			{
				Bands.DeleteFromList(band);
			}
			else
			{
				band->Draw(this, time, handMatrix);
			}
			band = next;
		}
	}
}

// BW1W120 0068d6d0 BW1M119 01416b50
void PHandFX__Band::Draw(PHandFX* fx, float time, const LHMatrix& hand)
{
	Age += time;
	float elapsed = Age - Delay;
	if (elapsed <= 0.0f)
	{
		return;
	}

	Angle = fmodf((Index * HAND_FX_BAND_SPIN_STAGGER + 1.0f) * fx->BandSpinSpeed * time + Angle, TWO_PI);
	float fraction = elapsed / Duration;
	if (fraction > 1.0f)
	{
		Finished = true;
	}
	if (Reversed)
	{
		fraction = 1.0f - fraction;
	}
	if (fraction <= 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction >= 1.0f)
	{
		fraction = 1.0f;
	}

	long     blend = (long)(fraction * HAND_FX_BAND_COLOUR_SCALE);
	uint32_t specular = LH3D_BLEND_COLOR(StartColour, EndColour, (blend & 0xff));
	Object->color = GGame::g_game->MyPlayer()->GetPlayerColour();
	long alpha = (long)(((float)EndAlpha - (float)StartAlpha) * fraction + (float)StartAlpha);
	Object->color = ((alpha & 0xff) << 24) | (Object->color & 0xffffff);
	Object->specular = specular;

	LHMatrix matrix;
	matrix.SetScale(fx->BandScale);
	matrix._43 = Index * fx->BandSpacing + fx->BandHeight;
	if (fraction >= 1.0f)
	{
		float cosine = cosf(Angle);
		float sine = sinf(Angle);
		for (int row = 0; row < HAND_FX_BAND_ROTATED_ROWS; row++)
		{
			float* axes = &matrix.m[row * 3];
			float  x = axes[0];
			float  y = axes[1];
			axes[0] = x * cosine + y * sine;
			axes[1] = y * cosine - x * sine;
		}
	}
	matrix.PostMultiply(hand);

	if (fraction < 1.0f)
	{
		LHMatrix start;
		start.SetScale(fx->BandStartScale);
		start._43 = max(fx->BandStartDistance, LH3DTech::g_info_transform.NearClip + HAND_FX_BAND_NEAR_CLIP_MARGIN);
		start.PostMultiply(LH3DTech::g_camera_to_world);
		if (Attached)
		{
			for (int i = 0; i < HAND_FX_MATRIX_ENTRIES; i++)
			{
				Object->matrix.m[i] = (matrix.m[i] - start.m[i]) * fraction + start.m[i];
			}
		}
		else
		{
			LHPoint startPosition(start._41, start._42, start._43);
			LHPoint endPosition(matrix._41, matrix._42, matrix._43);
			float   startScale = LHPoint(start._21, start._22, start._23).GetNorme();
			float   endScale = LHPoint(matrix._21, matrix._22, matrix._23).GetNorme();
			LHPoint position = startPosition + (endPosition - startPosition) * fraction;
			Object->matrix = start;
			Object->matrix.NormaliseMatrixOnly();
			Object->matrix.SetTranslateOnly(LHPoint(0.0f, 0.0f, 0.0f));
			Object->matrix.ScaleMatrixOnly((endScale - startScale) * fraction + startScale);
			Object->matrix.SetTranslateOnly(position);
		}
	}
	else
	{
		Object->matrix = matrix;
	}
	Object->DrawWithClipping();
}

// BW1W120 0068dd60 BW1M119 0101e350
void PHandFX::DrawHandFX()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		Draw(0.0f);
	}
	else
	{
		Draw(LH3DTech::g_game_time_inc * MILLISECONDS_TO_SECONDS);
	}
}

// BW1W120 0068dda0 BW1M119 01416960
void PHandFX::SetPULevel(long level, bool charging)
{
	long difference = level - GetPULevel();
	if (difference > 0)
	{
		for (long added = 0; added < difference; added++)
		{
			if (PermBands.Count == HAND_FX_MAX_PU_LEVEL)
			{
				break;
			}
			AddPermBand(charging ? PSysHandFX::GetPUPulseDuration() : 0.0f);
		}
	}
	else if (difference < 0)
	{
		for (long removed = 0; removed < -difference; removed++)
		{
			if (PermBands.Count == 0)
			{
				break;
			}
			RemovePermBand();
		}
	}
}

// BW1W120 0068de20 BW1M119 01416800
void PHandFX::AddSpellToHandVisuals(bool charging)
{
	float delay = charging ? PSysHandFX::GetPUPulseDuration() : 0.0f;
	for (int band = 1; band <= HAND_FX_MAX_PU_LEVEL; band++)
	{
		AddTempBand(band * HAND_FX_BAND_PULSE_SPACING + delay);
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLPOWERUPBAND, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
	                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

// BW1W120 0068de90 BW1M119 01416770
float PSysHandFX::GetPUPulseDuration()
{
	return HAND_FX_PU_PULSE_DURATION;
}

// BW1W120 0068dea0 BW1M119 014167c0
float PSysHandFX::GetPUPulseDelay()
{
	return HAND_FX_PU_PULSE_DELAY;
}

// BW1W120 0068def0 BW1M119 014166a0
void PSysHandFX::CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& position, uint32_t colour)
{
	PowerSpinRunner::Create(GetTribePowerText(type), position, LH3DColor(colour), false);
}

// BW1W120 0068df20 BW1M119 01416510
void PHandFX::StartTribalPowerRing(TRIBE_TYPE tribe)
{
	StopTribalPowerRing();
	LHPoint   position = *LH3DTech::GetCameraPosition();
	LH3DColor colour(GGame::g_game->MyPlayer()->GetPlayerColour() | HAND_FX_OPAQUE);
	TribalPowerRing = PowerSpinRunner::Create(GetTribePowerText(tribe), position, colour, true);
}

// BW1W120 0068dfa0 BW1M119 01416480
void PHandFX::StopTribalPowerRing()
{
	if (TribalPowerRing != NULL)
	{
		delete TribalPowerRing;
		TribalPowerRing = NULL;
	}
}

// BW1W120 0068dfc0 BW1M119 01416310
void PHandFX::ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe)
{
	LHPoint handPosition = GGame::g_game->MyInterface()->hand.Get()->position;
	if (TribalPowerRing != NULL)
	{
		TribalPowerRing->Held = false;
		TribalPowerRing->Time = 0.0f;
		TribalPowerRing->Target = handPosition;
		TribalPowerRing = NULL;
		return;
	}
	PSysHandFX::CreateTribalPowerColumn(tribe, handPosition, GGame::g_game->MyPlayer()->GetPlayerColour());
}

// BW1W120 0068e070 BW1M119 01416210
HandGlow::HandGlow()
{
	Power = 1.0f;
	Scale = 1.0f;
	Time = 0.0f;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(LH3DMesh::GetPackedMesh(HAND_GLOW_MESH), NULL, NULL);
	Object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
	VolFX = LH3DGJAnimVolFX::Create(
		Object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)HAND_GLOW_MATERIAL_TYPE));
}

// BW1W120 0068e0f0 BW1M119 01416150
HandGlow::~HandGlow()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
	if (VolFX != NULL)
	{
		VolFX->Release();
		VolFX = NULL;
	}
}

// BW1W120 0068e120 BW1M119 01415fa0
void HandGlow::DrawAt(const LHMatrix& matrix, float scale)
{
	Object->matrix = matrix;
	for (int i = 0; i < HAND_GLOW_ROTATION_ENTRIES; i++)
	{
		Object->matrix.m[i] *= Scale;
	}
	Object->scale = scale * Scale;
	if (VolFX != NULL)
	{
		VolFX->Intensity = HAND_GLOW_INTENSITY * Power;
		VolFX->USpeed = HAND_GLOW_U_SPEED;
		VolFX->VSpeed = HAND_GLOW_V_SPEED;
		VolFX->Material =
			GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)HAND_GLOW_MATERIAL_TYPE);
		VolFX->Update(LH3DTech::g_delta_time * MILLISECONDS_TO_SECONDS);
		VolFX->AddDrawing();
	}
}

// BW1W120 0068e230 BW1M119 01415f00
HandGlows* HandGlows::Create()
{
	return NEW(925) HandGlows();
}

// BW1W120 0068e260 BW1M119 01415e00
void HandGlows::Release()
{
	if (this != NULL)
	{
		DeleteAll();
		operator delete(this);
	}
}

// BW1W120 0068e2a0 BW1M119 inlined
void HandGlows::DeleteAll()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL)
		{
			delete Glows[type];
			Glows[type] = NULL;
		}
	}
}

// BW1W120 0068e2d0 BW1M119 inlined
void HandGlows::Stop(HAND_GLOW_TYPE type)
{
	if (Glows[type] != NULL)
	{
		delete Glows[type];
		Glows[type] = NULL;
	}
}

// BW1W120 0068e300 BW1M119 01415cd0
void HandGlows::Start(HAND_GLOW_TYPE type)
{
	if (Glows[type] == NULL)
	{
		Glows[type] = HandGlow::Create();
	}
}

// A glow without a scale is no glow at all.
// BW1W120 0068e340 BW1M119 01415af0
void HandGlows::SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	if (scale == 0.0f)
	{
		Stop(type);
		return;
	}
	Start(type);
	Glows[type]->SetPower(power);
	Glows[type]->SetScale(scale);
}

// BW1W120 0068e3a0 BW1M119 01415a60
void HandGlows::GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	if (type >= 0 && type < HAND_GLOW_TYPE_LAST && Glows[type] != NULL)
	{
		*scale = Glows[type]->GetScale();
		*power = Glows[type]->GetPower();
		return;
	}
	*power = 0.0f;
	*scale = 0.0f;
}

// BW1W120 0068e3f0 BW1M119 01415990
bool HandGlows::IsAnyActive()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL && Glows[type]->GetPower() > 0.0f)
		{
			return true;
		}
	}
	return false;
}

// Every glow sits at a bone of the creature: the hands, the belly or, spinning round, the head.
// BW1W120 0068e430 BW1M119 01415510
void HandGlows::Draw(LH3DCreature* creature)
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		HandGlow* glow = Glows[type];
		if (glow == NULL)
		{
			continue;
		}

		LHMatrix* matrices = creature->TransformedMatrices;
		long      bone = 0;
		LHPoint   grasp(0.0f, 0.0f, 0.0f);
		switch (type)
		{
		case HAND_GLOW_BODY_PART_LEFT_HAND:
		case HAND_GLOW_BODY_PART_RIGHT_HAND:
			bone = type == HAND_GLOW_BODY_PART_LEFT_HAND ? creature->GetLeftHand() : creature->RightHand;
			LH3DAnim::GetGraspPoint(matrices, creature->GetMesh(), grasp, bone);
			break;
		case HAND_GLOW_BODY_PART_BELLY:
			bone = creature->BellyBone;
			break;
		case HAND_GLOW_BODY_PART_HEAD:
			bone = creature->HeadBone;
			break;
		}

		LHMatrix matrix = matrices[bone];
		matrix.NormaliseMatrixOnly();
		if (type == HAND_GLOW_BODY_PART_LEFT_HAND || type == HAND_GLOW_BODY_PART_RIGHT_HAND)
		{
			matrix._41 = grasp.x;
			matrix._42 = grasp.y;
			matrix._43 = grasp.z;
		}
		else if (type == HAND_GLOW_BODY_PART_HEAD)
		{
			glow->Time += LH3DTech::g_game_time_inc * HAND_GLOW_HEAD_SPIN_SPEED * MILLISECONDS_TO_SECONDS;
			float spin = glow->Time;
			matrix._11 = cosf(spin);
			matrix._12 = 0.0f;
			matrix._13 = sinf(spin);
			matrix._21 = 0.0f;
			matrix._22 = 1.0f;
			matrix._23 = 0.0f;
			matrix._31 = -sinf(spin);
			matrix._32 = 0.0f;
			matrix._33 = cosf(spin);
			matrix._41 = creature->DynamicShadow->matrix._41;
			matrix._42 = creature->DynamicShadow->matrix._42;
			matrix._43 = creature->DynamicShadow->matrix._43;
			matrix._42 += HAND_GLOW_HEAD_HEIGHT * creature->Size1 * HAND_GLOW_HEAD_HEIGHT_PER_SIZE;
		}

		float scale = HAND_GLOW_SHADOW_SCALE * creature->DynamicShadow->scale;
		for (int i = 0; i < HAND_GLOW_MIRRORED_ENTRIES_FROM; i++)
		{
			matrix.m[i] *= scale;
		}
		for (i = HAND_GLOW_MIRRORED_ENTRIES_FROM; i < HAND_GLOW_ROTATION_ENTRIES; i++)
		{
			matrix.m[i] = matrix.m[i] * scale * HAND_GLOW_MIRROR;
		}
		glow->DrawAt(matrix, scale);
	}
}

// The creed of the creature glows the more the closer it is to the feeling of its sound, in steps of a quarter.
// BW1W120 0068e6e0 BW1M119 01415130
void LH3DCreature::UpdateHandGlows(LHSoundAction action)
{
	HAND_GLOW_TYPE type = HAND_GLOW_TYPE_0;
	if (action >= SOUND_ACTION_CREED_GLOW_RIGHT_0 && action <= SOUND_ACTION_CREED_GLOW_RIGHT_100)
	{
		type = HAND_GLOW_TYPE_2;
	}
	else if (action >= SOUND_ACTION_CREED_GLOW_CENTRE_0 && action <= SOUND_ACTION_CREED_GLOW_CENTRE_100)
	{
		type = HAND_GLOW_TYPE_1;
	}
	float level = 0.0f;
	if (action >= SOUND_ACTION_CREED_GLOW_LEFT_0 && action <= SOUND_ACTION_CREED_GLOW_CENTRE_100)
	{
		level = ((action - SOUND_ACTION_CREED_GLOW_LEFT_0) % HAND_GLOW_LEVELS) * HAND_GLOW_LEVEL_STEP;
	}

	if (Glows == NULL)
	{
		Glows = HandGlows::Create();
	}
	if (level == 0.0f)
	{
		Glows->Stop(type);
		return;
	}
	Glows->Start(type);
	Glows->SetScalePowerTime(type, HAND_GLOW_FULL_SCALE, level * HAND_GLOW_POWER_PER_LEVEL, HAND_GLOW_FULL_TIME);
}
