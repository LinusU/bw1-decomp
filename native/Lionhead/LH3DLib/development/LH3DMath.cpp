// Native, non-matching implementations of functions from LH3DMath.cpp's split that upstream has not
// decompiled yet. Delete each one once upstream provides it.
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h>

// Approximate 1/sqrt(x): the exponent is negated and halved directly in the float's bits, the mantissa
// comes from the 128 entry lookup table made by LH3DMath::MakeInverseSqrtLookupTable, and one Newton-Raphson
// step refines the result.
// BW1W120 00841170 BW1M119 010d50e0 (LHCombined Release)
float __cdecl InverseSquareRoot(float x)
{
	uint32_t bits;
	memcpy(&bits, &x, sizeof(bits));

	uint32_t exponent = ((bits >> 23) & 0xff) << 22;
	uint32_t table_entry = (*LH3DMath::g_inverse_sqrt_lookup_table)[(bits >> 17) & 0x7f];
	uint32_t guess_bits = ((0x5f000000u - exponent) & 0xff800000u) | (table_entry << 15);

	float guess;
	memcpy(&guess, &guess_bits, sizeof(guess));
	return (3.0f - x * guess * guess) * guess * 0.5f;
}
