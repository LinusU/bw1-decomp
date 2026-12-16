#include "OOSDebug.h"

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>

// BW1W120 00d443b8
static LHLinkedList<void*> UnusedList0;
// BW1W120 00d443a8
static LHLinkedList<void*> UnusedList1;

char*         OOSDebug::Buffer;
unsigned long OOSDebug::BufferSize;

unsigned long OOSDebug::GetOverallChecksum()
{
	unsigned long checksum = 0;
	char          index = 0;
	for (unsigned long i = 0; i < BufferSize; i++)
		checksum += Buffer[i] * (++index | 0x10);
	return checksum;
}
