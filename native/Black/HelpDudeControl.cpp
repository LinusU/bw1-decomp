#include <Black/HelpDudeControl.h>

#include <math.h>   /* For exp, fabsf */
#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>          /* For class LHReleasedFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#define HELPDUDE_CONTROL_FINISH_PRIORITY 100
#define HELPDUDE_TALK_DEPTH_SCALE        1.2f
#define HELPDUDE_HOME_DISTANCE_SQUARED   64
#define HELPDUDE_TRAIL_TIME_SCALE        0.01f
#define HELPDUDE_SIZE_SCALE              0.8f
#define HELPDUDE_HOVER_X                 0.66f

static LH3DTexture*  TrailTexture;
static LH3DMaterial* TrailMaterial;

static float GetScreenX(HelpDude* dude)
{
	return (float)(LHSys::GetScreen().width >> 1) * (dude->HoverX.CurrentValue + 1.0f);
}

static float GetScreenY(HelpDude* dude)
{
	return dude->HoverY.CurrentValue * (float)(LHSys::GetScreen().width >> 1) + (float)(LHSys::GetScreen().height >> 1);
}

int HelpDudeControl::Init(const char* good_file, const char* evil_file, LH_AudioSystem* audio_system)
{
	memset(this, 0, sizeof(*this));
	AudioSystem = audio_system;
	Dudes[HELPDUDE_GOOD] = NEW(35) HelpDude;
	Dudes[HELPDUDE_GOOD]->Init(false, NULL);
	Dudes[HELPDUDE_EVIL] = NEW(36) HelpDude;
	Dudes[HELPDUDE_EVIL]->Init(true, NULL);

	LHReleasedFile goodFile;
	goodFile.SetName(good_file);
	LHReleasedFile evilFile;
	evilFile.SetName(evil_file);
	if (goodFile.Open(LH_FILE_READ_ONLY))
	{
		return -1;
	}
	Dudes[HELPDUDE_GOOD]->Load(&goodFile, audio_system);
	goodFile.Close();
	if (evilFile.Open(LH_FILE_READ_ONLY))
	{
		return -1;
	}
	Dudes[HELPDUDE_EVIL]->Load(&evilFile, audio_system);
	evilFile.Close();

	Dudes[HELPDUDE_GOOD]->TalkDepth *= HELPDUDE_TALK_DEPTH_SCALE;
	Dudes[HELPDUDE_EVIL]->TalkDepth *= HELPDUDE_TALK_DEPTH_SCALE;
	LH3DRender::RegisterFinishFrameCallback(HELPDUDE_CONTROL_FINISH_PRIORITY, false, DrawTrailCallbackStub, this);
	LH3DRender::RegisterFinishFrameCallback(HELPDUDE_CONTROL_FINISH_PRIORITY, true, DrawCallbackStub, this);
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		Visible[i] = false;
		Timer[i] = 0.0f;
		Dudes[i]->SetPos(GetHomePos((HELPDUDE_ENUM)i));
		Dudes[i]->Object->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	}
	FrontDude = 0;
	return 0;
}

void HelpDudeControl::Uninit()
{
	LH3DRender::RemoveFinishFrameCallback(DrawCallbackStub, this);
	LH3DRender::RemoveFinishFrameCallback(DrawTrailCallbackStub, this);
	delete Dudes[HELPDUDE_EVIL];
	delete Dudes[HELPDUDE_GOOD];
	Dudes[HELPDUDE_EVIL] = NULL;
	Dudes[HELPDUDE_GOOD] = NULL;
}

LHCoord HelpDudeControl::GetHomePos(HELPDUDE_ENUM dude)
{
	int width = LHSys::GetScreen().width;
	int height = LHSys::GetScreen().height;
	int x = (int)GetScreenX(Dudes[dude]);
	int y = (int)GetScreenY(Dudes[dude]);
	int bestDistance = 10000;

	LHCoord best(width, height);
	for (int i = 0; i < 4; i++)
	{
		LHCoord home = HelpDude::GetHomeIdx(i);
		int     distance = (home.x - x) * (home.x - x) + (home.y - y) * (home.y - y);
		if (i == 0 || distance < bestDistance)
		{
			bestDistance = distance;
			best = home;
		}
	}
	if (bestDistance >= HELPDUDE_HOME_DISTANCE_SQUARED)
	{
		return best;
	}
	if (dude == HELPDUDE_GOOD)
	{
		return LHCoord(width * 3 / 2, -(height / 2));
	}
	return LHCoord(-(width / 2), -(height / 2));
}

void __stdcall HelpDudeControl::DrawCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self && self->Updated)
	{
		self->DoDraw();
	}
}

