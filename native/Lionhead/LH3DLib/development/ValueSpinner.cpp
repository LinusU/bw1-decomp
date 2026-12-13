// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the floating numbers that rise from where the player did something.
#include <Black/ValueSpinner.h>

#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>

#include <wchar.h>

// BW1W120 00ed92e8 BW1M119 013241e8 (LHCombined Release)
ValueSpinner* ValueSpinner::first;

namespace
{
// How many seconds a spinner stays on screen.
const float VALUE_SPINNER_LIFETIME = 5.0f;
// How long before the end of its life a spinner starts to fade out, and the scale that maps the remaining seconds to
// the alpha range.
const float VALUE_SPINNER_ALPHA_PER_SECOND = 255.5f;
const float VALUE_SPINNER_TEXT_SIZE = 15.0f;
const float VALUE_SPINNER_SHADOW_OFFSET = 1.0f;
const float VALUE_SPINNER_SHADOW_DEPTH_BIAS = 0.1f;
const float VALUE_SPINNER_CLIP_BOTTOM = 4096.0f;
const int   VALUE_SPINNER_ALPHA_MAX = 255;
const int   VALUE_SPINNER_NUMBER_RADIX = 10;

// The glyphs drawn in front of the number, which show an icon in the game font.
const char16_t VALUE_SPINNER_ICON_BELIEF = 0x42;
const char16_t VALUE_SPINNER_ICON_PLAIN = 0x41;
const char16_t VALUE_SPINNER_SEPARATOR = 0x20;

// Colors of a gain and of a loss, for each kind of text.
const unsigned long VALUE_SPINNER_COLOR_GAIN = 0xff00a010;
const unsigned long VALUE_SPINNER_COLOR_LOSS = 0xffff0000;
const unsigned long VALUE_SPINNER_COLOR_PLAIN_GAIN = 0xffffffff;
const unsigned long VALUE_SPINNER_COLOR_PLAIN_LOSS = 0xff000000;

// The type 0 text is a number in the colors of a gain and a loss; type 1 is a plain white or black number.
enum
{
	VALUE_SPINNER_TEXT_TYPE_BELIEF = 0,
	VALUE_SPINNER_TEXT_TYPE_PLAIN = 1,
};
} // namespace

// BW1W120 00833a00 BW1M119 010c1f00 (LHCombined Release)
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

// BW1W120 00833a50 BW1M119 010c1de0 (LHCombined Release)
void ValueSpinner::Init(const LHPoint& position, int value, TEXTTYPE_ENUM type)
{
	Init(position, (float)value, type);
}

// BW1W120 00833ae0 BW1M119 010c1ca0 (LHCombined Release)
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

// BW1W120 00833cb0 BW1M119 01001120 (LHCombined Release)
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

// BW1W120 00833b90 BW1M119 0103e9e0 (LHCombined Release)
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
