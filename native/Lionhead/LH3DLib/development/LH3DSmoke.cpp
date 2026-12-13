// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the mist object that upstream has not decompiled yet.
#include <math.h>
#include <string.h>

#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Lionhead/LH3DLib/development/LH3DBoundingBox.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSmoke.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>

// BW1W120 00e9a100 BW1M119 012d35ec (LHCombined Release)
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);
// BW1W120 00e9a110 BW1M119 012d35f8 (LHCombined Release)
LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
// BW1W120 00e9a124 BW1M119 012d35e8 (LHCombined Release)
float g_wind_hand_power;
// BW1W120 00e9a120 BW1M119 012d3604 (LHCombined Release)
LH3DMist* LH3DMist::g_first_mist;

namespace
{
enum
{
	MIST_FRAME_COUNT = 900,
	MIST_FRAME_DIVISOR = 20,
	MIST_FRAME_MASK = 0xf,
	MIST_FRAME_COLUMN_MASK = 0x7,
	MIST_FRAME_ROW_SHIFT = 3,
	MIST_FRAME_ROW_MASK = 0x7,
	MIST_START_ALPHA = 0x80,
	MIST_START_COLOUR = 0x80ffffff,
	MIST_FRAME_RANDOM_RANGE = 16,
	MIST_ANIMATED_MIN_LIGHT = 0xd2,
	MIST_DEFAULT_MIN_LIGHT = 0x5a,
	MIST_COLOUR_CHANNEL_MAX = 0xff,
};

const char  MIST_MESH_PATH[] = ".\\data\\Landscape\\mist.l3d";
const float MIST_START_RATIO = 3.0f;
const float MIST_FRAME_ADVANCE_PER_GAME_TIME = 0.2525f;
const float MIST_UV_CELL_SIZE = 0.125f;
const float MIST_UV_ROW_OFFSET = 0.25f;
const float MIST_BOUNDING_RADIUS_SCALE = 0.55f;
const float MIST_SUN_HEIGHT = 500000.0f;

// BW1W120 00e9a11c
LH3DMesh* MistMesh;

void SetMistAnimationFrame(LH3DMist* mist)
{
	mist->field_0x84 += (int)((float)LH3DTech::g_game_time_inc * MIST_FRAME_ADVANCE_PER_GAME_TIME);
	if (mist->field_0x84 > MIST_FRAME_COUNT)
	{
		mist->field_0x84 %= MIST_FRAME_COUNT;
	}
	int frame = (int)(mist->field_0x84 / MIST_FRAME_DIVISOR) & MIST_FRAME_MASK;
	int column = frame & MIST_FRAME_COLUMN_MASK;
	int row = (frame >> MIST_FRAME_ROW_SHIFT) & MIST_FRAME_ROW_MASK;
	mist->SetAnimatedUV((float)column * MIST_UV_CELL_SIZE, (float)row * MIST_UV_CELL_SIZE + MIST_UV_ROW_OFFSET);
}

bool IsMistOnScreen(LH3DMist* mist)
{
	LH3DBoundingBox box;
	memset(&box, 0, sizeof(box));
	box.DiagonalLength = mist->GetMesh()->BoundingBox.DiagonalLength * mist->Scale * MIST_BOUNDING_RADIUS_SCALE;
	return box.CheckRegionOnScreen(mist);
}
} // namespace

// BW1W120 007f9540 BW1M119 010b2f60 (LHCombined Release)
bool32_t LH3DMist::Close()
{
	if (MistMesh != NULL)
	{
		MistMesh->Release();
		MistMesh = NULL;
	}
	return true;
}

// BW1W120 007f9560 BW1M119 010b2e10 (LHCombined Release)
LH3DMist::LH3DMist()
{
	if (MistMesh == NULL)
	{
		uint32_t length;
		LHFileLength(MIST_MESH_PATH, &length);
		void* buffer = LH3DMem::Alloc(length);
		LHLoadData((char*)MIST_MESH_PATH, buffer, length, NULL);
		MistMesh = LH3DMesh::Create(buffer, true);
		LH3DMem::Free(buffer);
	}
	field_0x98 = 0;
	Flags = 0;
	field_0x84 = (int)Random(0.0f, (float)MIST_FRAME_RANDOM_RANGE) & MIST_FRAME_MASK;
	Scale = 1.0f;
	Ratio = MIST_START_RATIO;
	Alpha = MIST_START_ALPHA;
	next = g_first_mist;
	g_first_mist = this;
	LH3DMeshedObject::SetMesh(MistMesh, NULL, NULL);
	specular = 0;
	color = MIST_START_COLOUR;
}

