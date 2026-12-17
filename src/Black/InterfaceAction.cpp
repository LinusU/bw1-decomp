#include "MapCellConstants.h"
#include "GestureConstants.h"
#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "InterfaceActionStateTable.h"
#include "InterfaceAction.h"

#include "ColourConstants.h" /* For White */

#include <float.h> /* For FLT_MAX */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SAMPLE_LOOP_FOREVER, LH_SAMPLE_PLAY_TYPE_ONCE */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>    /* For LH3DIsland, LandCell */
#include <Lionhead/LH3DLib/development/LH3DTech.h>      /* For LH3DTech::g_camera, ProjectPoint */
#include <Lionhead/LH3DLib/development/LH3DMath.h>      /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LHRandom.h>      /* For Random */
#include <Lionhead/LH3DLib/development/Water.h>         /* For GWater */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>               /* For LHScreen::CriticalSection */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>               /* For LHSys::TheSystem */
#include <chlasm/LHSample.h>                              /* For LH_SAMPLE_G_HANDGESTURE_02 */

#include "Camera.h"
#include "CameraModeNew3.h"
#include "ControlHand.h"
#include "Creature.h"
#include "Game.h"
#include "GestureSystem.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "SoundTag.h"
#include <Black/LeashStatus.h>
#include <Black/CreatureMentalEditor.h>
#include <Black/DialogBoxBase.h>
#include <Black/FrontEnd.h>
#include <Black/GameInfo.h>
#include <Black/PSysEditor.h>
#include "Utils.h" /* For GUtils::ScareFish */
#include <Black/Global.h> /* For GGlobal */
#include "FishFarm.h"        /* For FishFarm */
#include "Fragment.h"        /* For Fragment */
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include <LHALL/Released/Headers/LH3DDivers.h> /* For FishRush */
#include <Black/Audio.h> /* For GAudio */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */

// Defined in Landscape.cpp.
extern bool32_t HandIsOverLand;
extern LHPoint  HandPosOnLand;
extern float    HandRadius;

// Distance in metres around the hand position in which an object counts as under the hand.
#define APPLY_OBJECT_SEARCH_RADIUS 5.0f

// Seconds after which the position and object last right clicked are forgotten.
static const float LAST_RCLICKED_FORGET_SECONDS = 15.0f;

static const float SECONDS_PER_MILLISECOND = 0.001f;

static float SecondsSinceTurn(uint32_t turn)
{
	return (GGame::g_game->data.GetGameTurn() - turn) * GGameInfo::Info.MillisecondsPerGameTurn *
	       SECONDS_PER_MILLISECOND;
}

// clang-format off
InterfaceActionStateTableEntry InterfaceActionStateTableEntry::StateTable[INTERFACE_ACTION_STATE_LAST] = {
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateLandscape, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForSelectLocked, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateLockedSelect, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOff, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOffCompletion, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForPlaceInHand, 0, 0, false, true, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToPos, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToObject, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyRelease, &GInterface::InterfaceActionStateCleanApplyRelease, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForHandPluck, &GInterface::InterfaceActionStateCleanHandPluck, 0, false, true, true},
	{&GInterface::InterfaceActionStateInterfaceOff, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForGive, &GInterface::InterfaceActionStateCleanGive, 0, true, false, true},
	{&GInterface::InterfaceActionStateFighting, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateBubbleGrip, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyReleaseNoAction, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForStartLockedSelect, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForDelayOnLeashSupply, 0, 0, true, false, true},
	{&GInterface::InterfaceActionStateLeashInteract, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateFightApply, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
	{&GInterface::InterfaceActionStateFightSelect, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
};
// clang-format on

void GInterface::InterfaceActionValidateObjectsForStates()
{
	if (IsActive() && GGame::g_game->help_system->WideScreen && GGame::g_game->help_system->GetWideScreenControl() &&
	    !IsPlayBack(0))
	{
		SetActive(false);
	}
	if (!IsActive() && ActionState != INTERFACE_ACTION_STATE_INTERFACE_OFF)
	{
		InterfaceActionForceToNormal();
	}
	Object* object = Collide.object;
	if (object)
	{
		if (!dynamic_cast<Object*>(object))
		{
			InterfaceActionForceToNormal();
			return;
		}
		if (!object->IsInteractable() || (object->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			InterfaceActionForceToNormal();
		}
	}
	else if (InterfaceStateIsCollideObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held && held->IsInteractable())
		{
			return;
		}
	}
	if (InterfaceStateIsHandObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
}

bool32_t GInterface::InterfaceStateIsHandObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].HandObjectRelated;
}

