// Native, non-matching implementations of GVirtualInfluence functions that upstream has not decompiled yet.
#include <string.h>

#include <Black/InterfaceStatus.h>
#include <Black/VirtualInfluence.h>

// BW1W120 0076cca0 BW1M119 011628d0
GVirtualInfluence::GVirtualInfluence(GInterfaceStatus* status)
{
	field_0x8 = 0;
	field_0xc = 0;
	field_0x10 = 0;
	field_0x14 = 0;
	field_0x18 = 0;
	field_0x1c = 0;
	field_0x20 = 0;
	field_0x24 = NULL;
	field_0x28 = 0;
	field_0x48 = 0;
	field_0x4c = 0;
	field_0x50 = 0;
	InterfaceStatus = status;
	field_0x34 = 10.0f;
	Disabled = false;
	field_0x30 = 1.0f;
	field_0x40 = 1.0f;
	field_0x3c = 0;
}