// BW1W120 007fa890 BW1M119 inlined
LH3DMist::~LH3DMist()
{
	LH3DMist* previous = NULL;
	for (LH3DMist* mist = g_first_mist; mist != this; mist = mist->next)
	{
		previous = mist;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		g_first_mist = next;
	}
}

// BW1W120 007fa960 BW1M119 inlined
void LH3DMist::Release()
{
	delete this;
}

// BW1W120 007fa2f0 BW1M119 inlined
bool32_t LH3DMist::IsFootPrintOnTexture()
{
	return false;
}

// BW1W120 007fa7f0 BW1M119 inlined
void LH3DMist::AddDrawing()
{
	if (IsMistOnScreen(this))
	{
		float dx = matrix.GetPos().x - LH3DTech::g_camera.pos.x;
		float dy = matrix.GetPos().y - LH3DTech::g_camera.pos.y;
		float dz = matrix.GetPos().z - LH3DTech::g_camera.pos.z;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DMist::Draw, dx * dx + dy * dy + dz * dz,
		                                  0);
	}
}

// BW1W120 007fa790 BW1M119 inlined
bool32_t LH3DMist::DrawWithClipping()
{
	if (!IsMistOnScreen(this))
	{
		return false;
	}
	Draw();
	return true;
}

// BW1W120 007fa300 BW1M119 inlined
void LH3DMist::Draw()
{
	LH3DRender::SetMaterial(g_smoke_mat, 0);
	LH3DMaterial::g_b_force_double_sided = true;
	LH3DRender::SetDoUpdateMaterial(false);
	SetNeedClipping(true);
	memcpy(matrix.m, LH3DTech::g_mist.m, 9 * sizeof(float));
	float* axes = matrix.m;
	if (Flags & LH3D_MIST_FLAG_ANIMATED)
	{
		SetMistAnimationFrame(this);
		LHPoint to_camera(LH3DTech::g_camera.pos.x - matrix.GetPos().x, LH3DTech::g_camera.pos.y - matrix.GetPos().y,
		                  LH3DTech::g_camera.pos.z - matrix.GetPos().z);
		float   vertical = fabsf(to_camera.y * InverseSquareRoot(to_camera.x * to_camera.x + to_camera.y * to_camera.y +
		                                                         to_camera.z * to_camera.z));
		float   squash = (Ratio - 1.0f) * (1.0f - vertical) + 1.0f;
		for (int i = 0; i < 3; i++)
		{
			axes[i] *= Scale;
		}
		for (int i = 3; i < 9; i++)
		{
			axes[i] *= Scale / squash;
		}
		LHPoint saved_sun = LH3DTech::g_sun_light;
		LH3DTech::SetSun(LHPoint(0.0f, MIST_SUN_HEIGHT, 0.0f));
		LH3DPrimitive::MIN_LIGHT = MIST_ANIMATED_MIN_LIGHT;
		LH3DStaticObject::Draw();
		LH3DPrimitive::MIN_LIGHT = MIST_DEFAULT_MIN_LIGHT;
		LH3DTech::SetSun(saved_sun);
		LH3DMaterial::g_b_force_double_sided = false;
		LH3DRender::SetDoUpdateMaterial(true);
		return;
	}

	for (int i = 0; i < 9; i++)
	{
		axes[i] *= Scale;
	}
	SetMistAnimationFrame(this);
	LH3DColorWord saved_color = color;
	LH3DColorWord lit_color;
	LH3DIsland::GetColorAndSpecularWithFog(&matrix.GetPos(), &lit_color, &specular);
	uint32_t blended = saved_color & 0xff000000;
	for (int shift = 0; shift < 24; shift += 8)
	{
		uint32_t channel = ((lit_color >> shift) & MIST_COLOUR_CHANNEL_MAX) *
		                   ((saved_color >> shift) & MIST_COLOUR_CHANNEL_MAX) / MIST_COLOUR_CHANNEL_MAX;
		blended |= channel << shift;
	}
	color = blended;
	LH3DStaticObject::Draw();
	color = saved_color;
	LH3DMaterial::g_b_force_double_sided = false;
	LH3DRender::SetDoUpdateMaterial(true);
}

