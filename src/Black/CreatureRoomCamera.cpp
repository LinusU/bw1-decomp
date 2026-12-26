#include "CreatureRoomCamera.h"

#include <math.h> /* For cos, expf, fabs, tan */
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#ifdef VERSION_BW1W130
#include <P5/P5dll.h>
#include <P5/P5Motion.h>
#endif

#include "Camera.h"            /* For class GCamera */
#include "ColourConstants.h"   /* For White */
#include "CreatureRoom.h"      /* For class CreatureRoom */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "ControlMap.h"
#include "FrontEnd.h"
#include "Game.h"
#include "Player.h"
#include "Script.h"
#include "TattooEditor.h"
#include "Temple.h"

bool32_t (*CreatureRoom::ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureSet, //
	CreatureRoom::CreatureScrollFightSet,    //
	CreatureRoom::CreatureScrollLikesSet,    //
	CreatureRoom::CreatureScrollMagicSet,    //
};

bool32_t (*CreatureRoom::ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureGet, //
	CreatureRoom::CreatureScrollFightGet,    //
	CreatureRoom::CreatureScrollLikesGet,    //
	CreatureRoom::CreatureScrollMagicGet,    //
};

ControlDescriptionData CreatureRoom::Controls[CREATURE_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_CREATURE"}, //
	{"LH_SCROLL_FIGHT"},    //
	{"LH_SCROLL_LIKES"},    //
	{"LH_SCROLL_MAGIC"},    //
};

void CreatureRoomCamera::Init(char* file_name)
{
	InnerCamera::Init(file_name);
	DoorHit = INNER_CAMERA_HIT_NONE;
	ClickedDoor = -1;
	ZoomProgress = 0.0f;
	CurrentZoom = 0.0f;
	TargetZoom = 0.0f;
	FocusedGroup = CREATURE_ROOM_GROUP_NONE;
	Pitch = 0.0f;
	Heading = 0.0f;
	SavedPitch = 0.0f;
	SavedHeading = 0.0f;
}

void CreatureRoomCamera::Close()
{
	InnerCamera::Close();
}

void CreatureRoomCamera::Update(InnerRoom* room, float delta_time, int mouse_message, int mouse_y, const LHCoord& coord,
                                bool mouse_down)
{
	InnerCamera::Update(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
}

void CreatureRoomCamera::UpdateState(InnerRoom* room, float delta_time, int mouse_message, int mouse_y,
                                     const LHCoord& coord, bool mouse_down)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_FREE:
			ClickedDoor = -1;
			lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &CameraPosition, &CameraFocus);
			SavedPosition = CameraPosition;
			GCamera::GetHeadingAndPitchFromPoints(CameraPosition, CameraFocus, &Heading, &Pitch);
			SavedHeading = Heading;
			SavedPitch = Pitch;
			State = NextState;
			PitchDelta = 0.0f;
			HeadingDelta = 0.0f;
			CurrentZoom = 0.0f;
			TargetZoom = 0.0f;
			FocusedGroup = CREATURE_ROOM_GROUP_NONE;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
}

// BW1W120 00de19f0
static LHPoint ExitDoorFocus(229.0f, 2.0f, -40.0f);
// BW1W120 00de19e0
static LHPoint ExitDoorPosition(207.0f, 2.0f, -11.0f);

