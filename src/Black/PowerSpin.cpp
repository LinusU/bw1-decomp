#include "PowerSpin.h"
#include <math.h>
#include <string.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define POWER_SPIN_OPAQUE             0xff

#define POWER_SPIN_DEFAULT_SPACING    0.2f

#define POWER_SPIN_SPAWN_RATE         20.0f

#define POWER_SPIN_CAMERA_BLEND_TIME  1.0f

#define POWER_SPIN_HELD_SPACING_FALL  0.5f

#define POWER_SPIN_HELD_AXIS_Y        2

#define POWER_SPIN_FREE_AXIS_Y        1

#define POWER_SPIN_FREE_SPACING       0.8f

#define POWER_SPIN_HELD_HALF_DEPTH    0.5f

#define POWER_SPIN_SCALE_WAVE_SPEED   0.1f

#define POWER_SPIN_SCALE_WAVE_SIZE    0.5

#define POWER_SPIN_SCALE_BASE         1.3

#define POWER_SPIN_ANGLE_ACCELERATION 1.4f

#define POWER_SPIN_FADE_START         3.0f

#define POWER_SPIN_FADE_SPEED         256.0f

#define POWER_SPIN_LIFETIME           4.8f

#define POWER_SPIN_PARALLEL_LIMIT     0.01

#define POWER_SPIN_TEXT_SIZE          0.8f

#define POWER_SPIN_CHARACTER_COUNT    1

// TODO: Original BSS is currently included in the preceding Pot split.
PowerSpinRunner* PowerSpinRunner::First;

// BW1W120 0066f730 BW1M119 01127980
PowerSpinRunner* PowerSpinRunner::Create(wchar_t* text, const LHPoint& position, const LH3DColor& colour, bool held)
{
	PowerSpinRunner* runner = NEW(20) PowerSpinRunner();
	runner->Init(text, position);
	runner->Held = held;
	runner->Colour = colour;
	return held ? runner : NULL;
}

// BW1W120 0066f790 BW1M119 011278d0
void PowerSpinRunner::Init(wchar_t* text, const LHPoint& pos)
{
	Target = pos;
	PowerSpin::Init(text, pos, LHPoint(0.0f, -1.0f, 0.0f), 0.0f, 0.0f, 0);
	Time = 0.0f;
}

// BW1W120 0066f800 BW1M119 011277f0
PowerSpinRunner::PowerSpinRunner()
{
	Next = First;
	First = this;
}

// BW1W120 0066f840 BW1M119 01127720
PowerSpinRunner::~PowerSpinRunner()
{
	if (First == this)
	{
		First = Next;
		return;
	}
	for (PowerSpinRunner* runner = First; runner != NULL && runner->Next != NULL; runner = runner->Next)
	{
		if (runner->Next == this)
		{
			runner->Next = Next;
			return;
		}
	}
}

// BW1W120 0066f890 BW1M119 01127260
PowerSpinRunner* PowerSpinRunner::Update(LHMatrix matrix, float time)
{
	Time += time;
	if (Held)
	{
		LHPoint forward = matrix.GetVectorZ();
		LHPoint position = matrix.GetPos() - forward * POWER_SPIN_HELD_HALF_DEPTH;
		LHPoint direction = forward;
		if (Time < POWER_SPIN_CAMERA_BLEND_TIME)
		{
			LHPoint camera = *LH3DTech::GetCameraPosition();
			LHPoint view = *LH3DTech::GetCameraTarget() - camera;
			view.Normalise();
			float remaining = 1.0f - Time * Time;
			position += (camera - position) * remaining;
			direction += (view - direction) * remaining;
		}
		Spacing = 1.0f - Time * POWER_SPIN_HELD_SPACING_FALL;
		if (Spacing < 0.0f)
		{
			Spacing = 0.0f;
		}
		AxisX = 0;
		AxisY = POWER_SPIN_HELD_AXIS_Y;
		PowerSpin::Update(
			position, direction,
			(float)(sin(Time * POWER_SPIN_SCALE_WAVE_SPEED) * POWER_SPIN_SCALE_WAVE_SIZE + POWER_SPIN_SCALE_BASE), Time,
			POWER_SPIN_OPAQUE, time * POWER_SPIN_SPAWN_RATE);
		return this;
	}
	AxisX = 0;
	AxisY = POWER_SPIN_FREE_AXIS_Y;
	Spacing = POWER_SPIN_FREE_SPACING;
	int alpha = POWER_SPIN_OPAQUE;
	if (Time > POWER_SPIN_FADE_START)
	{
		alpha = (int)(POWER_SPIN_OPAQUE - (Time - POWER_SPIN_FADE_START) * POWER_SPIN_FADE_SPEED);
		if (alpha < 0)
		{
			alpha = 0;
		}
	}
	PowerSpin::Update(
		Target + LHPoint(0.0f, Time * Time * Time, 0.0f), LHPoint(0.0f, -1.0f, 0.0f),
		Time * (float)(sin(Time * POWER_SPIN_SCALE_WAVE_SPEED) * POWER_SPIN_SCALE_WAVE_SIZE + POWER_SPIN_SCALE_BASE),
		Time * Time * POWER_SPIN_ANGLE_ACCELERATION, alpha, time * POWER_SPIN_SPAWN_RATE);
	if (Time > POWER_SPIN_LIFETIME)
	{
		delete this;
		return NULL;
	}
	return this;
}

