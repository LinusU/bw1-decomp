#include "GameTimeConstants.h"
#include "Reward.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "RewardInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Town.h"
#include "Player.h"
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */

uint32_t Reward::GetSaveType()
{
	return GAME_THING_TYPE_REWARD;
}

void Reward::PhysicsEditorCreate(int param_1) {}

bool32_t Reward::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

uint32_t Reward::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_134;
}

GBaseInfo* GRewardInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_OBJECT_INFO_LAST;
	return Infos;
}

GBaseInfo* GRewardProgress::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_INFO_PROGRESS_GOOD_LAST;
	return InfosGood;
}

SCRIPT_OBJECT_TYPE Reward::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_REWARD;
}

char* Reward::GetDebugText()
{
	return "Reward:";
}

void Reward::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Reward::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&SeedGraphic);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(Alignment);
		file.ReadIt(Active);
		file.ReadIt(field_0x80);
		file.ReadIt(State);
		file.ReadIt(Landed);
		file.ReadIt(InsertPending);
		file.ReadIt(FallTime);
		file.ReadIt(LastDrawnFrame);
		file.ReadIt(SavedValue);
		file.ReadIt(DustTimeLeft);
		return true;
	}
	return false;
}

bool32_t Reward::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr(SeedGraphic);
		file.WritePtr(Player);
		file.WritePtr(town);
		file.WriteIt(Alignment);
		file.WriteIt(Active);
		file.WriteIt(field_0x80);
		file.WriteIt(State);
		file.WriteIt(Landed);
		file.WriteIt(InsertPending);
		file.WriteIt(FallTime);
		file.WriteIt(LastDrawnFrame);
		file.WriteIt(SavedValue);
		file.WriteIt(DustTimeLeft);
		return true;
	}
	return false;
}

GPlayer* Reward::GetPlayer()
{
	return Player;
}

void Reward::Draw()
{
	ProcessDrawing();
}

bool32_t Reward::IsReward() const
{
	return true;
}

bool32_t Reward::IsActive() const
{
	return Active;
}
