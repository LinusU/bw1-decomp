#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "LandAlignement.h"
#include <math.h>
#include <stdint.h>
#include <Lionhead/LH3DLib/development/DynamicLightAndShadow.h>
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include "Audio.h"
#include "GameInfo.h"
#include "Global.h"
#include "Rand.h"

float GLandAlignement::VisualTime = 12.0f;
float GLandAlignement::DaySpeed = 0.02f;
float GLandAlignement::NightSpeed = 0.05f;

float GLandAlignement::Overcast;

enum
{
	SKY_COLOUR_COUNT = 3,
	SKY_COLOUR_CHANNEL_MAX = 0xff,
	SKY_COLOUR_LIFT_BASE = 0x2300,
	SKY_COLOUR_LIFT_SLOPE = 70,

	CLOUD_MAX_COUNT = 200,
	CLOUD_FIXED_COUNT = 2,
	CLOUD_RANDOM_ALPHA_SCALE = 255,
	CLOUD_FIXED_ALPHA = 0xc0,
	CLOUD_SHADOW_SIZE = 40,
};

const float ALIGNMENT_RANGE = 2.0f;
const float ALIGNMENT_STEP_SCALE = 0.1f;
const float GAME_TIME_TO_SECONDS = 0.01f;
const float HOURS_PER_DAY = 24.0f;
const float HALF_DAY = 12.0f;
const float TIME_LIMIT = 1000.0f;
const float TIME_TRANSITION_DAY_WINDOW_START = 3.0f;
const float CLOUD_DRIFT_PER_GAME_TIME = 70.0f * 0.001f;
const float CLOUD_WRAP_LIMIT = 8000.0f;
const float CLOUD_FADE_LIMIT = 6000.0f;
const float CLOUD_FADE_SCALE = 0.1275f;
const float CLOUD_WIND_ANGLE = 3.0f * 3.14159265f / 4.0f;
const float CLOUD_ORIGIN = 1280.0f;
const float CLOUD_MIN_HEIGHT = 300.0f;
const float CLOUD_MAX_HEIGHT = 500.0f;
const float CLOUD_DEPTH_LIMIT = 5000.0f;
const float CLOUD_BIG_SCALE = 300.0f;
const float CLOUD_BIG_RATIO = 20.0f;
const char  CLOUD_SHADOW_MAP[] = ".\\Data\\Textures\\sclouds.raw";

struct Cloud
{
	float     x;
	float     y;
	float     z;
	uint32_t  field_0xc;
	LH3DMist* mist;
};

// BW1W120 00bf3378
static float CurrentAlignment = 1.0f;
// BW1W120 00bf3384
static float TargetTime = 12.0f;
// BW1W120 00bf3388
static float TimeSpeed = 2.5f;
// BW1W120 00bf3394
static float AlignmentSpeed = 0.1f;
// BW1W120 00bf3398
static uint32_t SkyColour = 0xffffffff;
// BW1W120 00bf339c
static uint32_t SkyColours[SKY_COLOUR_COUNT] = {0x00ffffff, 0xc8ffffff, 0xffaaa066};
// BW1W120 00bf33a8
static uint32_t CloudCount = 70;
// BW1W120 00bf33ac
static float CloudWindCos = 1.0f;
// BW1W120 00d1a27c
static float CloudWindSin;
// BW1W120 00d1a25c
static uint8_t* CloudShadowMap;
// BW1W120 00d1a264
static bool32_t Opened;
// BW1W120 00d1a268
static float TransitionTimeLeft;
// BW1W120 00d1a270
static Cloud* Clouds;
// BW1W120 00d1a274
static uint32_t CloudAllocatedCount;
// BW1W120 00d1a278
static uint32_t CloudDrawnCount;

// BW1W120 005e1ce0
static float __stdcall RandomBetween(float min, float max)
{
	return GAME_FLOAT_RAND(50, max - min) + min;
}

