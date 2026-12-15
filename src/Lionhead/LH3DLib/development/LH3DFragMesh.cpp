#include "Black/ViscousLiquid.h"
#include <stddef.h> /* For NULL */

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