bool32_t GInterface::InterfaceStateIsCollideObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].CollideObjectRelated;
}

void GInterface::InterfaceActionForceToNormal()
{
	if (InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)
	{
		(this->*InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)();
	}
	Collide.ClearObject();
	interface_collide.ClearObject();
	ResetActionState();
	if (status->IsSpaceInHands() && GGame::g_game && GetPlayer() == GGame::g_game->MyPlayer() && hand.Get() &&
	    hand.Get()->HeldObject)
	{
		hand.Get()->ThrowObject();
	}
	MessageBuffers.Count = 0;
	AppliedTurn = 0;
	ApplyRecievedPacketTurn = 0;
	flags.Flags = 0;
	flags.ClickFlags = 0;
}

// The size of a map unit in metres.
static const float LANDSCAPE_METRES_PER_MAP_UNIT = 10.0f / 65536.0f;

// The hand is only held back when it can reach less than this far.
static const float LANDSCAPE_HAND_REACH_LIMIT = 1799.0f;

// How much nearer than its furthest reach the hand is kept.
static const float LANDSCAPE_HAND_REACH_MARGIN = 1.0f;

// The step the hand is walked back towards the camera, and the nearest it goes.
static const float LANDSCAPE_HAND_STEP = 1.0f;
static const float LANDSCAPE_HAND_NEAREST = 10.0f;

// The height above the water of the ripple and its splash.
static const float LANDSCAPE_RIPPLE_HEIGHT = 0.2f;
static const float LANDSCAPE_RIPPLE_GROWTH = 7.0f;
static const long  LANDSCAPE_RIPPLE_FRAME = 0x30;
static const uint32_t LANDSCAPE_RIPPLE_ALPHA = 0xb0000000;

static const unsigned long LANDSCAPE_GRAB_SAMPLE_COUNT = 6;
static const long          LANDSCAPE_WATER_SAMPLE_COUNT = 10;

// The distance from the camera of where the landscape was clicked, and that point's x and z in metres.
static float DistanceOfCollideFromCamera(const MapCoords& coords, const LHPoint& camera, float& x, float& z)
{
	float altitude = coords.altitude;
	float y = LH3DIsland::GetAltitude(coords) + altitude;
	x = coords.x * LANDSCAPE_METRES_PER_MAP_UNIT;
	z = coords.z * LANDSCAPE_METRES_PER_MAP_UNIT;
	LHPoint point(x, y, z);
	return point.GetDistance(camera);
}

