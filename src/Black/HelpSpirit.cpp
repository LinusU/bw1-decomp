#include "HelpSpirit.h"

#include "Game.h"
#include "Game3DObject.h"
#include "HelpDudeControl.h"
#include "HelpSpiritInfo.h" /* For class HelpSpiritInfo */
#include "HelpSystem.h"
#include "Landscape.h" /* For GLandscape */
#include "Rand.h"      /* For struct GRand */

#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For NEW */

// BW1W120 005c4aa0 BW1M119 01354e40
HelpSpirit::HelpSpirit(const MapCoords& coords, HELP_SPIRIT_TYPE type) : Object(coords, &HelpSpiritInfo::Infos[type])
{
	Type = type;
}

#define HELP_SPIRIT_POINT_SIDE_OFFSET   8.0f
#define HELP_SPIRIT_POINT_HEIGHT_OFFSET 5.0f

// BW1W120 005c4b10 BW1M119 01353a90
HelpSpirit::~HelpSpirit() {}

// BW1W120 005c4b00 BW1M119 01353bc0
void HelpSpirit::Create3DObject() {}

// BW1W120 005c4b90 BW1M119 01354c80
void HelpSpirit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	Game3dObject = (Game3DObject*)dudeControl->Dudes[GetDudeType()]->DrawObject;
}

// BW1W120 005c5270 BW1M119 01085730
uint32_t HelpSpirit::Process()
{
	ProcessPointAtObject();
	ProcessLookAtObject();
	return true;
}

// BW1W120 005c50c0 BW1M119 010857a0
void HelpSpirit::ProcessPointAtObject()
{
	if (PointObject != NULL)
	{
		if (!PointObject->IsAvailable())
		{
			ClearPointing();
			return;
		}
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(PointObject->Pos, point);
		point.y += PointObject->GetHeight();
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->SetPoint(GetDudeType(), point, PointInWorld, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                      HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	}
}

// BW1W120 005c5170 BW1M119 010855a0
void HelpSpirit::ProcessLookAtObject()
{
	if (LookObject != NULL)
	{
		if (!LookObject->IsAvailable())
		{
			ClearLooking();
			return;
		}
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(LookObject->Pos, point);
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->SetPoint(GetDudeType(), point, false, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                      HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	}
}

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

// BW1W120 005c5290 BW1M119 01353c00
uint32_t HelpSpirit::GetInterruptCough(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return 0xe44 + GRand::LocalRand(8);
	}
	return 0xe51 + GRand::LocalRand(8);
}

// BW1W120 005c52c0 BW1M119 01353c90
uint32_t HelpSpirit::GetBitterInterruptComment(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return 0xe3f + GRand::LocalRand(5);
	}
	return 0xe4c + GRand::LocalRand(5);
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
