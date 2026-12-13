// Native, non-matching implementations of the inner camera functions that upstream has not decompiled yet.
#include <Black/InnerCamera.h>

// BW1W120 007974c0 BW1M119 015420d0
InnerCamera::~InnerCamera()
{
	Close();
}
