#include "HelpSpirit.h"
#include <Black/Game.h>
#include <Black/HelpDudeControl.h>

uint32_t HelpSpirit::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t HelpSpirit::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

// BW1W120 005c5250 BW1M119 inlined
static HELPDUDE_ENUM GetDude(HELP_SPIRIT_TYPE type)
{
	return type != HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_EVIL : HELPDUDE_GOOD;
}
