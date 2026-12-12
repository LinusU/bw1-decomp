// Native, non-matching implementations of the FireFly functions that upstream has not decompiled yet.
#include <Black/FireFly.h>

float FireFly::SpellRewardProbabilities[MAGIC_TYPE_LAST];
float FireFly::SpellRewardCumulativeProbabilities[MAGIC_TYPE_LAST];

// BW1W120 0052b630 BW1M119 010dc9e0
void FireFly::SetSpellRewardProbability(MAGIC_TYPE type, float probability)
{
	if (type < 0 || type >= MAGIC_TYPE_LAST)
	{
		return;
	}
	SpellRewardProbabilities[type] = probability;
	float total = 0.0f;
	for (int index = 0; index < MAGIC_TYPE_LAST; index++)
	{
		total += SpellRewardProbabilities[index];
		SpellRewardCumulativeProbabilities[index] = total;
	}
}
