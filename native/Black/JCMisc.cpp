// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Intro.h>
#include <Black/PlayerSymbol.h>

// BW1W120 00d19cb4 BW1M119 null
PetitNavire* PetitNavire::Current;

// BW1W120 00d19c38
LH3DTexture* PlayerSymbol::TattooTexture;
// BW1W120 00d19c3c
LH3DTexture* PlayerSymbol::SymbolsTexture;