// BW1W120 005e1de0
static void UpdateSkyColour()
{
	int      index = (int)CurrentAlignment;
	uint32_t fraction = (uint32_t)(int)((CurrentAlignment - (float)index) * 256.0f);
	int      next = index + 1 > SKY_COLOUR_COUNT - 1 ? SKY_COLOUR_COUNT - 1 : index + 1;
	uint32_t from = SkyColours[index];
	uint32_t to = SkyColours[next];

	uint32_t alpha = ((((to >> 24) - (from >> 24)) * fraction) & 0xff00) << 16;
	alpha = (alpha + (from & 0xff000000)) & 0xff000000;
	uint32_t red = ((((to & 0xff0000) - (from & 0xff0000)) * fraction) >> 8) + (from & 0xffff0000);
	red &= 0xff0000;
	uint32_t green = ((((to & 0xff00) - (from & 0xff00)) * fraction) >> 8) + (from & 0xffffff00);
	green &= 0xff00;
	uint32_t blue = ((((to & 0xff) - (from & 0xff)) * fraction) >> 8) + from;
	blue &= 0xff;
	uint32_t lerped = alpha | red | green | blue;

	uint32_t ambient = LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS];
	uint32_t lit = lerped & 0xff000000;
	lit |= ((((lerped >> 16) & 0xff) * ((ambient >> 16) & 0xff)) >> 8) << 16;
	lit |= ((((lerped >> 8) & 0xff) * ((ambient >> 8) & 0xff)) >> 8) << 8;
	lit |= (((lerped & 0xff) * (ambient & 0xff)) >> 8);

	uint32_t lifted_red = ((0x23000000u - SKY_COLOUR_LIFT_SLOPE * (lit & 0xff0000)) >> 8) + (lit & 0xffff0000);
	uint32_t lifted_green = ((0x230000u - SKY_COLOUR_LIFT_SLOPE * (lit & 0xff00)) >> 8) + (lit & 0xffffff00);
	uint32_t lifted_blue = ((0x2300u - SKY_COLOUR_LIFT_SLOPE * (lit & 0xff)) >> 8) + lit;
	SkyColour = (lifted_red & 0xff0000) | (lifted_green & 0xff00) | (lifted_blue & 0xff) | (lit & 0xff000000);
}

// BW1W120 005e23f0
static void OpenClouds()
{
	if (CloudCount > CLOUD_MAX_COUNT)
	{
		CloudCount = CLOUD_MAX_COUNT;
	}
	CloudAllocatedCount = CloudCount;
	CloudDrawnCount = CloudCount;
	Clouds = (Cloud*)LH3DMem::Alloc(CloudCount * sizeof(Cloud));
	for (uint32_t i = 0; i < CloudCount; i++)
	{
		Clouds[i].x = Random(-CLOUD_WRAP_LIMIT, CLOUD_WRAP_LIMIT);
		Clouds[i].y = Random(CLOUD_MIN_HEIGHT, CLOUD_MAX_HEIGHT);
		Clouds[i].z = Random(-CLOUD_DEPTH_LIMIT, CLOUD_DEPTH_LIMIT);
		LH3DMist* mist = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		Clouds[i].mist = mist;
		mist->Scale = Random(13.0f, 50.0f);
		mist->SetColorSpecular(0xffffffff, 0);
		mist->Ratio = Random(2.5f, 5.0f);
		mist->Flags |= LH3D_MIST_FLAG_ANIMATED;
		mist->SetDynamicLighting(true);
	}
	CloudWindCos = (float)cos(CLOUD_WIND_ANGLE);
	CloudWindSin = (float)sin(CLOUD_WIND_ANGLE);
	uint32_t length;
	LHFileLength(CLOUD_SHADOW_MAP, &length);
	CloudShadowMap = (uint8_t*)LH3DMem::Alloc(length);
	LHLoadData((char*)CLOUD_SHADOW_MAP, CloudShadowMap, length, NULL);
}

// BW1W120 005e2550
static void CloseClouds()
{
	if (Clouds != NULL)
	{
		for (uint32_t i = 0; i < CloudCount; i++)
		{
			Clouds[i].mist->Release();
		}
		LH3DMem::Free(Clouds);
		Clouds = NULL;
	}
	if (CloudShadowMap != NULL)
	{
		LH3DMem::Free(CloudShadowMap);
		CloudShadowMap = NULL;
	}
}

