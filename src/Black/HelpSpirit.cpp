#include "HelpSpirit.h"
#include <Black/Game.h>
#include <Black/HelpDudeControl.h>
#include <Black/HelpSpiritInfo.h>
#include <Black/HelpSystem.h>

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

// BW1W120 00d15ae8
HelpSpiritInfo HelpSpiritInfo::Infos[HELP_SPIRIT_TYPE_LAST];

// BW1W120 005c4a00 BW1M119 01355100
GBaseInfo* HelpSpiritInfo::GetBaseInfo(uint32_t& param_1)
{
	param_1 = HELP_SPIRIT_TYPE_LAST;
	return Infos;
}

// BW1W120 005c4a70 BW1M119 01354ff0
HelpSpiritInfo::~HelpSpiritInfo() {}

// BW1W120 005c4b10 BW1M119 01353a90
HelpSpirit::~HelpSpirit() {}

// BW1W120 005c4ef0 BW1M119 01354420
void HelpSpirit::Point(const LHPoint& point, bool32_t in_world)
{
	HELPDUDE_ENUM dude = GetDude(Type);
	GGame::g_game->help_system->DudeControl->MakeAppear(dude);
	GGame::g_game->help_system->DudeControl->SetPoint(dude, point, in_world, 8.0f, 5.0f);
	PointInWorld = in_world;
	PointObject = NULL;
}
