// Native, non-matching implementations of LHSpriteList functions that upstream has not decompiled yet.
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHText.h>

// BW1W120 007ee540 BW1M119 011547c0
int LHSpriteList::FreeSpriteList(int keepPixelData)
{
	if (Count == 0 || Sprites == NULL)
	{
		return LH_ERROR;
	}
	if (!keepPixelData)
	{
		for (int i = 0; i < Count; i++)
		{
			if (Sprites[i].PixelData != NULL)
			{
				LHSys::TheSystem.mem.Free(Sprites[i].PixelData);
			}
		}
	}
	Count = 0;
	LHSys::TheSystem.mem.Free(Sprites);
	return LH_OK;
}
