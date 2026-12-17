#include "HelpDudeControl.h"

#include <math.h> /* For exp, fabs */
#include <string.h> /* For memset */

#include "Game.h"
#include "HelpSpirit.h"
#include "HelpTextSamples.h" /* For HelpTextSamples */
#include "Rand.h"            /* For struct GRand */

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>  /* For LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTech.h>    /* For LH3DTech::g_delta_time */
#include <Lionhead/LH3DLib/development/LH3DTexture.h> /* For LH3DTexture::Create */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>          /* For class LHReleasedFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

static LH3DTexture* s_TrailTexture;
static LH3DMaterial* s_TrailMaterial;

int HelpDudeControl::Init(const char* good_file, const char* evil_file, LH_AudioSystem* audio_system)
{
	memset(this, 0, sizeof(*this));
	AudioSystem = audio_system;
	Dudes[HELPDUDE_GOOD] = NEW(35) HelpDude(false);
	Dudes[HELPDUDE_EVIL] = NEW(36) HelpDude(true);

	LHReleasedFile good(good_file);
	LHReleasedFile evil(evil_file);
	if (good.Open(LH_FILE_READ_ONLY) != 0)
	{
		return -1;
	}
	Dudes[HELPDUDE_GOOD]->Load(&good, audio_system);
	good.Close();
	if (evil.Open(LH_FILE_READ_ONLY) != 0)
	{
		return -1;
	}
	Dudes[HELPDUDE_EVIL]->Load(&evil, audio_system);
	evil.Close();

	Dudes[HELPDUDE_GOOD]->TalkDepth *= 1.2f;
	Dudes[HELPDUDE_EVIL]->TalkDepth *= 1.2f;
	LH3DRender::RegisterFinishFrameCallback(100, false, DrawTrailCallbackStub, this);
	LH3DRender::RegisterFinishFrameCallback(100, true, DrawCallbackStub, this);
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		Visible[i] = false;
		field_0x14[i] = 0.0f;
		Dudes[i]->SetPos(GetHomePos((HELPDUDE_ENUM)i));
		Dudes[i]->Object->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	}
	field_0x30 = 0;
	return 0;
}

void __stdcall HelpDudeControl::DrawCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self != NULL && self->Updated)
	{
		self->DoDraw();
	}
}

void __stdcall HelpDudeControl::DrawTrailCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self != NULL)
	{
		self->DoDrawTrail();
	}
}

void HelpDudeControl::DoDrawTrail()
{
	if (s_TrailMaterial == NULL)
	{
		s_TrailTexture = LH3DTexture::Create((void*)"data\\textures\\rainbow.raw", 0x41, 0, NULL);
		s_TrailMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA_ALPHA,
		                                             s_TrailTexture);
		s_TrailMaterial->AlphaReference = 5;
		s_TrailMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		LHPoint pos(Dudes[i]->HoverX.GetCurrentValue(), Dudes[i]->HoverY.GetCurrentValue(),
		            Dudes[i]->HoverZ.GetCurrentValue());
		Dudes[i]->Trail.Update(pos, LH3DTech::g_delta_time * 0.01f);
		if (Visible[i] && Dudes[i]->PointBlend == 0.0f)
		{
			Dudes[i]->Trail.Draw(Dudes[i], s_TrailMaterial);
		}
	}
}

void HelpDudeControl::DoDraw()
{
	Updated = false;
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		if (Visible[i] && Dudes[i]->PointBlend < HELPDUDE_FRONT_POINT_BLEND)
		{
			Dudes[i]->Draw(false);
		}
	}
}

void HelpDudeControl::Uninit()
{
	LH3DRender::RemoveFinishFrameCallback(DrawCallbackStub, this);
	LH3DRender::RemoveFinishFrameCallback(DrawTrailCallbackStub, this);
	if (Dudes[HELPDUDE_EVIL] != NULL)
	{
		delete Dudes[HELPDUDE_EVIL];
	}
	if (Dudes[HELPDUDE_GOOD] != NULL)
	{
		delete Dudes[HELPDUDE_GOOD];
	}
	Dudes[HELPDUDE_EVIL] = NULL;
	Dudes[HELPDUDE_GOOD] = NULL;
}

