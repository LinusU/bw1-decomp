#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MagicResourceInfo.h"
#include "Object.h"
#include "SpellResource.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include "MagicWaterInfo.h"
#include "SpellWater.h"

#define MAGIC_RESOURCE_SPELL_ALLOCATION_LINE 21

// BW1W120 005fac00 BW1M119 013b4750
bool32_t GMagicResourceInfo::CanCast(Object* object, GameThing* caster) const
{
	return GMagicObjectInfo::CanCast(object->Pos, caster);
}

// BW1W120 005fac20 BW1M119 013b4650
Spell* GMagicResourceInfo::AllocSpell(GameThing* caster) const
{
	return NEW(MAGIC_RESOURCE_SPELL_ALLOCATION_LINE) SpellResource(MagicType, caster);
}

#define MAGIC_WATER_SPELL_ALLOCATION_LINE 29
#define MAGIC_WATER_CONE_RADIUS           6.0f
#define MAGIC_WATER_CONE_RADIUS_POWER_UP  12.0f
#define MAGIC_WATER_CONE_RADIUS_DEFAULT   1.0f
#define MAGIC_WATER_SPLASH_SCALE          2.0f
#define MAGIC_WATER_SPLASH_SCALE_POWER_UP 4.0f
#define MAGIC_WATER_SPLASH_SCALE_DEFAULT  1.0f
#define MAGIC_WATER_RIPPLE_EVERY_SECONDS  0.1f

// BW1W120 005fac70 BW1M119 013b4520
Spell* GMagicWaterInfo::AllocSpell(GameThing* caster) const
{
	return NEW(MAGIC_WATER_SPELL_ALLOCATION_LINE) SpellWater(MagicType, caster);
}

// BW1W120 005face0 BW1M119 013b4440
float GMagicWaterInfo::GetConeRadius() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return MAGIC_WATER_CONE_RADIUS;
	case MAGIC_TYPE_WATER_PU_ONE:
		return MAGIC_WATER_CONE_RADIUS_POWER_UP;
	default:
		return MAGIC_WATER_CONE_RADIUS_DEFAULT;
	}
}

// BW1W120 005facc0 BW1M119 013b44b0
float GMagicWaterInfo::GetSplashScale() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return MAGIC_WATER_SPLASH_SCALE;
	case MAGIC_TYPE_WATER_PU_ONE:
		return MAGIC_WATER_SPLASH_SCALE_POWER_UP;
	default:
		return MAGIC_WATER_SPLASH_SCALE_DEFAULT;
	}
}

// BW1W120 005fad00 BW1M119 013b43f0
float GMagicWaterInfo::GetRippleEvery() const
{
	return MAGIC_WATER_RIPPLE_EVERY_SECONDS;
}
