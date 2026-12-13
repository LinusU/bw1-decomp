// Native, non-matching implementations of the FragMesh functions that upstream has not decompiled yet.
#include <Black/ViscousLiquid.h>

// BW1W120 007f70e0 BW1M119 0110fa40
FragMesh::~FragMesh()
{
	for (uint32_t i = 0; i < count; i++)
	{
		FragPrimitive* primitive = primitives[i];
		if (primitive != NULL)
		{
			delete primitive->triangle;
			delete primitive;
		}
	}
	delete primitives;
}
