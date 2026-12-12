// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/HelpSpritesGuidance.h>

// BW1W120 00980188 BW1M119 01699580
extern const float DestroyBuildingGuidanceFraction = 0.4f;

// BW1W120 00d99bd8
GHelpSpritesGuidance GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LAST];