void __stdcall HelpDudeControl::DrawTrailCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self)
	{
		self->DoDrawTrail();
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

void HelpDudeControl::DoDrawTrail()
{
	if (TrailMaterial == NULL)
	{
		TrailTexture = LH3DTexture::Create((void*)"data\\textures\\rainbow.raw", 0x41, 0, NULL);
		TrailMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA_ALPHA, TrailTexture);
		TrailMaterial->AlphaReference = 5;
		TrailMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		HelpDude* dude = Dudes[i];
		LHPoint   pos(dude->HoverX.CurrentValue, dude->HoverY.CurrentValue, dude->HoverZ.CurrentValue);
		dude->Trail.Update(pos, (float)LH3DTech::g_delta_time * HELPDUDE_TRAIL_TIME_SCALE);
		if (Visible[i] && dude->PointBlend == 0.0f)
		{
			dude->Trail.Draw(dude, TrailMaterial);
		}
	}
}

void HelpDudeControl::SetSoundBank(const LH_AudioBank* good_bank, const LH_AudioBank* evil_bank)
{
	if (AudioSystem && good_bank)
	{
		Dudes[HELPDUDE_GOOD]->SetSentenceBank(AudioSystem, (LH_AudioBank*)good_bank);
	}
	if (AudioSystem && evil_bank)
	{
		Dudes[HELPDUDE_EVIL]->SetSentenceBank(AudioSystem, (LH_AudioBank*)evil_bank);
	}
}

void HelpDudeControl::Talk(HELPDUDE_ENUM dude, int sample, int dont_interrupt)
{
	HelpDude* talker = Dudes[dude];
	float     offCentre = fabsf(talker->HoverX.CurrentValue) - 0.95f;
	int       delay = 0;
	if (!(offCentre < 0.0f))
	{
		float scaled = (offCentre + 1.0f) * 250.0f;
		delay = (int)(scaled <= 500.0f ? scaled : 500.0f);
	}
	talker->SaySentence(sample, dont_interrupt, delay);
	Talking[dude] = true;
}

void HelpDudeControl::Update(float time_inc, float fade_speed)
{
	FrontDude = 0;
	if (PointMode[HELPDUDE_GOOD])
	{
		FrontDude = 1;
	}
	if (PointMode[HELPDUDE_EVIL])
	{
		FrontDude |= 2;
	}
	if (Dudes[HELPDUDE_GOOD]->IsTalkingWithDelay())
	{
		FrontDude |= 1;
	}
	if (Dudes[HELPDUDE_EVIL]->IsTalkingWithDelay())
	{
		FrontDude |= 2;
	}
	if (FrontDude == 0 || FrontDude == 3)
	{
		FrontDude = fade_speed < 0.5f ? 0 : 1;
	}
	else
	{
		FrontDude--;
	}

	float blend = fade_speed - 0.5f;
	Dudes[HELPDUDE_GOOD]->SizeScale = (float)exp(blend * -0.5f) * HELPDUDE_SIZE_SCALE;
	Dudes[HELPDUDE_EVIL]->SizeScale = (float)exp(blend * 0.5f) * HELPDUDE_SIZE_SCALE;

	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		HelpDude* dude = Dudes[i];
		Timer[i] += time_inc;
		if (Visible[i] == 1)
		{
			if (Timer[i] > 1.0f && !dude->Smoking)
			{
				Visible[i] = false;
				dude->SetPos(GetHomePos((HELPDUDE_ENUM)i));
				dude->ResetLipSyncAnimList();
			}
			else if (!dude->Smoking)
			{
				dude->FlyTo2D(GetHomePos((HELPDUDE_ENUM)i), 1.0f, false);
			}
		}

		if (Visible[i])
		{
			if (PointMode[i] == HELPDUDE_POINT_3D)
			{
				dude->PointAt3D(PointPos[i], PointFlyTo[i], PointSideOffset[i], PointHeightOffset[i]);
			}
			else if (PointMode[i] == HELPDUDE_POINT_2D)
			{
				dude->PointAt2D(LHCoord((int)PointPos[i].x, (int)PointPos[i].y));
			}
			else if ((dude->State & HELPDUDESTATE_POINT) && !(dude->NextState & HELPDUDESTATE_CLING))
			{
				dude->SetState(HELPDUDESTATE_HOVER, false);
			}
			dude->SetHoverArea(i == 0 ? HELPDUDE_HOVER_X : -HELPDUDE_HOVER_X, 0.0f, 0.4f, 0.6f, 2.0f, 0);
			dude->OtherGuy = Dudes[i == 0];
			if (Talking[i])
			{
				dude->IsTalking();
			}
			dude->Update1(time_inc, FrontDude == i, 0.0f, true, true);
		}
		else if (dude->State != HELPDUDESTATE_HOVER)
		{
			dude->Update(time_inc, FrontDude == i, 0.0f, true, true);
		}
		else
		{
			dude->UpdateSaySentence();
		}
	}

	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		if (Visible[i])
		{
			bool talking = Talking[i] && Dudes[i]->IsTalking();
			bool busy = (FrontDude == i && PointMode[i]) || talking;
			bool faceCamera = talking || PointMode[i];
			Dudes[i]->ProcessLookAt(time_inc, busy, Visible[i == 0] != 0, faceCamera,
			                        HasLookPos[i] ? &LookPos[i] : NULL);
			Dudes[i]->Update2(time_inc, FrontDude == i, 0.0f, true, true);
		}
	}
}
