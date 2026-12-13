// Native, non-matching implementations of the TextConversion functions that upstream has not decompiled yet.
#include <Black/TextConversion.h>

// BW1W120 00735980 BW1M119 0115d5f0
TextConversion::~TextConversion()
{
	delete Narrow;
	delete Wide;
}
