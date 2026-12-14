// Native, non-matching implementations of the GMagicResourceInfo functions that upstream has not decompiled yet.
#include <Black/MagicResourceInfo.h>

#include <Black/Object.h>
#include <Black/SpellResource.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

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
