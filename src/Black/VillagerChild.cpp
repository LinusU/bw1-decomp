#include "GameTimeConstants.h"
#include "MapCellConstants.h"
#include "Villager.h"

#include "chlasm/GStates.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>

#include "Audio.h"
#include "Camera.h"
#include "Creche.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "Global.h"
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"

#define CRECHE_TOUCH_EPSILON          0.001f
#define CRECHE_LAST_SKY_FOR_SOUND     1.2
#define CRECHE_SOUND_EVENT_CHILD_CALL 0x52
#define CRECHE_PROMENADE_STEPS        9
#define CRECHE_PROMENADE_HALF_STEPS   4
#define CRECHE_PROMENADE_POINT_STRIDE 5
#define CRECHE_PROMENADE_JITTER       1.0f
#define CRECHE_PROMENADE_HALF_JITTER  0.5f
#define CRECHE_PROMENADE_STATE_SHIFT  16
#define CRECHE_PROMENADE_POINT_MASK   0xffff

// BW1W120 007579f0 BW1M119 0157c060
uint32_t Villager::ChildGotoCreche()
{
	if (GetTown() != NULL)
	{
		Creche* creche = GetTown()->creche;
		if (creche != NULL && creche->IsFunctional())
		{
			SetupMoveToOnFootpath(*creche, creche->GetDoorPos(), VILLAGER_STATE_CHILD_AT_CRECHE);
			return true;
		}
	}
	return false;
}

// BW1W120 00757c80 BW1M119 0157bf20
uint32_t Villager::CheckChildTownDesires()
{
	return CheckNeededForTownDesire();
}

// BW1W120 00757e80 BW1M119 01086d20
uint32_t Villager::CheckChild()
{
	if (IsChild() == false)
	{
		return GoHome();
	}
	if (IsMotherAlive() == false)
	{
		mother = NULL;
	}
	if (IsHungry())
	{
		return GoHome();
	}
	return 0;
}

