// Native, non-matching implementations of GMagicHand functions that upstream has not decompiled yet.
#include <Black/MagicHand.h>

// BW1W120 005faf00 BW1M119 013b5640
GMagicHand::GMagicHand()
{
	HasObjectInHand = false;
	ObjectInHand = NULL;
}

// BW1W120 005fb040 BW1M119 01077ae0
Object* GMagicHand::GetObjectFromHand() const
{
	return HasObjectInHand ? ObjectInHand : NULL;
}