void CreatureRoomCamera::FocusOnGroup(InnerRoom* room, int group)
{
	if (group == CREATURE_ROOM_GROUP_EXIT)
	{
		return;
	}
	if (group == CREATURE_ROOM_GROUP_EXIT_DOOR)
	{
		Focus = ExitDoorFocus;
		Position = ExitDoorPosition;
		Temple::FadeLevel = 0.0f;
		Temple::FadeTarget = 1.0f;
		Temple::FadeColour = LH3D_COLOR_WHITE;
		Temple::FadeCount = 0;
	}
	else
	{
		room->Mesh->GetEMetricsData();
		room->Object->GetExtraPos(CREATURE_ROOM_CAMERA_POSITION + group - CREATURE_ROOM_GROUP_CREATURE, &Position);
		room->Object->GetExtraPos(CREATURE_ROOM_CAMERA_FOCUS + group - CREATURE_ROOM_GROUP_CREATURE, &Focus);
	}
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		if (group == CREATURE_ROOM_GROUP_ATTACK_DUMMIES)
		{
			Temple::StartTempleScript(CREATURE_ROOM_ATTACK_DUMMIES_HELP_SCRIPT);
		}
		else if (group == CREATURE_ROOM_GROUP_MAGIC_PLINTHS)
		{
			Temple::StartTempleScript(CREATURE_ROOM_MAGIC_PLINTHS_HELP_SCRIPT);
		}
	}
	TargetZoom = 1.0f;
	FocusedGroup = (CREATURE_ROOM_GROUP)group;
}

void CreatureRoomCamera::CalcPosFoc(LHPoint* pos, LHPoint* foc, InnerRoom* room)
{
	LHPoint positionPoint;
	LHPoint focusPoint;
	focusPoint = SavedPosition;
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&positionPoint, focusPoint, CREATURE_ROOM_CAMERA_DISTANCE,
	                                                  Heading, Pitch);
	focusPoint += (focusPoint - positionPoint);
	positionPoint = SavedPosition;
	if (CurrentZoom != 0.0f)
	{
		positionPoint += (Position - positionPoint) * CurrentZoom;
		focusPoint += (Focus - focusPoint) * CurrentZoom;
		if (CurrentZoom == 1.0f)
		{
			GCamera::GetHeadingAndPitchFromPoints(SavedPosition, focusPoint, &Heading, &Pitch);
		}
	}
	if (ZoomProgress > 0.0f)
	{
		CLAMP(ZoomProgress, 0.0f, 1.0f);
		float scale = (1.0 - cos(ZoomProgress * PI_F)) * 0.5;
		positionPoint += (ZoomPosition - positionPoint) * scale;
		focusPoint += (ZoomFocus - focusPoint) * scale;
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*pos = positionPoint;
	*foc = focusPoint;
}

// BW1W120 0099ec04
static const int GroupHitSize[][2] = {
	{0, 0},   //
	{45, 60}, //
	{65, 35}, //
	{65, 35}, //
	{40, 50}, //
};

void CreatureRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int mouse_message, int mouse_y,
                                    const LHCoord& coord, bool mouse_down)
{
	int door = CalcDoorHit(room, coord, CREATURE_ROOM_CAMERA_DOOR_RANGE, false);
	HighlightedDoor = door == TEMPLE_ROOM_WORLD ? door : -1;
	BlendToCameraPosition = true;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &CameraPosition, &CameraFocus);
	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * CREATURE_ROOM_CAMERA_ZOOM_OUT_RATE;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}

	// BW1W120 00de19d0
	static LHCoord lastCoord;
	if (FocusedGroup != CREATURE_ROOM_GROUP_EXIT_DOOR && Temple::FadeCount == 0 && Temple::FadeTarget == 1.0f)
	{
		Temple::FadeTarget = 0.0f;
	}

	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED:
		if (ClickedDoor < 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		ZoomProgress += delta_time * CREATURE_ROOM_CAMERA_FOCUS_IN_RATE;
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (mouse_message != 0 || GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			GGame::g_game->script->StopScript(CREATURE_ROOM_CREATURE_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_LIKES_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_MAGIC_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_FIGHT_SCROLL_HELP_SCRIPT);
			NextState = INNER_CAMERA_STATE_FREE;
		}
		break;
	case INNER_CAMERA_STATE_FREE: {
		if (ClickedDoor >= 0)
		{
			NextState = INNER_CAMERA_STATE_FOCUSED;
		}
		LHPoint hand = TempleRoom::HandPos;
		float   distance = hand.GetRange(LHPoint(LH3DTech::GetCameraPosition()));
		if (hand.GetNorme() < CREATURE_ROOM_CAMERA_HAND_RANGE &&
		    ((!PrevMouseMessage && mouse_message && door == TEMPLE_ROOM_WORLD) ||
		     (mouse_message && door == DoorHit && distance < CREATURE_ROOM_CAMERA_NEAR_DOOR)))
		{
			DoorHit = door;
			DoorOffsets[0] = CREATURE_ROOM_CAMERA_EXIT_POSITION;
			DoorOffsets[1] = CREATURE_ROOM_CAMERA_EXIT_FOCUS;
			LHMatrix rotation;
			rotation.SetRotationY(DoorHit * QUARTER_PI_F);
			rotation.TransformPoint(DoorOffsets[0]);
			rotation.TransformPoint(DoorOffsets[1]);
			DoorPosition = (DoorOffsets[0] + current_pos) * 0.5f;
			DoorFocus = (DoorOffsets[1] + CurrentFoc) * 0.5f;
			DoorPosition.y = DoorOffsets[0].y;
			NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
			TargetRoom = TEMPLE_ROOM_WORLD;
			TargetZoom = 0.0f;
			FocusedGroup = CREATURE_ROOM_GROUP_NONE;
		}

		int hit = 0;
		int first = CREATURE_ROOM_CAMERA_FOCUS + (GGame::g_game->MyPlayer()->GetCreature() == NULL);
		for (int index = first; index <= CREATURE_ROOM_CAMERA_FOCUS + CREATURE_ROOM_GROUP_EXIT; index++)
		{
			LHPoint point;
			if (index == CREATURE_ROOM_CAMERA_FOCUS + CREATURE_ROOM_GROUP_EXIT)
			{
				point = ExitDoorFocus;
			}
			else
			{
				room->Object->GetExtraPos(index, &point);
			}
			if (index == CREATURE_ROOM_CAMERA_FOCUS && CreatureRoom::HandOnCreature)
			{
				hit = index;
				break;
			}
			int mouseX, mouseY;
#ifdef VERSION_BW1W130
			if (LHSystem::GloveActive)
			{
				mouseX = nXPos;
				mouseY = nYPos;
			}
			else
#endif
			{
				mouseX = LHSys.mouse.Pos().x;
				mouseY = LHSys.mouse.Pos().y;
			}
			int   x, y;
			float depth;
			if (LH3DTech::ProjectPoint(&point, &x, &y, &depth))
			{
				if (index == CREATURE_ROOM_CAMERA_FOCUS)
				{
					y += CREATURE_ROOM_CAMERA_CREATURE_OFFSET;
				}
				int halfWidth = GroupHitSize[index - CREATURE_ROOM_CAMERA_FOCUS][0];
				int halfHeight = GroupHitSize[index - CREATURE_ROOM_CAMERA_FOCUS][1];
				if (mouseX >= x - halfWidth && mouseX <= x + halfWidth && mouseY >= y - halfHeight &&
				    mouseY <= y + halfHeight)
				{
					hit = index;
				}
			}
		}
		HighlightedGroup = hit ? (CREATURE_ROOM_GROUP)(hit - CREATURE_ROOM_CAMERA_FOCUS) : CREATURE_ROOM_GROUP_NONE;
		HighlightedGroupIndex = hit ? hit - CREATURE_ROOM_CAMERA_FOCUS : CREATURE_ROOM_CAMERA_NO_HIT;
		if (mouse_message && !PrevMouseMessage)
		{
			TargetZoom = 0.0f;
			if (FocusedGroup != CREATURE_ROOM_GROUP_CREATURE)
			{
				FocusedGroup = CREATURE_ROOM_GROUP_NONE;
			}
			SavedPitch = Pitch;
			SavedHeading = Heading;
			Dragging = false;
		}
		if (FocusedGroup == CREATURE_ROOM_GROUP_CREATURE && !FrontEnd::TattooDialog->IsVisible())
		{
			FocusedGroup = CREATURE_ROOM_GROUP_NONE;
		}
		if ((!mouse_message && PrevMouseMessage) || mouse_message == CREATURE_ROOM_CAMERA_DOUBLE_CLICK)
		{
			SavedPitch = Pitch;
			SavedHeading = Heading;
			if (!Dragging && CurrentZoom == 0.0f && hit)
			{
				FocusOnGroup(room, hit - CREATURE_ROOM_CAMERA_FOCUS + CREATURE_ROOM_GROUP_CREATURE);
			}
		}

		int width = LHSys.screen.Width();
		if (mouse_message)
		{
			float dx = (LastCoordX - coord.x) / (float)width;
			float dy = (LastCoordY - coord.y) / (float)width;
			if (fabs(dx) > CREATURE_ROOM_CAMERA_DRAG_THRESHOLD / (float)width ||
			    fabs(dy) > CREATURE_ROOM_CAMERA_DRAG_THRESHOLD / (float)width)
			{
				Dragging = true;
			}
			float scale = tan(LH3DTech::g_camera.fov * 0.5f) * 2.0f;
			Heading = SavedHeading + dx * scale;
			Pitch = SavedPitch + dy * scale;
		}

		CREATURE_ROOM_GROUP group = FocusedGroup;
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
		{
			HeadingDelta -= delta_time * CREATURE_ROOM_CAMERA_KEY_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
		{
			HeadingDelta += delta_time * CREATURE_ROOM_CAMERA_KEY_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
		{
			PitchDelta -= delta_time * CREATURE_ROOM_CAMERA_KEY_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			PitchDelta += delta_time * CREATURE_ROOM_CAMERA_KEY_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}

		FocusedGroup = group;
		Heading += HeadingDelta;
		Pitch += PitchDelta;
		SavedHeading += HeadingDelta;
		SavedPitch += PitchDelta;
		SavedPitch = CLAMPED(SavedPitch, -CREATURE_ROOM_CAMERA_PITCH_LIMIT, CREATURE_ROOM_CAMERA_PITCH_LIMIT);
		WRAP(SavedHeading, 0.0f, TWO_PI, TWO_PI);
		Pitch = CLAMPED(Pitch, -CREATURE_ROOM_CAMERA_PITCH_LIMIT, CREATURE_ROOM_CAMERA_PITCH_LIMIT);
		WRAP(Heading, 0.0f, TWO_PI, TWO_PI);
		ZoomScale.x = ZoomScale.y =
			CREATURE_ROOM_CAMERA_BLEND_TIME + CurrentZoom * CREATURE_ROOM_CAMERA_ZOOM_BLEND_TIME;
		float damping = expf(-CREATURE_ROOM_CAMERA_DAMPING * delta_time);
		HeadingDelta *= damping;
		PitchDelta *= damping;
		if (CurrentZoom < TargetZoom)
		{
			CurrentZoom += delta_time;
			if (CurrentZoom > TargetZoom)
			{
				CurrentZoom = TargetZoom;
			}
			if (CurrentZoom == 1.0f && FocusedGroup == CREATURE_ROOM_GROUP_EXIT_DOOR)
			{
				Temple::FadeLevel = 1.0f;
				Temple::FadeTarget = 0.0f;
				Temple::FadeColour = LH3D_COLOR_WHITE;
				Temple::FadeCount = 0;
				Temple::LeaveCitadel = true;
			}
		}
		else if (CurrentZoom > TargetZoom)
		{
			CurrentZoom -= delta_time * CREATURE_ROOM_CAMERA_UNFOCUS_RATE;
			if (CurrentZoom < TargetZoom)
			{
				CurrentZoom = TargetZoom;
			}
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		break;
	}
	default:
		InnerCamera::UpdateMain(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
		break;
	}
	lastCoord = coord;
}
