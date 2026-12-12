// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/HelpSpiritInfo.h>

// BW1W120 00d15ae8
HelpSpiritInfo HelpSpiritInfo::Infos[HELP_SPIRIT_TYPE_LAST];

#include <Black/Game.h>
#include <Black/HelpDudeControl.h>
#include <Black/HelpSpirit.h>
#include <Black/HelpSystem.h>
#include <Black/Rand.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#define HELP_SPIRIT_POINT_SIDE_OFFSET   8.0f
#define HELP_SPIRIT_POINT_HEIGHT_OFFSET 5.0f

// BW1W120 005c5250 BW1M119 inlined
static HELPDUDE_ENUM GetDude(HELP_SPIRIT_TYPE type)
{
	return type != HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_EVIL : HELPDUDE_GOOD;
}

static HelpDudeControl* GetDudeControl()
{
	return GGame::g_game->help_system->DudeControl;
}

HelpSpiritInfo::~HelpSpiritInfo() {}

GBaseInfo* HelpSpiritInfo::GetBaseInfo(uint32_t& count)
{
	count = HELP_SPIRIT_TYPE_LAST;
	return Infos;
}

HelpSpirit::HelpSpirit(const MapCoords& coords, HELP_SPIRIT_TYPE type) : Object(coords, &HelpSpiritInfo::Infos[type])
{
	Type = type;
}

HelpSpirit::~HelpSpirit() {}

void HelpSpirit::Create3DObject() {}

void HelpSpirit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	Game3dObject = (Game3DObject*)GetDudeControl()->Dudes[GetDude(Type)]->DrawObject;
}

HelpSpirit* HelpSpirit::Create(const MapCoords& coords, HelpSystem* help_system, HELP_SPIRIT_TYPE type)
{
	HelpSpirit* spirit = NEW(26) HelpSpirit(coords, type);
	if (spirit != NULL)
	{
		spirit->Game3dObject = (Game3DObject*)help_system->DudeControl->Dudes[GetDude(type)]->DrawObject;
	}
	return spirit;
}

uint32_t HelpSpirit::Process()
{
	ProcessPointAtObject();
	ProcessLookAtObject();
	return 1;
}

void HelpSpirit::Eject(bool32_t appear)
{
	LookObject = NULL;
	PointObject = NULL;
	if (appear)
	{
		GetDudeControl()->EmitDude(GetDude(Type));
	}
	else
	{
		GetDudeControl()->MakeAppear(GetDude(Type));
	}
}

void HelpSpirit::InterruptTalking(bool32_t disappear)
{
	GetDudeControl()->InterruptTalking(GetDude(Type), disappear);
}

bool32_t HelpSpirit::IsEjected() const
{
	return !IsHome();
}

bool32_t HelpSpirit::IsHome() const
{
	return GetDudeControl()->IsHome(GetDude(Type));
}

void HelpSpirit::PlayAnim(float x, float y, ANIMLIST anim, float speed)
{
	HELPDUDE_ENUM dude = GetDude(Type);
	GetDudeControl()->MakeAppear(dude);
	GetDudeControl()->PlayAnimAtPos(dude, x * (float)LHSys::GetScreen().width, y * (float)LHSys::GetScreen().height,
	                                anim, speed);
}

bool32_t HelpSpirit::IsPlayingAnim()
{
	return GetDudeControl()->Dudes[GetDude(Type)]->IsAnimPlaying();
}

void HelpSpirit::Cling(float x, float y)
{
	GetDudeControl()->ClingDude(GetDude(Type), x * (float)LHSys::GetScreen().width,
	                            y * (float)LHSys::GetScreen().height);
}

void HelpSpirit::Fly(float x, float y)
{
	GetDudeControl()->FlyToPos(GetDude(Type), x * (float)LHSys::GetScreen().width,
	                           y * (float)LHSys::GetScreen().height);
}

void HelpSpirit::Look(const LHPoint& point)
{
	HELPDUDE_ENUM dude = GetDude(Type);
	GetDudeControl()->MakeAppear(dude);
	GetDudeControl()->SetLookPoint(dude, point);
	LookObject = NULL;
}

void HelpSpirit::Look(GameThingWithPos* thing)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDude(Type);
		GetDudeControl()->MakeAppear(dude);
		GetDudeControl()->SetLookPoint(dude, thing->Pos.GetLHPoint());
		LookObject = thing;
	}
}

void HelpSpirit::Point(const LHPoint& point, bool32_t in_world)
{
	HELPDUDE_ENUM dude = GetDude(Type);
	GetDudeControl()->MakeAppear(dude);
	GetDudeControl()->SetPoint(dude, point, in_world, HELP_SPIRIT_POINT_SIDE_OFFSET, HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	PointInWorld = in_world;
	PointObject = NULL;
}

void HelpSpirit::Point(const LHCoord& coord)
{
	HELPDUDE_ENUM dude = GetDude(Type);
	GetDudeControl()->MakeAppear(dude);
	GetDudeControl()->SetPoint(dude, coord);
	PointInWorld = false;
	PointObject = NULL;
}

void HelpSpirit::Point(GameThingWithPos* thing, bool32_t in_world)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDude(Type);
		GetDudeControl()->MakeAppear(dude);
		LHPoint point = thing->Pos.GetLHPoint();
		point.y += thing->GetHeight();
		GetDudeControl()->SetPoint(dude, point, in_world, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                           HELP_SPIRIT_POINT_HEIGHT_OFFSET);
		PointInWorld = in_world;
		PointObject = thing;
	}
}

void HelpSpirit::ClearPointing()
{
	PointObject = NULL;
	GetDudeControl()->ClearPoint(GetDude(Type));
}

void HelpSpirit::ClearLooking()
{
	LookObject = NULL;
	GetDudeControl()->ClearLookPoint(GetDude(Type));
}

void HelpSpirit::Home(bool32_t disappear)
{
	PointObject = NULL;
	LookObject = NULL;
	if (disappear)
	{
		GetDudeControl()->MakeDisappear(GetDude(Type));
	}
	else
	{
		GetDudeControl()->SendHome(GetDude(Type));
	}
}

void HelpSpirit::ProcessPointAtObject()
{
	if (PointObject == NULL)
	{
		return;
	}
	if (!PointObject->IsAvailable())
	{
		ClearPointing();
		return;
	}
	LHPoint point = PointObject->Pos.GetLHPoint();
	point.y += PointObject->GetHeight();
	GetDudeControl()->SetPoint(GetDude(Type), point, PointInWorld, HELP_SPIRIT_POINT_SIDE_OFFSET,
	                           HELP_SPIRIT_POINT_HEIGHT_OFFSET);
}

void HelpSpirit::ProcessLookAtObject()
{
	if (LookObject == NULL)
	{
		return;
	}
	if (!LookObject->IsAvailable())
	{
		ClearLooking();
		return;
	}
	GetDudeControl()->SetPoint(GetDude(Type), LookObject->Pos.GetLHPoint(), 0, HELP_SPIRIT_POINT_SIDE_OFFSET,
	                           HELP_SPIRIT_POINT_HEIGHT_OFFSET);
}

uint32_t HelpSpirit::GetInterruptCough(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return GRand::LocalRand(8) + HELP_TEXT_INTERRUPTION_06;
	}
	return GRand::LocalRand(8) + HELP_TEXT_INTERRUPTION_19;
}

uint32_t HelpSpirit::GetBitterInterruptComment(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return GRand::LocalRand(5) + HELP_TEXT_INTERRUPTION_01;
	}
	return GRand::LocalRand(5) + HELP_TEXT_INTERRUPTION_14;
}
