#include "HelpSpirit.h"

#include "Game.h"
#include "Game3DObject.h"
#include "HelpDudeControl.h"
#include "HelpSystem.h"

#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For NEW */

HelpSpirit* HelpSpirit::Create(const MapCoords& coords, HelpSystem* help_system, HELP_SPIRIT_TYPE type)
{
	HelpSpirit* spirit = NEW(26) HelpSpirit(coords, type);
	if (spirit != NULL)
	{
		HelpDudeControl* dudeControl = help_system->DudeControl;
		spirit->Game3dObject = (Game3DObject*)dudeControl->Dudes[GetDudeType(type)]->DrawObject;
	}
	return spirit;
}

void HelpSpirit::Eject(bool32_t appear)
{
	LookObject = NULL;
	PointObject = NULL;
	if (appear)
	{
		GGame::g_game->help_system->DudeControl->EmitDude(GetDudeType());
	}
	else
	{
		GGame::g_game->help_system->DudeControl->MakeAppear(GetDudeType());
	}
}

void HelpSpirit::InterruptTalking(bool32_t disappear)
{
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->InterruptTalking(GetDudeType(), disappear);
}

void HelpSpirit::Cling(float x, float y)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->ClingDude(dude, x * LHSys::TheSystem.screen.width,
	                                                   y * LHSys::TheSystem.screen.height);
}

void HelpSpirit::Fly(float x, float y)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->FlyToPos(dude, x * LHSys::TheSystem.screen.width,
	                                                  y * LHSys::TheSystem.screen.height);
}

void HelpSpirit::Home(bool32_t disappear)
{
	PointObject = NULL;
	LookObject = NULL;
	if (disappear)
	{
		GGame::g_game->help_system->DudeControl->MakeDisappear(GetDudeType());
	}
	else
	{
		GGame::g_game->help_system->DudeControl->SendHome(GetDudeType());
	}
}

HELPDUDE_ENUM HelpSpirit::GetDudeType(HELP_SPIRIT_TYPE type)
{
	return type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}

uint32_t HelpSpirit::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t HelpSpirit::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

void HelpSpirit::ClearPointing()
{
	PointObject = NULL;
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->ClearPoint(GetDudeType());
}

void HelpSpirit::ClearLooking()
{
	LookObject = NULL;
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->ClearLookPoint(GetDudeType());
}

HELPDUDE_ENUM HelpSpirit::GetDudeType() const
{
	return Type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}
