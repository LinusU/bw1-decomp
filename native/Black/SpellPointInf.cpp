// Native implementation of the mana path sprite particle target, which upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/SpellPointInf.h>

// BW1W120 0069ac10 BW1M119 014304b0
SpellPointInf::SpellPointInf(const LHPoint& from, float speed, const LHPoint& to, unsigned long colour)
{
	Colour = colour;
	To = to;
	From = from;
	Speed = speed;
}