// BW1W120 00757ec0 BW1M119 0157bd20
bool32_t Villager::ChildDecideWhatToDo()
{
	if (CheckChild() != true && ChildAtCreche() != true && ChildGotoCreche() == false)
	{
		SetTopState(VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	}
	return true;
}

// BW1W120 00757f00 BW1M119 0157bcc0
bool32_t Villager::CheckChildActivity()
{
	ChildDecideWhatToDo();
	return 1;
}

// BW1W120 00757f10 BW1M119 0157bc30
bool32_t Villager::ChildBecomesAdult()
{
	mother = NULL;
	CheckNeedNewAbode();
	SetTopState(VILLAGER_STATE_GO_HOME_AND_CHANGE);
	return 1;
}

// BW1W120 00757f40 BW1M119 01097450
bool32_t Villager::IsMotherAlive()
{
	Villager* m = mother;
	if (m != NULL && m->IsAvailable() == 1 &&
	    ((const GVillagerInfo*)m->info)->TribeType == ((const GVillagerInfo*)info)->TribeType && m->IsAMother() == 1 &&
	    (m->status & 1) != 1)
	{
		return true;
	}
	return false;
}

// BW1W120 00758080 BW1M119 0157b850
// TODO: 59.3% match. ROOT CAUSE (confirmed via target objdump): this is the void-call-eax-probed-
// by-caller OPEN research case (cheatsheet names this exact function). The mangling QAEX makes it
// void, yet the target body loads a return value on every path -- `xor eax,eax` (=0) in BOTH
// bail-out branches at 0x840/0x850 and `mov eax,1` at the shared action tail 0x85f -- which its
// caller CheckNeedNewAbode reads via `cmp eax,1`. A legal void function cannot emit those eax
// loads (MSVC6 errors on `return 1;` from void and dead-eliminates a 0/1 local under /O2), so the
// remaining 40% (the missing xor/mov eax + the resulting shared-action/duplicated-bailout tail
// shape) cannot be closed without solving that research idiom. The control-flow structure below
// is the closest legal void shape (correct edi=this/esi=abode assignment). Cause still unknown --
// look for a matched neighbour with the identical void-eax shape before attempting again.
void Villager::MoveVillagerToAbode(Abode* abode)
{
	if (IsChild())
	{
		if (abode->GetRoomLeftForChildren() <= 0)
		{
			return;
		}
	}
	else
	{
		if (abode->GetRoomLeftForAdults() <= 0)
		{
			return;
		}
	}
	ForceMoveVillagerToAbode(abode);
}

// BW1W120 007580d0 BW1M119 0157b7a0
uint32_t Villager::MakeChildOrphaned(Villager* dead_villager)
{
	if (mother == dead_villager)
	{
		if (IsVillagerAvailable())
		{
			SetTopState(VILLAGER_STATE_MORN_DEATH);
		}
		mother = NULL;
		return 1;
	}
	return 0;
}

bool32_t Villager::ChildFollowsMother()
{
	if (CheckChild())
		return true;
	if (CheckChildTownDesires() == 1)
		return true;
	if (ChildGotoCreche())
		return true;
	MapCoords pos;
	if (mother != NULL && mother->IsAvailable())
	{
		pos = mother->Pos;
	}
	else if (GetAbode() != NULL)
	{
		pos = GetAbode()->Pos;
	}
	else
	{
		CheckNeedNewAbode();
		return true;
	}
	float angle = GAME_FLOAT_RAND(57, TWO_PI);
	pos += GUtils::GetPosFromAngle(angle, MetresPerMapCell * 0.5f);
	if (pos.IsNavigable())
		SetupMoveToWithHug(pos, VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	return true;
}

void GetNextDstPromemade(Creche* creche, long& state, MapCoords* dst, const MapCoords& from)
{
	int32_t packed = (int32_t)state;
	int     point = packed & CRECHE_PROMENADE_POINT_MASK;
	int     step = packed >> CRECHE_PROMENADE_STATE_SHIFT;
	int     numPoints = 0;

	LH3DMesh* mesh = creche->Game3dObject->GetMesh();
	if (mesh->IsContainsExtraMetrics())
	{
		LH3DMeshExtraMetrics* metrics = (LH3DMeshExtraMetrics*)mesh->GetEMetricsData();
		if (metrics != NULL)
			numPoints = metrics->Count / CRECHE_PROMENADE_POINT_STRIDE;
	}

	if (from == creche->GetDoorPos())
	{
		point = GAME_RAND(107, numPoints);
		if (point < 0 || point >= numPoints)
			point = 0;
		step = 0;
	}
	else
	{
		if (point < 0)
			point = 0;
		else if (point >= numPoints)
			point = numPoints - 1;
		step++;
		if (step < 0)
		{
			step = 0;
		}
		else if (step > CRECHE_PROMENADE_STEPS)
		{
			step = 0;
			point = GAME_RAND(129, numPoints);
			if (point < 0 || point >= numPoints)
				point = 0;
		}
	}

	int offset = step;
	if (step > CRECHE_PROMENADE_HALF_STEPS && step <= CRECHE_PROMENADE_STEPS)
		offset = CRECHE_PROMENADE_STEPS - step;

	if (numPoints != 0)
	{
		LHPoint extraPos;
		creche->Game3dObject->GetExtraPos(point * CRECHE_PROMENADE_POINT_STRIDE + offset, &extraPos);
		float jitterZ = GAME_FLOAT_RAND(144, CRECHE_PROMENADE_JITTER) - CRECHE_PROMENADE_HALF_JITTER;
		float jitterX = GAME_FLOAT_RAND(144, CRECHE_PROMENADE_JITTER) - CRECHE_PROMENADE_HALF_JITTER;
		extraPos.x += jitterX;
		extraPos.z += jitterZ;
		*dst = MapCoords(extraPos);
	}
	else
	{
		*dst = creche->GetDoorPos();
	}
	state = (int32_t)(((uint32_t)step << CRECHE_PROMENADE_STATE_SHIFT) | (uint32_t)point);
}

bool32_t Villager::ChildAtCreche()
{
	if (CheckChild() == true)
		return true;
	Town* town = GetTown();
	if (town == NULL)
		return false;
	if (CheckChildTownDesires() == true)
		return true;
	Creche* creche = town->creche;
	float   sky = LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
	if (creche == NULL)
		return false;

	long      promenadeState = (long)(int32_t)field_0xc4;
	MapCoords destination;
	if (!((double)sky <= CRECHE_LAST_SKY_FOR_SOUND && creche->IsFunctional()))
	{
		Abode* abode = GetAbode();
		if (abode != NULL)
		{
			Villager* firstVillager = abode->villagers.head;
			if (firstVillager != NULL && (firstVillager->Flags & VILLAGER_FLAG_AT_HOME))
				GoHome();
			return false;
		}
		if (!creche->IsTouching(this, CRECHE_TOUCH_EPSILON))
			return false;
		GetNextDstPromemade(creche, promenadeState, &destination, Pos);
		field_0xc4 = (uint32_t)promenadeState;
		SetupMoveToPos(destination, VILLAGER_STATE_CHILD_AT_CRECHE);
		return false;
	}

	long sound[SOUND_KEY_LENGTH];
	sound[0] = 0;
	sound[1] = 0;
	sound[2] = IMPACT_SOUND_HITTER_ABODE;
	sound[3] = 0;
	sound[4] = CRECHE_SOUND_EVENT_CHILD_CALL;
	LHPoint soundPos;
	creche->Get3DSoundPos(&soundPos);
	LHPoint cameraPos;
	GGame::g_game->GetCamera()->GetPosition(cameraPos);
	float distance = soundPos.GetDistance(cameraPos);
	GGlobal::Global.audio->SamplePlayAnimEffect(
		creche, distance, sound, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), 0, 0.0f, 0.0f);
	GetNextDstPromemade(creche, promenadeState, &destination, Pos);
	field_0xc4 = (uint32_t)promenadeState;
	SetupMoveToPos(destination, VILLAGER_STATE_CHILD_AT_CRECHE);
	return true;
}

bool32_t Villager::CheckNeedNewAbode()
{
	if (IsChild())
		return false;
	Abode* current = GetAbode();
	if (current != NULL && !current->IsTooCrowded())
		return false;
	if (GetTown() == NULL)
	{
		VagrantStart();
		return true;
	}
	float  score = current != NULL ? current->CalculateScoreForAddingVillagerToAbode(this) : 0.0f;
	Abode* found = GetTown()->FindAbodeWithSpaceInTown(this, score);
	if (found != NULL)
	{
		MoveVillagerToAbode(found);
		if (GetAbode() == found)
		{
			if (IsVillagerAvailable())
				SetTopState(VILLAGER_STATE_GO_HOME);
			return true;
		}
	}
	if (!GetTown()->IsVillagerInHomelessList(this))
		MakeHomeless();
	return true;
}