// BW1W120 00bf337c
float GLandAlignement::TargetAlignement = 1.0f;

// BW1W120 005e1d10 BW1M119 0137f5a0
void GLandAlignement::Open(unsigned long seed)
{
	OpenClouds();
	if (Opened)
	{
		return;
	}
	Opened = true;
	LH3DSky::Init(VisualTime, CurrentAlignment * 0.5f);
	LH3DStorm::g_randcallback = RandomBetween;
	GGameInfo::Info.Reset();
	GGameInfo::Info.SetVisualTimeScale(1.0f);
	GGameInfo::Info.SetVisualTimeCycle(GGameInfo::DefaultVisualTimeCycle[0], GGameInfo::DefaultVisualTimeCycle[1],
	                                   GGameInfo::DefaultVisualTimeCycle[2]);
	GGameInfo::Info.ForceVisualTime(LH3DSky::OldSkoolTime2Time(12.0f));
	UpdateSkyColour();
}

// BW1W120 005e1db0 BW1M119 0137f490
void GLandAlignement::Close()
{
	CloseClouds();
	if (Opened)
	{
		Opened = false;
		LH3DSky::Close();
	}
}

// BW1W120 005e1fe0 BW1M119 01085950
void GLandAlignement::UpdateTime(float time_increment, float delta_time)
{
	if (TransitionTimeLeft == 0.0f)
	{
		TimeSpeed = 2.5f;
		float night_weight = LH3DSky::Time2SkyType(VisualTime);
		SetTime(VisualTime + time_increment * ((NightSpeed - DaySpeed) * night_weight * 0.5f + DaySpeed), 0.0f);
	}
	else if (VisualTime == TargetTime)
	{
		TransitionTimeLeft = 0.0f;
	}

	float target = TargetTime;
	if (VisualTime - target > HALF_DAY)
	{
		target += HOURS_PER_DAY;
	}
	if (VisualTime - target < -HALF_DAY)
	{
		target -= HOURS_PER_DAY;
	}
	if (target < VisualTime)
	{
		VisualTime -= TimeSpeed * delta_time;
		if (VisualTime < target)
		{
			VisualTime = target;
		}
	}
	else if (target > VisualTime)
	{
		VisualTime += TimeSpeed * delta_time;
		if (VisualTime > target)
		{
			VisualTime = target;
		}
	}

	while (VisualTime >= HOURS_PER_DAY)
	{
		VisualTime -= HOURS_PER_DAY;
	}
	while (VisualTime < 0.0f)
	{
		VisualTime += HOURS_PER_DAY;
	}
}

// BW1W120 005e2160 BW1M119 01085eb0
void GLandAlignement::DrawSky()
{
	float step = (float)LH3DTech::g_game_time_inc * GAME_TIME_TO_SECONDS * AlignmentSpeed;
	if (TargetAlignement < CurrentAlignment)
	{
		CurrentAlignment -= step;
		if (CurrentAlignment < TargetAlignement)
		{
			CurrentAlignment = TargetAlignement;
		}
	}
	else if (TargetAlignement > CurrentAlignment)
	{
		CurrentAlignment += step;
		if (CurrentAlignment > TargetAlignement)
		{
			CurrentAlignment = TargetAlignement;
		}
	}
	UpdateSkyColour();
	LH3DSky::overcast = Overcast;
	LH3DSky::evil = CurrentAlignment;
	LH3DAtmos::alignment = 1.0f - CurrentAlignment * 0.5f;
	LH3DSky::SetTime(VisualTime);
	LH3DSky::Update();
	LH3DSky::Draw();
}

// BW1W120 005e2240 BW1M119 0108e880
void __stdcall GLandAlignement::SetAlignement(float alignment)
{
	if (alignment < 0.0f)
	{
		alignment = 0.0f;
	}
	else if (alignment > 1.0f)
	{
		alignment = 1.0f;
	}
	TargetAlignement = (1.0f - alignment) * 2.0f;
	GGlobal::Global.audio->Alignment = ALIGNMENT_RANGE - TargetAlignement - 1.0f;
}

