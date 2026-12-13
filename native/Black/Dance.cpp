// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Dance.h>
#include <Black/DanceAnimEntry.h>
#include <Black/Creature.h>
#include <Black/DanceInfo.h>
#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>

// How close the hand has to be to a dance for the dance camera to start waiting for it, and for how many seconds.
#define DANCE_CAMERA_NEAR_DISTANCE_SQUARED 100.0f
#define DANCE_CAMERA_NEAR_SECONDS          10.0f

// BW1W120 00be68f0
DanceAnimEntry DanceAnimEntry::Table[DANCE_ANIM_ENTRY_COUNT] = {
	{"DanceA", ANM_P_M_DANCE_A, ANM_P_F_DANCE_A}, //
	{"DanceB", ANM_P_M_DANCE_B, ANM_P_F_DANCE_B}, //
	{"DanceC", ANM_P_M_DANCE_C, ANM_P_F_DANCE_C}, //
	{"Playful", ANM_P_DANCE_PISS_TAKE_, ANM_P_DANCE_PISS_TAKE_}, //
	{"TogetherArmLink", ANM_P_DANCE_TOGETHER_ARMLINK, ANM_P_DANCE_TOGETHER_ARMLINK}, //
	{"TogetherCircling", ANM_P_DANCE_TOGETHER_CIRCLING, ANM_P_DANCE_TOGETHER_CIRCLING}, //
	{"TogetherCirclingPartner", ANM_P_DANCE_TOGETHER_CIRCLING_PARTNER, ANM_P_DANCE_TOGETHER_CIRCLING_PARTNER}, //
	{"TogetherSideways", ANM_P_DANCE_X, ANM_P_DANCE_X}, //
	{"TogetherSidewaysPartner", ANM_P_DANCE_X_PARTNER, ANM_P_DANCE_X_PARTNER}, //
	{"Gossip", ANM_P_GOSSIP_MAN, ANM_P_GOSSIP_WOMAN_1}, //
	{"FrightDuck", ANM_P_FRIGHT_DUCK, ANM_P_FRIGHT_DUCK}, //
	{"FrightJump", ANM_P_FRIGHT_JUMP, ANM_P_FRIGHT_JUMP}, //
	{"ScaredStiff", ANM_P_SCARED_STIFF, ANM_P_SCARED_STIFF}, //
	{"InspectObject1", ANM_P_INSPECT_OBJECT_1, ANM_P_INSPECT_OBJECT_1}, //
	{"InspectObject2", ANM_P_INSPECT_OBJECT_2, ANM_P_INSPECT_OBJECT_2}, //
	{"InspectObject3", ANM_P_INSPECT_OBJECT_3, ANM_P_INSPECT_OBJECT_3}, //
	{"IntoMourning", ANM_P_INTO_MOURNING, ANM_P_INTO_MOURNING}, //
	{"Mourning", ANM_P_MOURNING, ANM_P_MOURNING}, //
	{"OutOfMourning", ANM_P_OUT_OF_MOURNING, ANM_P_OUT_OF_MOURNING}, //
	{"IntoPointing", ANM_P_INTO_POINTING, ANM_P_INTO_POINTING}, //
	{"OutOfPointing", ANM_P_OUT_OF_POINTING, ANM_P_OUT_OF_POINTING}, //
	{"IntoPray", ANM_P_INTO_PRAY, ANM_P_INTO_PRAY}, //
	{"Pray", ANM_P_PRAY, ANM_P_PRAY}, //
	{"OutOfPray", ANM_P_OUT_OF_PRAY, ANM_P_OUT_OF_PRAY}, //
	{"Puzzled", ANM_P_PUZZLED, ANM_P_PUZZLED}, //
	{"IntoSitting1", ANM_P_SITTING_DOWN1_INTO, ANM_P_SITTING_DOWN1_INTO}, //
	{"Sitting1", ANM_P_SITTING_DOWN1_SITTING, ANM_P_SITTING_DOWN1_SITTING}, //
	{"OutOfSitting1", ANM_P_SITTING_DOWN1_OUT_OF, ANM_P_SITTING_DOWN1_OUT_OF}, //
	{"IntoSitting2", ANM_P_SITTING_DOWN2_INTO, ANM_P_SITTING_DOWN2_INTO}, //
	{"Sitting2", ANM_P_SITTING_DOWN2_SITTING, ANM_P_SITTING_DOWN2_SITTING}, //
	{"OutOfSitting2", ANM_P_SITTING_DOWN2_OUT_OF, ANM_P_SITTING_DOWN2_OUT_OF}, //
	{"IntoSitting3", ANM_P_SITTING_DOWN2_INTO, ANM_P_SITTING_DOWN2_INTO}, //
	{"Sitting3", ANM_P_SITTING_SWINGING_LEGS, ANM_P_SITTING_SWINGING_LEGS}, //
	{"OutOfSitting3", ANM_P_SITTING_DOWN2_OUT_OF, ANM_P_SITTING_DOWN2_OUT_OF}, //
	{"Despair1", ANM_P_STAND_DESPAIR_1, ANM_P_STAND_DESPAIR_1}, //
	{"Despair2", ANM_P_STAND_DESPAIR_2, ANM_P_STAND_DESPAIR_2}, //
	{"Despair3", ANM_P_STAND_DESPAIR_3, ANM_P_STAND_DESPAIR_3}, //
	{"Yawn1", ANM_P_YAWN, ANM_P_YAWN}, //
	{"Yawn2", ANM_P_YAWN2, ANM_P_YAWN2}, //
	{"Overworked1", ANM_P_OVERWORKED1, ANM_P_OVERWORKED1}, //
	{"Overworked2", ANM_P_OVERWORKED2, ANM_P_OVERWORKED2}, //
	{"Kiss", ANM_P_COUPLE_KISS_MAN, ANM_P_COUPLE_KISS_WOMAN}, //
	{"Impressed", ANM_P_CROWD_IMPRESSED_1, ANM_P_CROWD_IMPRESSED_1}, //
	{"Happy", ANM_P_CROWD_WON, ANM_P_CROWD_WON}, //
	{"Happy2", ANM_P_CROWD_WON_2, ANM_P_CROWD_WON_2}, //
	{"Sad", ANM_P_CROWD_LOST, ANM_P_CROWD_LOST}, //
	{"Sad2", ANM_P_CROWD_LOST_2, ANM_P_CROWD_LOST_2}, //
	{"WaitImpatiently", ANM_P_WAITING_IMPATEINTLY, ANM_P_WAITING_IMPATEINTLY}, //
};

