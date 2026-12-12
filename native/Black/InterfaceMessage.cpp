// Native implementation of the interface message buffer that upstream has not decompiled yet.
#include <Black/Interface.h>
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

// BW1W120 005d9fb0 BW1M119 0109e0a0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	return true;
}

// Only the mouse movement carries a screen position; the others are the buttons.
static bool MessageHasHandler(INTERFACE_MESSAGE_TYPES message)
{
	return message < INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED;
}

static bool MessageCarriesPosition(INTERFACE_MESSAGE_TYPES message)
{
	return message == INTERFACE_MESSAGE_TYPES_0;
}

// BW1W120 005d9d80 BW1M119 010042e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message, LHCoord* position)
{
	if (MessageHasHandler(message))
	{
		if (!MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide, position);
	}
	return true;
}

// BW1W120 005d9dd0 BW1M119 0109e2e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message)
{
	if (MessageHasHandler(message))
	{
		if (MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide);
	}
	return true;
}