// BW1W120 005d1ab0 BW1M119 01097d30
bool32_t GInterface::InterfaceActionSetLandscapeMovement()
{
	GGame::g_game->GetCamera();
	LHPoint camera = LH3DTech::g_camera.pos;
	float   x;
	float   z;
	float   distance = DistanceOfCollideFromCamera(Collide.pos, camera, x, z);

	if (GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < LANDSCAPE_HAND_REACH_LIMIT &&
	    GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < distance)
	{
		LHCoord mouse = LHSys::TheSystem.mouse.DefaultPos;
		float   rayX;
		float   rayZ;
		if (LH3DIsland::RayCastFrom2DPoint(mouse, &rayX, &rayZ, true, 0.0f))
		{
			float   limit = GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() - LANDSCAPE_HAND_REACH_MARGIN;
			LHPoint handPos = GGame::g_game->MyInterface()->hand.Get()->position;
			LH3DMapCoords handCell(handPos.x, handPos.z);
			float         handLand = LH3DIsland::GetAltitude(handCell);
			LHPoint       direction;
			LHPoint       offset(handPos.x - camera.x, handLand - camera.y, handPos.z - camera.z);
			direction.x = offset.x;
			direction.z = offset.z;
			if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f)
			{
				float scale = 1.0f / (float)sqrt(offset.y * offset.y + offset.z * offset.z + offset.x * offset.x);
				direction.x = offset.x * scale;
				direction.z = offset.z * scale;
			}
			float length = (float)sqrt(offset.y * offset.y + offset.z * offset.z + offset.x * offset.x);
			while (length > LANDSCAPE_HAND_NEAREST)
			{
				LHPoint        reach(direction.x * length + camera.x, 0.0f, direction.z * length + camera.z);
				LH3DMapCoords  reachCell(reach.x, reach.z);
				reach.y = LH3DIsland::GetAltitude(reachCell);
				LHPoint reachOffset = reach - camera;
				if (sqrt(reachOffset.z * reachOffset.z + reachOffset.y * reachOffset.y + reachOffset.x * reachOffset.x) <=
				    limit)
				{
					offset = reachOffset;
					break;
				}
				length -= LANDSCAPE_HAND_STEP;
			}
			LHPoint target(camera.x + offset.x, camera.y + offset.y, camera.z + offset.z);
			int     screenX;
			int     screenY;
			if (LH3DTech::ProjectPoint(&target, &screenX, &screenY) == 2)
			{
				LHCoord screen;
				screen.x = screenX;
				screen.y = screenY;
				LHSys::TheSystem.mouse.SetPosition(&screen);
				GGame::g_game->MyInterface()->hand.Get()->SetPos(target);
				GGame::g_game->MyInterface()->hand.Get()->BlendToNewPosition();
				Collide.SetPos(MapCoords(target), FLT_MAX);
				distance = DistanceOfCollideFromCamera(Collide.pos, camera, x, z);
			}
		}
	}

	if (GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < LANDSCAPE_HAND_REACH_LIMIT &&
	    GGame::g_game->MyInterface()->hand.Get()->GetMaxDistanceFromUser() < distance)
	{
		LHCoord mouse = LHSys::TheSystem.mouse.DefaultPos;
		float   rayX;
		float   rayZ;
		if (LH3DIsland::RayCastFrom2DPoint(mouse, &rayX, &rayZ, true, 0.0f))
		{
			return true;
		}
	}

	flags.LandscapeLocked = 1;
	CameraMoved = false;
	SetActionState(INTERFACE_ACTION_STATE_LANDSCAPE);
	bool32_t notLand = false;
	if (Collide.pos.InBounds() && Collide.pos.IsLand() == 1)
	{
		if (!GGame::g_game->help_system->IsInScriptWideScreen())
		{
			GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, Collide.pos, 2UL);
			SoundTag::Create(Collide.pos, SoundTag::GetRandomSample(LH_SAMPLE_G_HANDGRABLAND_01, LANDSCAPE_GRAB_SAMPLE_COUNT),
			                 false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
	}
	else
	{
		notLand = true;
	}

	if (notLand && !GGame::g_game->Paused && !GGame::g_game->MyInterface()->hand.Get()->DynamicShadow->Hidden)
	{
		uint32_t colour = (LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS] & 0xffffff) | LANDSCAPE_RIPPLE_ALPHA;
		float    angle = Random(0.0f, TWO_PI);
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.x = x;
				GWater::g_circle[i].Pos.y = LANDSCAPE_RIPPLE_HEIGHT;
				GWater::g_circle[i].Pos.z = z;
				GWater::g_circle[i].Growth = LANDSCAPE_RIPPLE_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = 1.0f;
				GWater::g_circle[i].Frame = LANDSCAPE_RIPPLE_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = colour;
				GWater::g_circle[i].AgeSpeed = 1.0f;
				GWater::g_count_activated_circle++;
				break;
			}
		}

		static long waterSample = 0;
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_HANDINWATER_01 + waterSample;
		if (++waterSample == LANDSCAPE_WATER_SAMPLE_COUNT)
		{
			waterSample = 0;
		}
		options.AttachedObject = NULL;
		options.Positional = true;
		options.XPos = x;
		options.YPos = LANDSCAPE_RIPPLE_HEIGHT;
		options.ZPos = z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);

		LHPoint scare(x, LANDSCAPE_RIPPLE_HEIGHT, z);
		GUtils::ScareFish(&scare);
	}
	return true;
}

void GInterface::InterfaceActionSelect()
{
	InterfaceActionSetLandscapeMovement();
}

bool32_t GInterface::InterfaceActionStateCleanHandPluck()
{
	StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
	return true;
}

bool32_t GInterface::InterfaceActionDrop()
{
	if (status->ObjectHeldInHand())
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (Collide.GetPos().InBounds() && object->ValidToRemoveFromHand(status, Collide.GetPos()))
		{
			GGame::g_game->SetPacket(PACKET_TYPE_DROP, Collide.GetPos());
			return true;
		}
	}
	return false;
}

