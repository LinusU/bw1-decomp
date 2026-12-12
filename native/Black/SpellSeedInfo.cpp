// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <chlasm/Enum.h> /* For SPELL_SYSTEM_INFO_LAST */

#include <Black/SpellSystemInfo.h>

// BW1W120 00da0560
GSpellSystemInfo GSpellSystemInfo::Infos[SPELL_SYSTEM_INFO_LAST];
