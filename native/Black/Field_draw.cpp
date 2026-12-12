#include <Black/Field.h>
#include <Black/FieldTypeInfo.h>
#include <Black/FireEffect.h>
#include <Black/Game3DObject.h>
#include <Black/PotInfo.h>
#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <string.h>

#define FIELD_DRAW_MIN_RIPENESS_RATIO 0.375f
#define FIELD_DRAW_SWAY_ANGLES        16
#define FIELD_DRAW_SWAY_SCALE         1.75f
#define FIELD_DRAW_FADE_OUT_START     -1.8f
#define FIELD_DRAW_FADE_OUT_HOLD      -0.8f
#define FIELD_DRAW_MAX_SNOW_LEVEL     0x40
#define FIELD_DRAW_SNOW_LEVEL_SCALE   0x40
#define FIELD_DRAW_ZOOM_TIME          1.0f
#define FIELD_DRAW_MILLISECONDS       0.001f

// Defined in Tree.cpp.
extern float SwayX[];
extern float SwayZ[];

// BW1W120 00ccf050
static LH3DColor FieldRipeColor(0xff, 0xff, 0xff, 0xff);
// BW1W120 00ccf054
static LH3DColor FieldGrowingColor(0x79, 0x91, 0x19, 0xff);
// BW1W120 00ccf058
static LH3DColor FieldSeedlingColor(0xaa, 0xd4, 0x43, 0xff);

// BW1W120 005284c0
static LH3DColor BlendColor(int amount, LH3DColor* from, LH3DColor* to)
{
	LH3DColor result;
	result.b = (uint8_t)((from->b * (255 - amount) + to->b * amount) / 255);
	result.g = (uint8_t)((from->g * (255 - amount) + to->g * amount) / 255);
	result.r = (uint8_t)((from->r * (255 - amount) + to->r * amount) / 255);
	result.a = 0xff;
	return result;
}

static uint32_t ModulateFieldColor(uint32_t a, uint32_t b)
{
	return ((((a >> 24) * (b >> 24)) >> 8) << 24) | (((((a >> 16) & 0xff) * ((b >> 16) & 0xff)) >> 8) << 16) |
	       (((((a >> 8) & 0xff) * ((b >> 8) & 0xff)) >> 8) << 8) | (((a & 0xff) * (b & 0xff)) >> 8);
}

// BW1W120 00528570 BW1M119 01039a50
void Field::Draw()
{
	float ripenessForGrowth;
	memcpy(&ripenessForGrowth, &type_info->field_0x120, sizeof(ripenessForGrowth));
	if (ripenessForGrowth * FIELD_DRAW_MIN_RIPENESS_RATIO > Ripeness)
		return;
	if ((float)GPotInfo::GetInfo()[POT_INFO_HAND_FOOD].StartMultiPickupAmount > FoodAmount)
		return;

	field_0xe4 = 0.0f;
	float missingFood = 1.0f - FoodAmount / type_info->MaxFood;
	field_0xe4 = -missingFood;

	LH3DColor color = FieldRipeColor;
	float     savedX = 0.0f;
	float     savedZ = 0.0f;
	bool      swayed = false;
	if (Ripeness < ripenessForGrowth)
	{
		color = BlendColor((int)(missingFood * 255.0f), &FieldGrowingColor, &FieldSeedlingColor);
	}
	else if (Ripeness < type_info->RipenessForFood)
	{
		color = BlendColor(
			(int)((Ripeness - ripenessForGrowth) / (type_info->RipenessForFood - ripenessForGrowth) * 255.0f),
			&FieldGrowingColor, &FieldRipeColor);
	}
	else
	{
		savedX = Game3dObject->matrix._21;
		savedZ = Game3dObject->matrix._23;
		swayed = true;
		uint32_t angleIndex = (uint32_t)((uintptr_t)this >> 16) & (FIELD_DRAW_SWAY_ANGLES - 1);
		Game3dObject->matrix._21 = GetScale() * SwayX[angleIndex] * FIELD_DRAW_SWAY_SCALE;
		Game3dObject->matrix._23 = GetScale() * SwayZ[angleIndex] * FIELD_DRAW_SWAY_SCALE;
	}

	GrowthZoomer.SetDestinationWithSpeedAndTime(field_0xe4, 0.0f, FIELD_DRAW_ZOOM_TIME);
	GrowthZoomer.Update(LH3DTech::GetGameTimeInc() * FIELD_DRAW_MILLISECONDS);

	float         zoom = GrowthZoomer.GetCurrentValue();
	Game3DObject* object = Game3dObject;
	float         savedY = object->matrix._42;
	if (zoom < FIELD_DRAW_FADE_OUT_START)
	{
		object->SetDrawWithGlobalAlpha(true);
		uint32_t alpha = (uint32_t)(int)(((zoom - FIELD_DRAW_FADE_OUT_START) * 2.0f + 1.0f) * 255.0f) & 0xff;
		object->color = (object->color & LH3D_COLOR_RGB_MASK) | (alpha << 24);
		zoom = FIELD_DRAW_FADE_OUT_HOLD;
	}
	object = Game3dObject;
	object->matrix._42 += object->scale * object->GetMesh()->GetBoundingBox().size.y * zoom * 2.0f;
	object->SnowLevelScale = FIELD_DRAW_SNOW_LEVEL_SCALE;
	object->MaxSnowLevel = FIELD_DRAW_MAX_SNOW_LEVEL;

	object = Game3dObject;
	FireEffect* fire = GetFireEffect();
	if (fire != NULL)
	{
		uint32_t charing = fire->GetFireEffectCharingColor();
		uint32_t specular = fire->GetFireEffectSpecularColor();
		object->CombineColorFromPos(ModulateFieldColor(charing, color.GetColor()), specular);
		object->AddForDrawing(this);
		DrawFireEffect();
	}
	else
	{
		object->CombineColorFromPos(color.GetColor(), 0);
		object->AddForDrawing(this);
	}

	Game3dObject->matrix._42 = savedY;
	if (swayed)
	{
		Game3dObject->matrix._21 = savedX;
		Game3dObject->matrix._23 = savedZ;
	}
}