bool32_t GInterface::InterfaceActionEndLockedSelect(Object* object)
{
	if (object == NULL)
	{
		return false;
	}
	object->NetworkUnfriendlyEndLockedSelect();
	GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	return true;
}

bool32_t GInterface::InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE state)
{
	StartUsingRSystem();
	flags.Locked = 1;
	SetActionState(state);
	SoundTag::Create(this, LH_SAMPLE_G_HANDGESTURE_02, false, LH_SAMPLE_PLAY_TYPE_ONCE, LH_SAMPLE_LOOP_FOREVER, false,
	                 true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return true;
}

void GInterface::StartUsingRSystem()
{
	GGame::g_game->gesture_system->Reset();
	AddToRSystem(&LocalScreenCursorXY);
}

void GInterface::StopUsingRSystem()
{
	GetSpellSeedInHand();
	EnterCriticalSection(&LHScreen::CriticalSection);
	SoundTag::Remove(this, LH_SAMPLE_G_HANDGESTURE_02, AUDIO_SFX_BANK_TYPE_IN_GAME);
	flags.RSystemInProgress = 0;
	flags.RSystemStopped = 1;
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

bool32_t GInterface::InterfaceActionStartApplyOnRelease()
{
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_APPLY_RELEASE);
	return true;
}

void GInterface::SetActionState(INTERFACE_ACTION_STATE state)
{
	if (state != ActionState)
	{
		ActionState = state;
	}
}

bool32_t GInterface::IsMyCreatureFighting()
{
	if (GGame::g_game->Initialised)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && creature->IsFighting())
		{
			return true;
		}
	}
	return false;
}

void GInterface::ResetActionState()
{
	if (GGame::g_game)
	{
		if (!IsActive())
		{
			SetActionState(INTERFACE_ACTION_STATE_INTERFACE_OFF);
			return;
		}
		if (GGame::g_game->GetCamera())
		{
			CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
			if (IsMyCreatureFighting() && mode && mode->HasFight)
			{
				if (!status->GetFirstObjectInCurrentHand())
				{
					SetActionState(INTERFACE_ACTION_STATE_FIGHTING);
					return;
				}
			}
		}
	}
	SetActionState(INTERFACE_ACTION_STATE_NORMAL);
}

Creature* GInterface::GetFightingObject()
{
	Creature* creature = GetPlayer()->GetCreature();
	return creature->IsFighting() ? creature : NULL;
}

void GInterface::InterfaceActionApplyRecievedPacket()
{
	ApplyRecievedPacketTurn = GGame::g_game->data.GetGameTurn();
}

void GInterface::InterfaceActionAppliedTurn()
{
	AppliedTurn = GGame::g_game->data.GetGameTurn();
}

bool32_t GInterface::InterfaceActionStateInterfaceOff()
{
	return true;
}

void GInterface::SetRClickedObject(Object* object)
{
	LastRClickedObject.Set(object);
	LastRClickedTurn = GGame::g_game->data.GetGameTurn();
}

SpellSeed* GInterface::GetSpellSeedInHand()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object)
	{
		return object->IsSpellSeed();
	}
	return NULL;
}

bool32_t GInterface::InterfaceActionSetBubbleGrip()
{
	SetActionState(INTERFACE_ACTION_STATE_BUBBLE_GRIP);
	flags.Locked = 1;
	return true;
}