namespace
{
enum
{
	SMOKE_PUFF_COUNT = 10,
	SMOKE_STRUCT_SIZE = 0x110,
};

const float SMOKE_PUFF_SPACING = 0.5f;
// The wind of the hand blows on smoke closer than this to it (squared).
const float SMOKE_HAND_RANGE_SQUARED = 225.0f;
const float SMOKE_WIND_RANDOM_RANGE = 3.0f;
const float SMOKE_BURST_WIND_FALL = 3.0f;
const float SMOKE_BURST_VELOCITY_RANGE = 4.0f;
const float SMOKE_BURST_RISE_MIN = 3.0f;
const float SMOKE_MAX_TIME_STEP = 100.0f;
const float SMOKE_MILLISECONDS_TO_SECONDS = 0.001f;
// A puff's clock runs this fast against the time step and restarts after its lifetime.
const float    SMOKE_CLOCK_RATE = 255.0f;
const int      SMOKE_PUFF_LIFETIME = 900;
const float    SMOKE_ANGLE_SPEED = 0.765f;
const float    SMOKE_VELOCITY_GAIN = 1.5f;
const float    SMOKE_OFFSET_GAIN = 2.55f;
const int      SMOKE_FRAME_DIVISOR = 20;
const int      SMOKE_FRAME_MASK = 0xf;
const float    SMOKE_SIZE_GROWTH_TIME = 450.0f;
const float    SMOKE_SIZE_START = 0.5f;
const int      SMOKE_FADE_OUT_START = 225;
const int      SMOKE_FADE_OUT_DIVISOR = 675;
const int      SMOKE_FADE_IN_END = 100;
const int      SMOKE_MAX_ALPHA = 0x4f;
const float    SMOKE_PUFF_DELAY_STEP = 90.0f;
const float    SMOKE_PUFF_MAX_ANGLE = 3.14159274f;
const uint32_t SMOKE_START_COLOUR = 0xffffff;
const LHPoint  SMOKE_START_OFFSET(0.0f, 1.0f, 0.0f);
} // namespace

// BW1W120 007f8b60 BW1M119 010b32f0 (LHCombined Release)
LH3DSmoke* LH3DSmoke::Create(const LHPoint* position)
{
	LHPoint origin(0.0f, 0.0f, 0.0f);
	if (position != NULL)
	{
		origin = *position;
	}
	LH3DSmoke* smoke = (LH3DSmoke*)LH3DMem::Alloc(SMOKE_STRUCT_SIZE);
	if (smoke != NULL)
	{
		memset(smoke, 0, SMOKE_STRUCT_SIZE);
	}
	smoke->color = LH3DColor(SMOKE_START_COLOUR);
	smoke->sprite = LH3DSprite::Create(SMOKE_PUFF_COUNT, false);
	smoke->pos = origin;
	smoke->offset = SMOKE_START_OFFSET;
	smoke->PuffGrowth = 1.0f;
	for (int i = 0; i < SMOKE_PUFF_COUNT; i++)
	{
		LH3DSprite* puff = &smoke->sprite[i];
		puff->pos.x = 0.0f;
		puff->pos.z = 0.0f;
		puff->pos.y = (float)i * SMOKE_PUFF_SPACING;
		puff->pos.x += origin.x;
		puff->pos.y += origin.y;
		puff->pos.z += origin.z;
		puff->Flags &= ~LH3D_SPRITE_FRAME_MASK;
		smoke->PuffFinished[i] = 1;
		smoke->PuffTime[i] = (int)((float)i * SMOKE_PUFF_DELAY_STEP);
		smoke->PuffAngle[i] = Random(0.0f, SMOKE_PUFF_MAX_ANGLE);
		smoke->PuffSpinsForward[i] = (uint8_t)(int)Random(0.0f, 1.0f) & 1;
		smoke->PuffVelocity[i] = LHPoint(0.0f, 0.0f, 0.0f);
	}
	smoke->State = LH3D_SMOKE_STATE_EMITTING;
	smoke->material = g_smoke_mat;
	return smoke;
}

// BW1W120 007f8d30 BW1M119 0100e790 (LHCombined Release)
void LH3DSmoke::AddDrawing()
{
	if (State != LH3D_SMOKE_STATE_FINISHED)
	{
		float dx = pos.x - LH3DTech::g_camera.pos.x;
		float dy = pos.y - LH3DTech::g_camera.pos.y;
		float dz = pos.z - LH3DTech::g_camera.pos.z;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DSmoke::Draw,
		                                  dx * dx + dy * dy + dz * dz, 0);
	}
}

