#include "HelpDudeControl.h"

#include <math.h> /* For exp, fabs */
#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>          /* For class LHReleasedFile */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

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