// BW1W120 005d1330 BW1M119 01369420
bool32_t GInterface::InterfaceActionApply()
{
	if (status->ObjectHeldInHand())
	{
		return InterfaceActionApplyObjectInHand();
	}
	Object* object;
	if (Limits.NoEmptyHandApply && Collide.GetBubble() == NULL)
	{
		goto find_object;
	}
	if (Collide.GetBubble() != NULL)
	{
		return InterfaceActionSetBubbleGrip();
	}
	if (Collide.LeashHit)
	{
		return InterfaceActionStartLeashInteract();
	}
	object = Collide.GetObjectA();
	if (object == NULL)
	{
		object = InterfaceActionCheckPosForApplyObject(Collide.GetPos());
		if (object == NULL)
		{
			goto find_object;
		}
	}
	if (object->ValidForLockedSelectProcess(status) != 1 || object->IsCannotBePickedUp() ||
	    (object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		goto not_locked_select;
	}
	if (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction())
	{
		if (!object->IsCreature() || object->GetPlayer() == GetPlayer())
		{
			return InterfaceActionStartLockedSelect(object);
		}
		if (object->GetPlayer() != NULL && object->GetPlayer()->IsAllied(GetPlayer()))
		{
			return InterfaceActionStartLockedSelect(object);
		}
	}
	if (object->IsCreature())
	{
		if (object->GetPlayer() == GetPlayer())
		{
			return InterfaceActionStartLockedSelect(object);
		}
		if (object->GetPlayer() != NULL && object->GetPlayer()->IsAllied(GetPlayer()))
		{
			return InterfaceActionStartLockedSelect(object);
		}
	}
not_locked_select:
	if (object == NULL)
	{
	find_object:
		object = Collide.GetObjectA();
		if (object == NULL)
		{
			object = InterfaceActionCheckPosForApplyObject(Collide.GetPos());
		}
	}
	if (!status->IsSpaceInHands())
	{
		return true;
	}
	if (Limits.OnlyInteractWithHighlights)
	{
		if (object == NULL || !object->IsScriptHighlight())
		{
			return true;
		}
	}
	if (object != NULL)
	{
		if ((object->ValidForPlaceInHand(status) == 1 && !object->IsCannotBePickedUp()) ||
		    object->InterfaceValidToTap(status) || (status->LeashStatus->Activated && status->LeashStatus->ObjectAttachedTo == NULL))
		{
			return InterfaceActionWaitHandPluck(object);
		}
	}
	return InterfaceActionApplyMapPos(Collide.GetPos());
}

// BW1W120 005d1120 BW1M119 01031930
void GInterface::InterfaceActionProcess()
{
	InterfaceActionValidateObjectsForStates();
	InterfaceActionProcessLastRClicked();
	InInfluence = Influence::CalculatePlayerInfluence(Collide.pos, GetPlayer(), 0, INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND,
	                                                  true) > 0.0f;

	if (InterfaceActionProcessFirstGUIFeatures() == HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		SetActionState(INTERFACE_ACTION_STATE_GUI);
		flags.Flags = 0;
		ProcessPowerUpSystem();
		CalculateHandState();
		return;
	}
	if (GGame::g_game->help_system->ProcessInterface(&ScreenCursorXY, flags.SelectLockOff, flags.ApplyLockOff) ==
	    HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		ResetActionState();
		flags.Flags = 0;
		ProcessPowerUpSystem();
		CalculateHandState();
		return;
	}

	if (InterfaceActionStateTableEntry::StateTable[ActionState].AllowsLandscapeMovement && flags.Zoom &&
	    flags.field_0x10_1)
	{
		InterfaceActionForceToNormal();
		flags.Zoom = 1;
		flags.field_0x10_1 = 1;
		InterfaceActionSetLandscapeMovement();
	}
	bool32_t (GInterface::*state)() = InterfaceActionStateTableEntry::StateTable[ActionState].State;
	if (state && !(this->*state)())
	{
		InterfaceActionForceToNormal();
	}
	ProcessPowerUpSystem();
	CalculateHandState();
}

// BW1W120 005d2a70 BW1M119 01028300
int GInterface::InterfaceActionProcessFirstGUIFeatures()
{
	if (CreatureMentalEditor::Instance)
	{
		int result = CreatureMentalEditor::Instance->ProcessHand(Collide.pos, flags.SelectLockOff, flags.ApplyLockOff);
		if (result == HELP_INTERFACE_RESULT_RESET)
		{
			return result;
		}
	}
	else
	{
		int result = PSysEditorInterface::ProcessHand(Collide.pos, flags.SelectLockOff, flags.ApplyLockOff);
		if (result == HELP_INTERFACE_RESULT_RESET)
		{
			return result;
		}
	}

	SetupBox::Showing = false;
	if (SetupBox::GetCurrentActiveBox())
	{
		bool wants_mouse = true;
		if (DialogBoxBase::LastShown != NULL && DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
		{
			wants_mouse = DialogBoxBase::LastShown->WantsMouseControl();
		}
		if (wants_mouse)
		{
			SetupThing::MouseCaptured =
				(LHSys::TheSystem.mouse.Buttons &
				 (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)) != 0;
			if (!FrontEnd::CursorOn)
			{
				FrontEnd::SetCursorOn();
			}
			SetupBox::Showing = true;
			return HELP_INTERFACE_RESULT_RESET;
		}
		if (FrontEnd::CursorOn)
		{
			FrontEnd::SetCursorOff();
		}
	}

	if (FrontEnd::CursorOn)
	{
		GInterface* my_interface = GGame::g_game->Initialised ? GGame::g_game->MyInterface() : NULL;
		CHand*      my_hand = my_interface ? my_interface->hand.Get() : NULL;
		if (!my_hand || my_hand->HandOff || my_hand->CursorOn != 1)
		{
			FrontEnd::SetCursorOff();
			LHSys::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, 0);
		}
	}
	SetupBox::Showing = false;
	return HELP_INTERFACE_RESULT_CONTINUE;
}

// BW1W120 005d3700 BW1M119 inlined
bool32_t GInterface::InterfaceActionProcessLastRClicked()
{
	if (flags.ApplyLockOff && ActionState == INTERFACE_ACTION_STATE_NORMAL && !status->GetFirstObjectInCurrentHand() &&
	    !GGame::g_game->Paused)
	{
		Object* object = Collide.object;
		if (object)
		{
			GLeashStatus* leash = status->LeashStatus;
			if (!leash->Activated || leash->ObjectAttachedTo || !object->IsReward())
			{
				SetRClickedObject(object);
				return true;
			}
		}
		LastRClickedObject.Clear();
		LastRClickedPos = Collide.pos;
		field_0x478 = GGame::g_game->data.GetGameTurn();
		return true;
	}
	if (SecondsSinceTurn(field_0x478) > LAST_RCLICKED_FORGET_SECONDS)
	{
		LastRClickedPos = MapCoords();
	}
	if (SecondsSinceTurn(LastRClickedTurn) > LAST_RCLICKED_FORGET_SECONDS)
	{
		LastRClickedObject.Clear();
	}
	return true;
}

// BW1W120 005d39e0 BW1M119 013656b0
Object* GInterface::InterfaceActionCheckPosForApplyObject(const MapCoords& coords)
{
	if (!HandIsOverLand)
	{
		return NULL;
	}
	MapCoords handCoords(HandPosOnLand);
	if (handCoords.IsZero())
	{
		return NULL;
	}
	if (handCoords.IsWater())
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Collide.GetPos(), point);
		FishRush* fish = FishRush::CollideWithFish(&point);
		if (fish != NULL)
		{
			FishFarm* farm = NULL;
			while ((farm = GGame::g_game->GameLists.FishFarms.GetNext(farm)) != NULL)
			{
				if ((FishRush*)farm->field_0x88 == fish)
				{
					break;
				}
			}
			if (farm != NULL)
			{
				Collide.SetObject(farm, FLT_MAX);
				return farm;
			}
		}
	}
	MapCoords min = handCoords;
	MapCoords max = handCoords;
	MapCoords current;
	float     bestDistance = APPLY_OBJECT_SEARCH_RADIUS;
	Object*   best = NULL;
	min.SetMetersX(min.MetersX() - APPLY_OBJECT_SEARCH_RADIUS);
	min.SetMetersZ(min.MetersZ() - APPLY_OBJECT_SEARCH_RADIUS);
	max.SetMetersX(max.MetersX() + APPLY_OBJECT_SEARCH_RADIUS);
	max.SetMetersZ(max.MetersZ() + APPLY_OBJECT_SEARCH_RADIUS);
	for (short x = min.MapX(); x <= (short)max.MapX(); x++)
	{
		for (short z = min.MapZ(); z <= (short)max.MapZ(); z++)
		{
			current.SetupMapXZ(x, z);
			if (current.InBounds())
			{
				for (MapCellIterator it = current.GetFirstIterator(); it.object != NULL;
				     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
				{
					if (dynamic_cast<Fragment*>(it.object) == NULL)
					{
						float distance = handCoords.GetDistance(it.object->Pos);
						if (distance < bestDistance)
						{
							bestDistance = distance;
							best = it.object;
						}
					}
				}
			}
		}
	}
	HandRadius = coords.GetDistance(handCoords);
	if (best != NULL && bestDistance <= HandRadius)
	{
		Collide.SetObject(best, FLT_MAX);
		return best;
	}
	return NULL;
}
