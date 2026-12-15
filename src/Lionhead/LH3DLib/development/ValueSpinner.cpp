#include <Lionhead/LH3DLib/development/ValueSpinner.h>
#include "Black/ValueSpinner.h"
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <wchar.h>

namespace
{
const float VALUE_SPINNER_LIFETIME = 5.0f;
const float VALUE_SPINNER_ALPHA_PER_SECOND = 255.5f;
const float VALUE_SPINNER_TEXT_SIZE = 15.0f;
const float VALUE_SPINNER_SHADOW_OFFSET = 1.0f;
const float VALUE_SPINNER_SHADOW_DEPTH_BIAS = 0.1f;
const float VALUE_SPINNER_CLIP_BOTTOM = 4096.0f;
const int   VALUE_SPINNER_ALPHA_MAX = 255;
const int   VALUE_SPINNER_NUMBER_RADIX = 10;

const char16_t VALUE_SPINNER_ICON_BELIEF = 0x42;
const char16_t VALUE_SPINNER_ICON_PLAIN = 0x41;
const char16_t VALUE_SPINNER_SEPARATOR = 0x20;

const unsigned long VALUE_SPINNER_COLOR_GAIN = 0xff00a010;
const unsigned long VALUE_SPINNER_COLOR_LOSS = 0xffff0000;
const unsigned long VALUE_SPINNER_COLOR_PLAIN_GAIN = 0xffffffff;
const unsigned long VALUE_SPINNER_COLOR_PLAIN_LOSS = 0xff000000;

enum
{
	VALUE_SPINNER_TEXT_TYPE_BELIEF = 0,
	VALUE_SPINNER_TEXT_TYPE_PLAIN = 1,
};
} // namespace

void ValueSpinner::Init(const LHPoint& position, char16_t* new_text, const LH3DColor& new_color)
{
	point = position;
	field_0x18 = VALUE_SPINNER_LIFETIME;
	color = new_color;
	if (new_text != text)
	{
		wcscpy((wchar_t*)text, (wchar_t*)new_text);
	}
}

void ValueSpinner::Init(const LHPoint& position, int value, TEXTTYPE_ENUM type)
{
	Init(position, (float)value, type);
}

void ValueSpinner::Init(const LHPoint& position, float value, TEXTTYPE_ENUM type)
{
	LH3DColor number_color;
	switch (type)
	{
	case VALUE_SPINNER_TEXT_TYPE_BELIEF:
		number_color = LH3DColor(value >= 0.0f ? VALUE_SPINNER_COLOR_GAIN : VALUE_SPINNER_COLOR_LOSS);
		text[0] = VALUE_SPINNER_ICON_BELIEF;
		break;
	case VALUE_SPINNER_TEXT_TYPE_PLAIN:
		number_color = LH3DColor(value >= 0.0f ? VALUE_SPINNER_COLOR_PLAIN_GAIN : VALUE_SPINNER_COLOR_PLAIN_LOSS);
		text[0] = VALUE_SPINNER_ICON_PLAIN;
		break;
	default:
		number_color = LH3DColor(VALUE_SPINNER_COLOR_PLAIN_GAIN);
		text[0] = (char16_t)type;
		break;
	}
	text[1] = VALUE_SPINNER_SEPARATOR;
	text[2] = 0;
	_itow((int)value, (wchar_t*)&text[2], VALUE_SPINNER_NUMBER_RADIX);
	Init(position, text, number_color);
}

void ValueSpinner::Draw()
{
	int   x;
	int   y;
	float depth;
	if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) != 2)
	{
		return;
	}
	GatheringText* font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	wchar_t*       string = (wchar_t*)text;
	int            length = (int)wcslen(string);
	float          width = font->GetStringWidth(string, length, VALUE_SPINNER_TEXT_SIZE);
	int            alpha = (int)(field_0x18 * VALUE_SPINNER_ALPHA_PER_SECOND);
	if (alpha > VALUE_SPINNER_ALPHA_MAX)
	{
		alpha = VALUE_SPINNER_ALPHA_MAX;
	}
	else if (alpha <= 0)
	{
		return;
	}
	color.a = (uint8_t)alpha;
	LH3DColor shadow_color(0, 0, 0, (uint8_t)alpha);
	font->DrawTextRaw(string, length, x - width - VALUE_SPINNER_SHADOW_OFFSET, y + VALUE_SPINNER_SHADOW_OFFSET,
	                  depth + VALUE_SPINNER_SHADOW_DEPTH_BIAS, VALUE_SPINNER_TEXT_SIZE, &shadow_color, true, NULL, 0.0f,
	                  VALUE_SPINNER_CLIP_BOTTOM);
	font->DrawTextRaw(string, length, x - width, y, depth, VALUE_SPINNER_TEXT_SIZE, &color, true, NULL, 0.0f,
	                  VALUE_SPINNER_CLIP_BOTTOM);
}

ValueSpinner* ValueSpinner::Update(float time)
{
	UpdatePosition(time);
	field_0x18 -= time;
	if (field_0x18 < 0.0f)
	{
		delete this;
		return NULL;
	}
	return this;
}
