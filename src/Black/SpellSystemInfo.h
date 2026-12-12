#ifndef BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H
#define BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GSpellSystemInfo : public GBaseInfo
{
public:
	uint32_t PreviousSpellGesture;
	uint32_t SpellGesture;
	uint32_t AlternateSpellGesture;
	uint8_t  field_0x1c[0xc];
	uint32_t SpecialMoveGesture;
	uint32_t field_0x2c;
	uint32_t LeashGesture;
	uint8_t  field_0x34[0x18];

	// Override methods

	// BW1W120 0072ae00 BW1M119 015366a0
	virtual ~GSpellSystemInfo();
	// BW1W120 0072adb0 BW1M119 01536740
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// Static data

	// BW1W120 00da0560
	static GSpellSystemInfo Infos[SPELL_SYSTEM_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 01074fa0
	static GSpellSystemInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in SpellSeedInfo.h.
	INFO_DATA_BLOCK(PreviousSpellGesture, field_0x34)
	INFO_ROOT_LOADERS(21, "SpellSeedInfo.h")
};

#endif /* BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H */