// BW1W120 0066fcb0 BW1M119 01127140
void PowerSpin::Init(wchar_t* text, const LHPoint& pos, const LHPoint& direction, float scale, float angle, int alpha)
{
	wcscpy(Text, text);
	Length = wcslen(Text);
	AxisY = POWER_SPIN_HELD_AXIS_Y;
	Spacing = POWER_SPIN_DEFAULT_SPACING;
	Colour = LH3DColor(0xffffffff);
	Head = 1;
	Count = 1;
	Accumulator = 0.0f;
	AxisX = 0;
	Position = pos;
	Trail[0].Alpha = alpha;
	Trail[0].Scale = scale;
	Trail[0].Position = Position;
	Trail[0].Direction = direction;
	Trail[0].Angle = angle;
}

// BW1W120 0066fd80 BW1M119 01127000
void PowerSpin::Update(const LHPoint& pos, const LHPoint& direction, float scale, float angle, int alpha, float time)
{
	Accumulator += time;
	while (Accumulator >= 1.0f)
	{
		Accumulator -= 1.0f;
		Position = pos;
		PowerSpinPos& entry = Trail[Head];
		entry.Scale = scale;
		entry.Angle = angle;
		entry.Position = Position;
		entry.Direction = direction;
		entry.Alpha = alpha;
		Head = (Head + 1) & (POWER_SPIN_TRAIL_LENGTH - 1);
		if (Count < POWER_SPIN_TRAIL_LENGTH)
		{
			Count++;
		}
	}
}

// BW1W120 0066fe80 BW1M119 011268e0
void PowerSpin::Draw()
{
	static GatheringText* font = NULL;

	float angleStep = TWO_PI / Length;
	for (int i = 0; i < Length; i++)
	{
		if (Text[i] == L' ')
		{
			continue;
		}
		float history = (float)(Head - 2) + Accumulator - (float)i * Spacing;
		if (history <= (float)(Head - Count))
		{
			continue;
		}
		while (history < 0.0f)
		{
			history += POWER_SPIN_TRAIL_LENGTH;
		}
		int           index = (int)history;
		float         blend = history - (float)index;
		PowerSpinPos& from = Trail[index];
		PowerSpinPos& to = Trail[(index + 1) & (POWER_SPIN_TRAIL_LENGTH - 1)];
		float         scale = from.Scale + (to.Scale - from.Scale) * blend;
		float         angle = from.Angle + (to.Angle - from.Angle) * blend - (float)i * angleStep;
		LHPoint       position = from.Position + (to.Position - from.Position) * blend;
		LHPoint       direction = from.Direction + (to.Direction - from.Direction) * blend;
		int           alpha = (int)((float)(to.Alpha - from.Alpha) * blend + (float)from.Alpha);

		direction.Normalise();
		LHPoint reference(1.0f, 0.0f, 0.0f);
		if (fabs(direction.y) < POWER_SPIN_PARALLEL_LIMIT && fabs(direction.z) < POWER_SPIN_PARALLEL_LIMIT)
		{
			reference = LHPoint(0.0f, 0.0f, 1.0f);
		}
		LHPoint right = reference ^ direction;
		right.Normalise();
		LHPoint up;
		if (AxisY == POWER_SPIN_HELD_AXIS_Y)
		{
			up = direction ^ right;
		}
		else
		{
			up = right ^ direction;
		}

		LHPoint across = right * (float)cos(angle) + up * (float)sin(angle);
		LHPoint along = up * (float)cos(angle) - right * (float)sin(angle);
		position -= across * scale;

		if (font == NULL)
		{
			font = GatheringText::GetGameFont(GAME_FONT_DEFAULT);
		}
		int   screenX;
		int   screenY;
		float depth;
		if (!LH3DTech::ProjectPoint(&position, &screenX, &screenY, &depth))
		{
			continue;
		}
		LHMatrix matrix;
		matrix._11 = along.x;
		matrix._12 = along.y;
		matrix._13 = along.z;
		matrix._21 = direction.x;
		matrix._22 = direction.y;
		matrix._23 = direction.z;
		matrix._31 = across.x;
		matrix._32 = across.y;
		matrix._33 = across.z;
		matrix._41 = position.x;
		matrix._42 = position.y;
		matrix._43 = position.z;
		if (alpha <= 0)
		{
			alpha = 0;
		}
		else if (alpha >= POWER_SPIN_OPAQUE)
		{
			alpha = POWER_SPIN_OPAQUE;
		}
		Colour.a = alpha;
		font->DrawTextRawOriented(matrix, AxisX, AxisY, &Text[i], POWER_SPIN_CHARACTER_COUNT, 0.0f, 0.0f, 0.0f,
		                          scale * POWER_SPIN_TEXT_SIZE, 1.0f, &Colour, true, NULL);
	}
}