LHCoord HelpDudeControl::GetHomePos(HELPDUDE_ENUM dude)
{
	int width = LHSys::GetScreen().width;
	int height = LHSys::GetScreen().height;
	int best_dist = 10000;
	int best_x;
	int best_y;
	int pos_x = (int)GetPosX(dude);
	int pos_y = (int)GetPosY(dude);
	for (int i = 0; i < 4; i++)
	{
		LHCoord home = HelpDude::GetHomeIdx(i);
		int     dx = home.x - pos_x;
		int     dy = home.y - pos_y;
		int     dist = dx * dx + dy * dy;
		if (i == 0 || dist < best_dist)
		{
			best_dist = dist;
			best_x = home.x;
			best_y = home.y;
		}
	}
	if (best_dist < 0x40)
	{
		if (dude == HELPDUDE_GOOD)
		{
			return LHCoord(width * 3 / 2, -(height / 2));
		}
		return LHCoord(-(width / 2), -(height / 2));
	}
	return LHCoord(best_x, best_y);
}

void HelpDudeControl::ClingDude(HELPDUDE_ENUM dude, float x, float y)
{
	Dudes[dude]->TargetVisibility = 1.0f;
	bool jump = false;
	if (Visible[dude] != 3)
	{
		if (Visible[dude] == 0)
		{
			jump = true;
		}
		Visible[dude] = 3;
		field_0x14[dude] = 0.0f;
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	int half_width = LHSys::GetScreen().width >> 1;
	int half_height = LHSys::GetScreen().height >> 1;
	if (x == 0.0f && y == 0.0f)
	{
		y = 0.0f;
		x = dude == HELPDUDE_GOOD ? 1.0f : -1.0f;
	}
	else
	{
		x = x / half_width - 1.0f;
		y = (y - half_height) / half_width;
	}
	Dudes[dude]->SetCling(x, y, jump);
}

float HelpDudeControl::GetPosX(HELPDUDE_ENUM dude)
{
	return (Dudes[dude]->HoverX.GetCurrentValue() + 1.0f) * (LHSys::GetScreen().width >> 1);
}

float HelpDudeControl::GetPosY(HELPDUDE_ENUM dude)
{
	return Dudes[dude]->HoverY.GetCurrentValue() * (LHSys::GetScreen().width >> 1) + (LHSys::GetScreen().height >> 1);
}

void HelpDudeControl::PlayAnimAtPos(HELPDUDE_ENUM dude, float x, float y, ANIMLIST anim, float speed)
{
	if (!Visible[dude])
	{
		return;
	}
	if (anim == ANIM_STAND)
	{
		if (Dudes[dude]->IsAnimPlaying())
		{
			Dudes[dude]->SetState(HELPDUDESTATE_HOVER, false);
		}
		return;
	}
	int half_width = LHSys::GetScreen().width >> 1;
	int half_height = LHSys::GetScreen().height >> 1;
	Dudes[dude]->PlayAnimAtPos((x - half_width) / half_width, (y - half_height) / half_width, anim, speed);
}

void HelpDudeControl::FlyToPos(HELPDUDE_ENUM dude, float x, float y)
{
	if (Visible[dude])
	{
		LHCoord target((int)x, (int)y);
		Dudes[dude]->FlyTo2D(target, 1.0f, true);
	}
}

bool32_t HelpDudeControl::IsHome(HELPDUDE_ENUM dude)
{
	return Visible[dude] == 0 || Visible[dude] == 1;
}

void HelpDudeControl::MakeAppear(HELPDUDE_ENUM dude)
{
	int width = LHSys::GetScreen().width;
	int height = LHSys::GetScreen().height;
	Dudes[dude]->TargetVisibility = 1.0f;
	if (Visible[dude] == 0 || Visible[dude] == 1)
	{
		Visible[dude] = 2;
		field_0x14[dude] = 0.0f;
		Dudes[dude]->SetPos(GetHomePos(dude));
		LHCoord target;
		target.x = GRand::LocalRand(width / 2) + width / 4;
		target.y = GRand::LocalRand(height / 2) + height / 4;
		Dudes[dude]->FlyTo2D(target, 1.0f, true);
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	else if (Visible[dude] == 3)
	{
		LHCoord target;
		target.x = GRand::LocalRand(width / 3) + width / 3;
		target.y = GRand::LocalRand(height / 3) + height / 3;
		Dudes[dude]->FlyTo2D(target, 1.0f, true);
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	Dudes[dude]->ResetTrail();
}

void HelpDudeControl::SendHome(HELPDUDE_ENUM dude)
{
	if (Visible[dude] != 0 && Visible[dude] != 1)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->FlyTo2D(GetHomePos(dude), 1.0f, false);
		Visible[dude] = 1;
		field_0x14[dude] = 0.0f;
	}
}

void HelpDudeControl::InterruptTalking(HELPDUDE_ENUM dude, int force_comment)
{
	if (!Talking[dude] || !Dudes[dude]->IsTalking() || InterruptCough[dude])
	{
		return;
	}
	HELP_SPIRIT_TYPE type = (HELP_SPIRIT_TYPE)(dude + 1);
	uint32_t         sample;
	bool32_t         is_comment;
	if (!force_comment && GRand::LocalRand(2) == 0)
	{
		sample = HelpSpirit::GetInterruptCough(type);
		is_comment = false;
	}
	else
	{
		sample = HelpSpirit::GetBitterInterruptComment(type);
		is_comment = true;
	}
	if (sample >= sizeof(HelpTextSamples) / sizeof(HelpTextSamples[0]))
	{
		sample = 0;
	}
	uint32_t voice_sample = HelpTextSamples[sample].Sample;
	DontTalk(dude);
	if (!GGame::g_game->IsInCitadel() && Dudes[dude]->GetTalkedPercentage() < 0.9)
	{
		Talk(dude, voice_sample, false);
		InterruptCough[dude] = is_comment;
	}
}

void HelpDudeControl::SetBank(HELPDUDE_ENUM dude, const LH_AudioBank* bank)
{
	if (AudioSystem != NULL && bank != NULL)
	{
		Dudes[dude]->SetSentenceBank(AudioSystem, const_cast<LH_AudioBank*>(bank));
	}
}

void HelpDudeControl::SetSoundBank(const LH_AudioBank* good_bank, const LH_AudioBank* evil_bank)
{
	SetBank(HELPDUDE_GOOD, good_bank);
	SetBank(HELPDUDE_EVIL, evil_bank);
}

void HelpDudeControl::Talk(HELPDUDE_ENUM dude, int sample, int dont_interrupt)
{
	HelpDude* help_dude = Dudes[dude];
	float     distance = (float)(fabs(help_dude->HoverX.GetCurrentValue()) - 0.95);
	float     delay;
	if (distance < 0.0f)
	{
		delay = 0.0f;
	}
	else
	{
		delay = (distance + 1.0f) * 250.0f;
		if (delay > 500.0f)
		{
			delay = 500.0f;
		}
	}
	help_dude->SaySentence(sample, dont_interrupt, (int)delay);
	Talking[dude] = true;
}

void HelpDudeControl::DontTalk(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopSentence();
	InterruptCough[dude] = false;
	Talking[dude] = false;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHPoint& point, bool32_t fly_to, float side_offset,
                               float height_offset)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_3D;
	PointTarget[dude] = point;
	FlyToPoint[dude] = fly_to == true;
	PointSideOffset[dude] = side_offset;
	PointHeightOffset[dude] = height_offset;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHCoord& coord)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_2D;
	PointTarget[dude].x = (float)coord.x;
	PointTarget[dude].y = (float)coord.y;
	FlyToPoint[dude] = false;
}

