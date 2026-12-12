// Native implementation of the interface message buffer that upstream has not decompiled yet.
#include <Black/InterfaceMessageBuffer.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE 308

// BW1W120 005ce2a0 BW1M119 01370590
GInterfaceMessageBuffer::~GInterfaceMessageBuffer()
{
	FreeMsgBuffer();
}

// BW1W120 005d9e80 BW1M119 01370430
void GInterfaceMessageBuffer::Init(unsigned short capacity)
{
	if (Messages == NULL)
	{
		Messages = NEW(INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE) GInterfaceMessage[capacity]();
		Capacity = capacity;
	}
	Count = 0;
}

// BW1W120 005d9f10 BW1M119 0109e1e0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	slot.Position = *position;
	return true;
}