// BW1W120 0050b6a0 BW1M119 012ad5a0
Dance::Dance(const MapCoords& pos, const GDanceInfo* info, const GameThingWithPos* target, uint32_t duration,
             bool32_t follow_target, Town* town)
{
	Initialise(info->FileName, (DANCE_INFO)(info - GDanceInfo::Infos), pos, (GameThingWithPos*)target, duration,
	           follow_target, town);
}

// BW1W120 0050bb90 BW1M119 012ac8e0
void Dance::Process()
{
	if (Target != NULL && !Target->IsAvailable())
	{
		if (!IsAvailable())
		{
			return;
		}
		Creature* creature = Target->CastCreature();
		if (creature != NULL)
		{
			creature->dance = NULL;
		}
		Target = NULL;
		ToBeDeleted(false);
		return;
	}
	if (FollowTarget && Target != NULL)
	{
		Pos = Target->Pos;
	}
	if (State == DANCE_STATE_WAITING && GDanceInfo::Infos[Type].WaitsForDancers && HasDanceProperlyStarted())
	{
		StartDance();
	}
	else if (Duration > 0 && GGame::g_game->data.GameTurn - StartTurn > Duration)
	{
		State = DANCE_STATE_WAITING;
	}
	if (State == DANCE_STATE_DANCING && NumDancers > 0)
	{
		LHPoint dancePos = Pos.Get3DPoint();
		LHPoint handPos = GGame::g_game->MyInterface()->status->ReportedHandPos;
		float   dx = dancePos.x - handPos.x;
		float   dy = dancePos.y - handPos.y;
		float   dz = dancePos.z - handPos.z;
		if (dx * dx + dy * dy + dz * dz < DANCE_CAMERA_NEAR_DISTANCE_SQUARED)
		{
			CameraNearTurns++;
			if (!DanceCameraDisabled &&
			    CameraNearTurns > GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(DANCE_CAMERA_NEAR_SECONDS))
			{
				UseDanceCamera = true;
				GroupBehaviour::Process();
				return;
			}
		}
		else
		{
			CameraNearTurns = 0;
		}
		GroupBehaviour::Process();
	}
}

// BW1W120 0050d490 BW1M119 012af440
void DanceGroup::ReassignIndices()
{
	uint8_t index = 0;
	for (LHLinkedNode<Living*>* node = Dancers.head.Get(); node != NULL; node = node->next.Get())
	{
		node->payload->DanceIndex = index++;
	}
}
