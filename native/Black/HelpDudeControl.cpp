#include <Black/HelpDudeControl.h>

#include <math.h>   /* For exp, fabsf */
#include <string.h> /* For memset */

#include <Black/Game.h>
#include <Black/HelpSpirit.h>
#include <Black/HelpTextSamples.h>
#include <Black/Rand.h>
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
	int x = (int)GetPosX(dude);
	int y = (int)GetPosY(dude);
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

float HelpDudeControl::GetPosX(HELPDUDE_ENUM dude)
{
	return (float)(LHSys::GetScreen().width >> 1) * (Dudes[dude]->HoverX.CurrentValue + 1.0f);
}

float HelpDudeControl::GetPosY(HELPDUDE_ENUM dude)
{
	return Dudes[dude]->HoverY.CurrentValue * (float)(LHSys::GetScreen().width >> 1) +
	       (float)(LHSys::GetScreen().height >> 1);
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
		Timer[dude] = 0.0f;
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	float halfWidth = (float)(LHSys::GetScreen().width >> 1);
	if (x == 0.0f && y == 0.0f)
	{
		y = 0.0f;
		x = dude == HELPDUDE_GOOD ? 1.0f : -1.0f;
	}
	else
	{
		x = x / halfWidth - 1.0f;
		y = (y - (float)(LHSys::GetScreen().height >> 1)) / halfWidth;
	}
	Dudes[dude]->SetCling(x, y, jump);
}

void HelpDudeControl::PlayAnimAtPos(HELPDUDE_ENUM dude, float x, float y, ANIMLIST anim, float speed)
{
	if (Visible[dude] == 0)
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
	float halfWidth = (float)(LHSys::GetScreen().width >> 1);
	float halfHeight = (float)(LHSys::GetScreen().height >> 1);
	Dudes[dude]->PlayAnimAtPos((x - halfWidth) / halfWidth, (y - halfHeight) / halfWidth, anim, speed);
}

void HelpDudeControl::FlyToPos(HELPDUDE_ENUM dude, float x, float y)
{
	if (Visible[dude] != 0)
	{
		Dudes[dude]->FlyTo2D(LHCoord((int)x, (int)y), 1.0f, true);
	}
}

bool32_t HelpDudeControl::IsHome(HELPDUDE_ENUM dude)
{
	return Visible[dude] == 0 || Visible[dude] == 1;
}

void HelpDudeControl::MakeAppear(HELPDUDE_ENUM dude)
{
	HelpDude* appearing = Dudes[dude];
	int       width = LHSys::GetScreen().width;
	int       height = LHSys::GetScreen().height;
	appearing->TargetVisibility = 1.0f;
	if (Visible[dude] == 0 || Visible[dude] == 1)
	{
		Visible[dude] = 2;
		Timer[dude] = 0.0f;
		appearing->SetPos(GetHomePos(dude));
		int x = GRand::LocalRand(width / 2) + width / 4;
		int y = GRand::LocalRand(height / 2) + height / 4;
		appearing->FlyTo2D(LHCoord(x, y), 1.0f, true);
		appearing->SetEmotion(0, 1.0f);
	}
	else if (Visible[dude] == 3)
	{
		int x = GRand::LocalRand(width / 3) + width / 3;
		int y = GRand::LocalRand(height / 3) + height / 3;
		appearing->FlyTo2D(LHCoord(x, y), 1.0f, true);
		appearing->SetEmotion(0, 1.0f);
	}
	appearing->ResetTrail();
}

void HelpDudeControl::EmitDude(HELPDUDE_ENUM dude)
{
	HelpDude* emitted = Dudes[dude];
	int       width = LHSys::GetScreen().width;
	int       height = LHSys::GetScreen().height;
	LHCoord   pos(dude == HELPDUDE_GOOD ? width / 4 : width * 3 / 4, height / 2);
	if (Visible[dude] == 0 || Visible[dude] == 1)
	{
		Visible[dude] = 2;
		Timer[dude] = 0.0f;
		emitted->SetPos(pos);
		emitted->Visibility = 0.0f;
		emitted->TriggerSmoke();
		emitted->TargetVisibility = 1.0f;
		emitted->SetEmotion(0, 1.0f);
		emitted->PointBlend = 0.0f;
		emitted->FlyToPoint = 0.0f;
	}
	else if (Visible[dude] == 3)
	{
		emitted->FlyTo2D(pos, 1.0f, true);
		emitted->SetEmotion(0, 1.0f);
		emitted->PointBlend = 0.0f;
		emitted->FlyToPoint = 0.0f;
	}
	emitted->ResetTrail();
}

void HelpDudeControl::MakeDisappear(HELPDUDE_ENUM dude)
{
	if (Visible[dude] != 0 && Visible[dude] != 1)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->TriggerSmoke();
		Dudes[dude]->TargetVisibility = 0.0f;
		Visible[dude] = 1;
		Timer[dude] = 0.0f;
	}
}

void HelpDudeControl::SendHome(HELPDUDE_ENUM dude)
{
	if (Visible[dude] != 0 && Visible[dude] != 1)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->FlyTo2D(GetHomePos(dude), 1.0f, false);
		Visible[dude] = 1;
		Timer[dude] = 0.0f;
	}
}

void HelpDudeControl::InterruptTalking(HELPDUDE_ENUM dude, int force_comment)
{
	if (!Talking[dude] || !Dudes[dude]->IsTalking() || InterruptCough[dude])
	{
		return;
	}
	HELP_SPIRIT_TYPE type = (HELP_SPIRIT_TYPE)(dude + 1);
	uint32_t         text;
	bool             comment;
	if (!force_comment && GRand::LocalRand(2) == 0)
	{
		text = HelpSpirit::GetInterruptCough(type);
		comment = false;
	}
	else
	{
		text = HelpSpirit::GetBitterInterruptComment(type);
		comment = true;
	}
	if (text >= sizeof(HelpTextSamples) / sizeof(HelpTextSamples[0]))
	{
		text = 0;
	}
	uint32_t sample = HelpTextSamples[text].Sample;
	DontTalk(dude);
	if (!GGame::g_game->IsInCitadel() && Dudes[dude]->GetTalkedPercentage() < 0.9)
	{
		Talk(dude, sample, 0);
		InterruptCough[dude] = comment;
	}
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHPoint& pos, int fly_to, float side_offset,
                               float height_offset)
{
	PointMode[dude] = HELPDUDE_POINT_3D;
	PointPos[dude] = pos;
	PointFlyTo[dude] = fly_to == 1;
	PointSideOffset[dude] = side_offset;
	PointHeightOffset[dude] = height_offset;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHCoord& pos)
{
	PointMode[dude] = HELPDUDE_POINT_2D;
	PointPos[dude].x = (float)pos.x;
	PointPos[dude].y = (float)pos.y;
	PointFlyTo[dude] = false;
}

void HelpDudeControl::ClearPoint(HELPDUDE_ENUM dude)
{
	PointMode[dude] = HELPDUDE_POINT_NONE;
}

void HelpDudeControl::SetLookPoint(HELPDUDE_ENUM dude, const LHPoint& pos)
{
	HasLookPos[dude] = true;
	LookPos[dude] = pos;
}

void HelpDudeControl::ClearLookPoint(HELPDUDE_ENUM dude)
{
	HasLookPos[dude] = false;
}
