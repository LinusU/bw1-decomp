#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MagicShieldInfo.h"
#include "MagicStormAndTornadoInfo.h"
#include "SpellShield.h"
#include "SpellStormAndTornado.h"

#define SPELL_SHIELD_ALLOCATION_LINE            14
#define SPELL_STORM_AND_TORNADO_ALLOCATION_LINE 0x17

// BW1W120 005fba70 BW1M119 013b6b20
Spell* GMagicShieldInfo::AllocSpell(GameThing* caster) const
{
	return NEW(SPELL_SHIELD_ALLOCATION_LINE) SpellShield(MagicType, caster);
}

// BW1W120 005fbab0 BW1M119 013b6a40
Spell* GMagicStormAndTornadoInfo::AllocSpell(GameThing* caster) const
{
	return NEW(SPELL_STORM_AND_TORNADO_ALLOCATION_LINE) SpellStormAndTornado(MagicType, caster);
}