// BW1W120 007f8e00 BW1M119 01019840 (LHCombined Release)
void LH3DSmoke::Draw()
{
	LHPoint wind(0.0f, 0.0f, 0.0f);
	if (!Calm)
	{
		float dx = g_pos_hand.x - pos.x;
		float dy = g_pos_hand.y - pos.y;
		float dz = g_pos_hand.z - pos.z;
		if (dx * dx + dy * dy + dz * dz < SMOKE_HAND_RANGE_SQUARED && g_wind_hand_power > 1.0f)
		{
			wind = g_wind_hand;
		}
		else
		{
			float z = Random(-SMOKE_WIND_RANDOM_RANGE, SMOKE_WIND_RANDOM_RANGE);
			float x = Random(-SMOKE_WIND_RANDOM_RANGE, SMOKE_WIND_RANDOM_RANGE);
			wind = LHPoint(x, 0.0f, z);
		}
	}
	if (Burst)
	{
		wind.y -= SMOKE_BURST_WIND_FALL;
	}

	float time_step = (float)LH3DTech::g_game_time_inc * SMOKE_MILLISECONDS_TO_SECONDS;
	if (time_step > SMOKE_MAX_TIME_STEP)
	{
		time_step = SMOKE_MAX_TIME_STEP;
	}
	bool  fading = State == LH3D_SMOKE_STATE_FADING;
	int   clock_step = (int)(time_step * SMOKE_CLOCK_RATE);
	float angle_step = time_step * SMOKE_ANGLE_SPEED;
	LH3DRender::SetMaterial(material, 0);

	int drawn = 0;
	for (int i = 0; i < SMOKE_PUFF_COUNT; i++)
	{
		LH3DSprite* puff = &sprite[i];
		PuffTime[i] += clock_step;
		PuffAngle[i] += PuffSpinsForward[i] ? angle_step : -angle_step;

		float step = time_step;
		if (PuffTime[i] > SMOKE_PUFF_LIFETIME)
		{
			puff->pos = pos;
			if (PuffTime[i] > SMOKE_PUFF_LIFETIME)
			{
				PuffTime[i] %= SMOKE_PUFF_LIFETIME;
			}
			PuffFinished[i] = fading;
			if (Burst)
			{
				float z = Random(-SMOKE_BURST_VELOCITY_RANGE, SMOKE_BURST_VELOCITY_RANGE);
				float y = Random(SMOKE_BURST_RISE_MIN, SMOKE_BURST_VELOCITY_RANGE);
				float x = Random(-SMOKE_BURST_VELOCITY_RANGE, SMOKE_BURST_VELOCITY_RANGE);
				PuffVelocity[i] = LHPoint(x, y, z);
			}
			else
			{
				PuffVelocity[i] = LHPoint(0.0f, 0.0f, 0.0f);
			}
			step = (float)PuffTime[i] / SMOKE_CLOCK_RATE;
		}

		LHPoint previous_velocity = PuffVelocity[i];
		PuffVelocity[i] = previous_velocity + wind * (step * SMOKE_VELOCITY_GAIN);
		puff->pos = puff->pos + (previous_velocity + PuffVelocity[i]) * (step * 0.5f);
		puff->pos = puff->pos + offset * (step * SMOKE_OFFSET_GAIN);

		puff->SetOffset((PuffTime[i] / SMOKE_FRAME_DIVISOR) & SMOKE_FRAME_MASK);
		puff->SetSize(((float)PuffTime[i] / SMOKE_SIZE_GROWTH_TIME + SMOKE_SIZE_START) * PuffGrowth);

		int alpha = SMOKE_MAX_ALPHA;
		if (PuffTime[i] > SMOKE_FADE_OUT_START)
		{
			alpha += (SMOKE_FADE_OUT_START - PuffTime[i]) * SMOKE_MAX_ALPHA / SMOKE_FADE_OUT_DIVISOR;
		}
		else if (Burst && PuffTime[i] < SMOKE_FADE_IN_END)
		{
			alpha = PuffTime[i] * SMOKE_MAX_ALPHA / SMOKE_FADE_IN_END;
		}
		puff->colour = LH3DColor((alpha << 24) | color.GetColor());
		puff->SetRotation(PuffAngle[i]);
		if (!PuffFinished[i])
		{
			puff->Draw();
			drawn++;
		}
	}
	if (fading && drawn == 0)
	{
		State = LH3D_SMOKE_STATE_FINISHED;
	}
}

// BW1W120 007f8d10 BW1M119 010b3290 (LHCombined Release)
void LH3DSmoke::Release()
{
	sprite->Release();
	LH3DMem::Free(this);
}