// BW1W120 005e22a0 BW1M119 0137f040
void __stdcall GLandAlignement::ForceTime(float time)
{
	TransitionTimeLeft = 0.0f;
	SetTime(time, 0.0f);
	VisualTime = TargetTime;
	LH3DSky::ForceTime(TargetTime);
	UpdateSkyColour();
}

// BW1W120 005e22e0 BW1M119 01085b20
void __stdcall GLandAlignement::SetTime(float time, float speed)
{
	if (time < -TIME_LIMIT || time > TIME_LIMIT)
	{
		time = 0.0f;
	}
	else
	{
		while (time < 0.0f)
		{
			time += HOURS_PER_DAY;
		}
		while (time >= HOURS_PER_DAY)
		{
			time -= HOURS_PER_DAY;
		}
	}
	TargetTime = time;
	if (speed != 0.0f)
	{
		float distance = fabsf(VisualTime - time);
		TransitionTimeLeft = speed;
		if (distance > HALF_DAY)
		{
			distance -= HOURS_PER_DAY;
		}
		TimeSpeed = fabsf(distance) / speed;
	}
	LH3DMesh::g_window_state = LH3DSky::Time2OldSkoolTime(time) > 0.0 || time >= TIME_TRANSITION_DAY_WINDOW_START;
}

// BW1W120 005e25c0 BW1M119 01043a80
void CloudInSky::Draw()
{
	if (!LH3DLevelOfDetail::g_b_draw_clouds || Clouds == NULL)
	{
		return;
	}
	for (uint32_t i = 0; i < CloudDrawnCount; i++)
	{
		Cloud& cloud = Clouds[i];
		cloud.x += (float)LH3DTech::g_game_time_inc * CLOUD_DRIFT_PER_GAME_TIME;
		float    x = cloud.x;
		uint32_t fade = CLOUD_RANDOM_ALPHA_SCALE;
		if (x > CLOUD_WRAP_LIMIT)
		{
			float shifted = x + CLOUD_WRAP_LIMIT;
			x = shifted - (float)(int)(shifted * (1.0f / (2.0f * CLOUD_WRAP_LIMIT))) * 2.0f * CLOUD_WRAP_LIMIT -
			    CLOUD_WRAP_LIMIT;
		}
		if (x < -CLOUD_FADE_LIMIT)
		{
			fade = (uint32_t)((x + CLOUD_WRAP_LIMIT) * CLOUD_FADE_SCALE + 0.5f);
		}
		else if (x > CLOUD_FADE_LIMIT)
		{
			fade = (uint32_t)((CLOUD_WRAP_LIMIT - x) * CLOUD_FADE_SCALE + 0.5f);
		}
		if (i < CLOUD_FIXED_COUNT)
		{
			fade = CLOUD_FIXED_ALPHA;
			x = i == 0 ? CLOUD_WRAP_LIMIT : -CLOUD_WRAP_LIMIT;
			cloud.mist->Scale = CLOUD_BIG_SCALE;
			cloud.mist->Ratio = CLOUD_BIG_RATIO;
			cloud.y = CLOUD_MAX_HEIGHT;
			cloud.z = 0.0f;
		}
		cloud.x = x;
		uint32_t alpha = ((SkyColour >> 24) * fade) / CLOUD_RANDOM_ALPHA_SCALE;
		cloud.mist->SetColorSpecular((SkyColour & 0xffffff) | (alpha << 24), 0);
		LHPoint position;
		position.x = x * CloudWindCos + CLOUD_ORIGIN - cloud.z * CloudWindSin;
		position.y = 0.0f;
		position.z = x * CloudWindSin + cloud.z * CloudWindCos + CLOUD_ORIGIN;
		cloud.mist->SetPosition(position.x, cloud.y, position.z);
		if (alpha != 0)
		{
			if (LH3DLevelOfDetail::g_b_draw_clouds_shadow)
			{
				DynamicLightAndShadow::AddLight(&position, CloudShadowMap, CLOUD_SHADOW_SIZE, false,
				                                (float)alpha * (1.0f / (float)CLOUD_RANDOM_ALPHA_SCALE),
				                                DynamicLightAndShadow::LIGHT_TYPE_SHADOW, false);
			}
			cloud.mist->AddDrawing();
		}
	}
}