void HelpDudeControl::ClearPoint(HELPDUDE_ENUM dude)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_NONE;
}

void HelpDudeControl::SetLookPoint(HELPDUDE_ENUM dude, const LHPoint& point)
{
	HasLookPoint[dude] = true;
	LookPoint[dude] = point;
}

void HelpDudeControl::ClearLookPoint(HELPDUDE_ENUM dude)
{
	HasLookPoint[dude] = false;
}

void HelpDudeControl::Update(float time_inc, float fade_speed)
{
	field_0x30 = 0;
	if (PointMode[HELPDUDE_GOOD])
	{
		field_0x30 = 1;
	}
	if (PointMode[HELPDUDE_EVIL])
	{
		field_0x30 |= 2;
	}
	if (Dudes[HELPDUDE_GOOD]->IsTalkingWithDelay())
	{
		field_0x30 |= 1;
	}
	if (Dudes[HELPDUDE_EVIL]->IsTalkingWithDelay())
	{
		field_0x30 |= 2;
	}
	if (field_0x30 == 0 || field_0x30 == 3)
	{
		field_0x30 = fade_speed < 0.5f ? 0 : 1;
	}
	else
	{
		field_0x30--;
	}

	float scale = fade_speed - 0.5f;
	Dudes[HELPDUDE_GOOD]->SizeScale = (float)(exp(scale * -0.5f) * 0.8f);
	Dudes[HELPDUDE_EVIL]->SizeScale = (float)(exp(scale * 0.5f) * 0.8f);

	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		field_0x14[i] += time_inc;
		switch (Visible[i])
		{
		case 1:
			if (field_0x14[i] > 1.0f && !Dudes[i]->Smoking)
			{
				Visible[i] = false;
				Dudes[i]->SetPos(GetHomePos((HELPDUDE_ENUM)i));
				Dudes[i]->ResetLipSyncAnimList();
			}
			else if (!Dudes[i]->Smoking)
			{
				Dudes[i]->FlyTo2D(GetHomePos((HELPDUDE_ENUM)i), 1.0f, false);
			}
			break;
		}
		if (Visible[i])
		{
			if (PointMode[i] == HELPDUDE_POINT_MODE_3D)
			{
				Dudes[i]->PointAt3D(PointTarget[i], FlyToPoint[i], PointSideOffset[i], PointHeightOffset[i]);
			}
			else if (PointMode[i] == HELPDUDE_POINT_MODE_2D)
			{
				LHCoord target((int)PointTarget[i].x, (int)PointTarget[i].y);
				Dudes[i]->PointAt2D(target);
			}
			else if ((Dudes[i]->State & HELPDUDESTATE_POINT) && !(Dudes[i]->NextState & HELPDUDESTATE_CLING))
			{
				Dudes[i]->SetState(HELPDUDESTATE_HOVER, false);
			}
			float side = -0.66f;
			if (i == HELPDUDE_GOOD)
			{
				side = 0.66f;
			}
			Dudes[i]->SetHoverArea(side, 0.0f, 0.4f, 0.6f, 2.0f, 0);
			Dudes[i]->OtherGuy = Dudes[i == HELPDUDE_GOOD ? HELPDUDE_EVIL : HELPDUDE_GOOD];
			if (Talking[i])
			{
				Dudes[i]->IsTalking();
			}
			Dudes[i]->Update1(time_inc, field_0x30 == i, 0.0f, true, true);
		}
		else if (Dudes[i]->State != HELPDUDESTATE_HOVER)
		{
			Dudes[i]->Update(time_inc, field_0x30 == i, 0.0f, true, true);
		}
		else
		{
			Dudes[i]->UpdateSaySentence();
		}
	}

	for (int j = 0; j < HELPDUDE_LAST; j++)
	{
		if (Visible[j])
		{
			int         talking = Talking[j] && Dudes[j]->IsTalking();
			LHPoint*    look_target = HasLookPoint[j] ? &LookPoint[j] : NULL;
			Dudes[j]->ProcessLookAt(time_inc, (field_0x30 == j && PointMode[j]) || talking, Visible[1 - j] != 0,
			                        talking || PointMode[j], look_target);
			Dudes[j]->Update2(time_inc, field_0x30 == j, 0.0f, true, true);
		}
	}
}
