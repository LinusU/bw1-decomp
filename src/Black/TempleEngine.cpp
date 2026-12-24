#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */
#include <math.h>   /* For cos */
#include <string.h> /* For memset */
#include <windows.h>

#include <chlasm/LHSample.h> /* For enum LH_SAMPLE */

#include <Lionhead/LH3DLib/development/Glow.h>              /* For class GlowManager, class VolLightManager */
#include <Lionhead/LH3DLib/development/LH3DCamera.h>        /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DColor.h>         /* For LH3D_COLOR_RGB_MASK */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DLine.h>          /* For struct LH3DLine */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F, TWO_PI, HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>  /* For class LH3DStaticObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "Audio.h"       /* For class GAudio */
#include "ControlMap.h"  /* For struct ControlMap */
#include "Game.h"        /* For class GGame */
#include "Global.h"      /* For struct GGlobal */
#include "InnerCamera.h" /* For struct InnerCamera */
#include "MiniMap.h"     /* For class MiniMap */
#include "Temple.h"      /* For struct Temple */
#include "TempleRoom.h"  /* For struct InnerRoom */

#define NUM_WOOSHES (LH_SAMPLE_G_WOOSH_04 - LH_SAMPLE_G_WOOSH_01 + 1)

#define DEBUG_CIRCLE_SEGMENTS      32
#define DEBUG_CIRCLE_SEGMENT_ANGLE (TWO_PI / DEBUG_CIRCLE_SEGMENTS)

#define INNER_CAMERA_HIT_NEAR_DISTANCE  16.0f
#define INNER_CAMERA_DOOR_MIN_HEIGHT    7.0f
#define INNER_CAMERA_DOOR_MAX_HEIGHT    23.0f
#define INNER_CAMERA_DOOR_ANGLE_OFFSET  (TWO_PI + INNER_CAMERA_DOOR_CENTRE / 2)
#define INNER_CAMERA_DOOR_SLOT_ANGLE    (PI_F / 4)
#define INNER_CAMERA_DOOR_CENTRE        0.35f
#define INNER_CAMERA_DOOR_WIDE_MARGIN   0.1f
#define INNER_CAMERA_DOOR_NARROW_MARGIN 0.13f
#define INNER_CAMERA_DOOR_SLOTS         8

#define INNER_ROOM_DOOR_OPEN_ANGLE    (PI_F * 2 / 9)
#define INNER_ROOM_DOOR_END_POSITION  2.0f
#define INNER_ROOM_DOOR_FAST_SPEED    2.0f
#define INNER_ROOM_DOOR_OPEN_POSITION 1.0f
#define INNER_ROOM_DOOR_REOPEN_MARGIN 0.01f
#define INNER_ROOM_NUM_DOOR_MATRICES  32
#define INNER_ROOM_DEFAULT_RADIUS     45.0f

#define MINI_MAP_TEXTURE_FLAGS   0x44
#define MINI_MAP_TEXTURE_ID      0xffffffff
#define MINI_MAP_FULL_VISIBILITY 0xff

inline void PlayDoorSound(unsigned long sample)
{
	GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
}

inline void MirrorObject(LH3DObject* object)
{
	object->matrix.PreScale(1.0f, -1.0f, 1.0f);
}

int InnerRoom::CurrentDoor = -1;

void DrawCircleXZ(const LHPoint& centre, float radius, float offset, LH3DColor* colour)
{
	LHPoint previous = LHPoint(0.0f, offset, radius) + centre;
	for (int i = 1; i <= DEBUG_CIRCLE_SEGMENTS; i++)
	{
		float   angle = i * DEBUG_CIRCLE_SEGMENT_ANGLE;
		LHPoint next = LHPoint(sin(angle) * radius, offset, cos(angle) * radius) + centre;
		LH3DLine::AddLine(previous, next, colour, NULL);
		previous = next;
	}
}

void DrawCircleXY(const LHPoint& centre, float radius, float offset, LH3DColor* colour)
{
	LHPoint previous = LHPoint(0.0f, radius, offset) + centre;
	for (int i = 1; i <= DEBUG_CIRCLE_SEGMENTS; i++)
	{
		float   angle = i * DEBUG_CIRCLE_SEGMENT_ANGLE;
		LHPoint next = LHPoint(sin(angle) * radius, cos(angle) * radius, offset) + centre;
		LH3DLine::AddLine(previous, next, colour, NULL);
		previous = next;
	}
}

void DrawCircleYZ(const LHPoint& centre, float radius, float offset, LH3DColor* colour)
{
	LHPoint previous = LHPoint(offset, 0.0f, radius) + centre;
	for (int i = 1; i <= DEBUG_CIRCLE_SEGMENTS; i++)
	{
		float   angle = i * DEBUG_CIRCLE_SEGMENT_ANGLE;
		LHPoint next = LHPoint(offset, sin(angle) * radius, cos(angle) * radius) + centre;
		LH3DLine::AddLine(previous, next, colour, NULL);
		previous = next;
	}
}

void DrawSphere(const LHPoint& centre, float radius, LH3DColor* colour)
{
	DrawCircleXZ(centre, radius, 0.0f, colour);
	DrawCircleXY(centre, radius, 0.0f, colour);
	DrawCircleYZ(centre, radius, 0.0f, colour);
}

void InnerRoom::UpdateDoorState(float delta_time)
{
	if (CurrentDoor >= 0)
	{
		if (Temple::DoorPosition < INNER_ROOM_DOOR_OPEN_POSITION)
		{
			bool wasClosed = Temple::DoorPosition <= 0.0f;
			Temple::DoorPosition += Temple::DoorSpeed * delta_time;
			bool isClosed = Temple::DoorPosition <= 0.0f;
			if (wasClosed != isClosed && wasClosed)
			{
				PlayDoorSound(LH_SAMPLE_G_CITADELDOOROPEN_01);
			}
			if (Temple::DoorPosition > INNER_ROOM_DOOR_OPEN_POSITION)
			{
				Temple::DoorPosition = INNER_ROOM_DOOR_OPEN_POSITION;
			}
		}
		else if (Temple::DoorPosition > INNER_ROOM_DOOR_OPEN_POSITION)
		{
			Temple::DoorPosition += Temple::DoorSpeed * delta_time;
			if (Temple::DoorPosition > INNER_ROOM_DOOR_END_POSITION)
			{
				Temple::DoorPosition = 0.0f;
				CurrentDoor = -1;
			}
		}
	}
	else
	{
		Temple::DoorPosition = 0.0f;
	}
	SetDoorMatrices();
}

void InnerRoom::SetDoorMatrices()
{
	float angle = 0.0f;
	if (Temple::DoorPosition > 0.0f && Temple::DoorPosition < INNER_ROOM_DOOR_END_POSITION)
	{
		angle = (float)((1.0 - cos(Temple::DoorPosition * PI_F)) * INNER_ROOM_DOOR_OPEN_ANGLE);
	}
	for (int i = 0; i < INNER_ROOM_NUM_DOOR_MATRICES; i++)
	{
		if (i == CurrentDoor)
		{
			LH3DMesh::g_my_list_matrix[i].SetRotationY(-angle);
		}
		else if (i == CurrentDoor + 1)
		{
			LH3DMesh::g_my_list_matrix[i].SetRotationY(angle);
		}
		else
		{
			LH3DMesh::g_my_list_matrix[i].SetIdentity();
		}
	}
}

void InnerRoom::OpenDoor(int door, float position, float speed)
{
	Temple::DoorSpeed = speed;
	if (Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION && CurrentDoor == door)
	{
		return;
	}
	Temple::DoorPosition = position;
	if (door >= 0)
	{
		CurrentDoor = door;
	}
}

void InnerRoom::FastCloseDoor()
{
	if (CurrentDoor >= 0)
	{
		PlayDoorSound(LH_SAMPLE_G_CITADELDOORCLOSE_02);
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION;
		Temple::DoorSpeed = INNER_ROOM_DOOR_FAST_SPEED;
	}
}

void InnerRoom::CloseDoor(int door, float speed)
{
	if (door >= 0)
	{
		CurrentDoor = door;
	}
	if (CurrentDoor >= 0 && Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION)
	{
		PlayDoorSound(LH_SAMPLE_G_CITADELDOORCLOSE_02);
		Temple::DoorSpeed = speed;
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION - Temple::DoorPosition;
		if (Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION)
		{
			Temple::DoorPosition += INNER_ROOM_DOOR_REOPEN_MARGIN;
		}
	}
}

InnerRoom::InnerRoom()
{
	Position = LHPoint(0.0f, 0.0f, 0.0f);
	HasFloor = true;
	Radius = INNER_ROOM_DEFAULT_RADIUS;
	Mesh = FloorMesh = NULL;
	Object = FloorObject = NULL;
	Glow = NULL;
	VolLights = NULL;
}

InnerRoom::~InnerRoom()
{
	CloseLights();
	CloseMesh();
}

void InnerRoom::InitLights(char* name)
{
	CloseLights();
	VolLights = NEW(193) VolLightManager;
	VolLights->Init(Object, 1.0f);
	Glow = NEW(195) GlowManager;
	Glow->Load(name);
}

void InnerRoom::CloseLights()
{
	delete Glow;
	delete VolLights;
	Glow = NULL;
	VolLights = NULL;
}

void InnerRoom::InitMesh(const LHPoint& position, char* mesh_name, char* floor_mesh_name)
{
	CloseMesh();
	Mesh = LH3DMesh::CreateFromHD(mesh_name, false);
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(Mesh, NULL, NULL);
	Object->SetDynamicLighting(false);
	Object->SetPosition(position, 0.0f, 1.0f);
	if (floor_mesh_name != NULL)
	{
		FloorMesh = LH3DMesh::CreateFromHD(floor_mesh_name, false);
		FloorObject = LH3DObject::Create(LH3DObject::STATIC);
		FloorObject->SetMesh(FloorMesh, NULL, NULL);
		FloorObject->SetDynamicLighting(false);
		FloorObject->SetPosition(position, 0.0f, 1.0f);
	}
}

void InnerRoom::CloseMesh()
{
	if (Mesh != NULL)
	{
		Mesh->Release();
	}
	if (Object != NULL)
	{
		Object->Release();
	}
	if (FloorMesh != NULL)
	{
		FloorMesh->Release();
	}
	if (FloorObject != NULL)
	{
		FloorObject->Release();
	}
	Mesh = FloorMesh = NULL;
	Object = FloorObject = NULL;
}

int InnerRoom::Draw(bool reflection, SubMeshDrawData* sub_mesh_data, int num_sub_meshes)
{
	int result = -1;
	if (FloorObject != NULL && reflection)
	{
		MirrorObject(Object);
		Object->SetNeedClipping(true);
		static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes,
			LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, true, false);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		MirrorObject(Object);
	}
	if (!reflection)
	{
		Object->SetNeedClipping(true);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		result = static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes,
			LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, false, true);
	}
	return result;
}

void InnerRoom::DrawFloor(int alpha)
{
	if (FloorObject == NULL)
	{
		return;
	}
	FloorObject->SetNeedClipping(true);
	FloorObject->SetColorSpecular((Temple::CitadelColour.GetColor() & LH3D_COLOR_RGB_MASK) + (alpha << 24),
	                              Temple::CitadelSpecular.GetColor());
	FloorObject->SetDrawWithGlobalAlpha(true);
	static_cast<LH3DStaticObject*>(FloorObject)
		->DrawLightMap(
			NULL, 0, LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, false, false);
}

void InnerRoom::DrawGlow(bool reflection)
{
	if (!LH3DLevelOfDetail::g_citadellod.Glows)
	{
		return;
	}
	if (FloorObject != NULL && reflection)
	{
		MirrorObject(Object);
		Glow->Draw(Object, 1.0f, false);
		MirrorObject(Object);
	}
	if (!reflection && LH3DLevelOfDetail::g_citadellod.VolumeLight)
	{
		Glow->Draw(Object, 1.0f, true);
		VolLights->Draw();
	}
}

void InnerCamera::FocusOnSubMesh(LH3DMesh* mesh, int sub_mesh, float offset_x, float offset_y, float offset_z)
{
	ClickedDoor = sub_mesh;
	if (sub_mesh >= 0)
	{
		SubmeshNameData* submeshNames = (SubmeshNameData*)mesh->GetNameData();
		if (submeshNames != NULL)
		{
			SubmeshName& submesh = submeshNames->Names[sub_mesh];
			LHPoint      focus = (submesh.BoxMin + submesh.BoxMax) * 0.5f;
			LHPoint      position = focus + LHPoint(offset_x, offset_y, offset_z);
			submesh.Transform.TransformPoint(position);
			submesh.Transform.TransformPoint(focus);
			ZoomPosition = position;
			ZoomFocus = focus;
			if (State != INNER_CAMERA_STATE_FOCUSED)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_WOOSH_01 + GetTickCount() % NUM_WOOSHES,
				                                       LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
			}
		}
	}
}

void InnerCamera::TriggerIntro(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	State = INNER_CAMERA_STATE_INTRO;
	StateTime = 0.0f;
	IntroTime = 0.0f;
	if (snap)
	{
		BlendFromIntroStart = true;
		IntroStartPosition.SetPosition(LHPoint(LH3DTech::GetCameraPosition()));
		IntroStartFocus.SetPosition(LHPoint(LH3DTech::GetCameraTarget()));
		if (position != NULL)
		{
			IntroStartPosition = *position;
			ZoomerPos = *position;
		}
		if (focus != NULL)
		{
			IntroStartFocus = *focus;
			ZoomerFoc = *focus;
		}
	}
}

bool InnerCamera::RayCast(int x, int y, InnerRoom* room, float* distance, float* angle, float* height, bool* on_floor,
                          LHPoint* point)
{
	LHPoint origin;
	LHPoint direction;
	LH3DTech::Get3DPointFromScreen(LHCoord(x, y), direction, 0.0f);
	origin = LH3DTech::GetCameraPosition();
	direction -= room->Position;
	origin -= room->Position;
	direction -= origin;

	bool  floorHit = false;
	bool  wallHit = false;
	float floorTime;
	float wallTime;
	if (room->HasFloor && fabs(direction.y) > 0.01)
	{
		floorTime = -origin.y / direction.y;
		if (floorTime > 0.0f)
		{
			floorHit = true;
		}
	}

	LHPoint flatOrigin = origin;
	LHPoint flatDirection = direction;
	flatOrigin.y = 0.0f;
	flatDirection.y = 0.0f;
	float a = flatDirection * flatDirection;
	float b = 2.0f * (flatDirection * flatOrigin);
	float c = flatOrigin * flatOrigin - room->Radius * room->Radius;
	float discriminant = b * b - 4.0f * a * c;
	if (discriminant > 0.0f)
	{
		if (c < 0.0f)
		{
			wallTime = (-b + sqrt(discriminant)) / (2.0f * a);
		}
		else
		{
			wallTime = (-b - sqrt(discriminant)) / (2.0f * a);
		}
		if (wallTime > 0.0f)
		{
			wallHit = true;
		}
	}
	if (!wallHit && !floorHit)
	{
		return false;
	}
	if (wallHit == true && floorHit == true && wallTime < floorTime)
	{
		floorHit = false;
	}

	float time;
	if (floorHit)
	{
		if (on_floor != NULL)
		{
			*on_floor = true;
		}
		time = floorTime;
		HitNormal = LHPoint(0.0f, 1.0f, 0.0f);
	}
	else
	{
		if (on_floor != NULL)
		{
			*on_floor = false;
		}
		time = wallTime;
		HitNormal = direction * -1.0f;
		HitNormal.Normalize();
	}

	LHPoint hit = origin + direction * time;
	if (distance != NULL)
	{
		*distance = sqrt(hit.x * hit.x + hit.z * hit.z);
	}
	if (angle != NULL)
	{
		*angle = atan2(hit.z, hit.x);
	}
	hit += room->Position;
	if (point != NULL)
	{
		*point = hit;
	}
	if (height != NULL)
	{
		*height = hit.y;
	}
	return true;
}

void InnerCamera::UpdateMain(InnerRoom* room, float delta_time, int button_state, int right_button,
                             const LHCoord& coord, bool pressed_outside_control)
{
	NextState = State;
	switch (State)
	{
	case INNER_CAMERA_STATE_INTRO: {
		StateTime += delta_time;
		IntroTime += delta_time;
		if (IntroTime > 0.4f)
		{
			InnerRoom::CloseDoor(-1, 1.6f);
		}
		lh3dcamera->GetCamera(NULL, StateTime * 1000.0f, &current_pos, &CurrentFoc);
		ZoomScale.x = ZoomScale.y = 0.5f;
		float duration = lh3dcamera->Duration * 0.001f;
		if (StateTime > duration + 0.5f)
		{
			NextState = INNER_CAMERA_STATE_FREE;
		}
		if (button_state != 0 && PrevMouseMessage == 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
			Temple::FadeLevel = 1.0f;
		}
		float blend = StateTime - (duration - 1.0f);
		if (blend > 0.0f && BlendToCameraPosition)
		{
			LHPoint position;
			LHPoint focus;
			position = CameraPosition;
			focus = CameraFocus;
			if (blend > 1.0f)
			{
				blend = 1.0f;
			}
			current_pos = current_pos + (position - current_pos) * blend;
			CurrentFoc = CurrentFoc + (focus - CurrentFoc) * blend;
		}
		blend = (2.0f - IntroTime) * 0.5f;
		if (blend > 0.0f && BlendFromIntroStart)
		{
			IntroStartPosition.Update(delta_time);
			IntroStartFocus.Update(delta_time);
			LHPoint position;
			LHPoint focus;
			position = IntroStartPosition.GetCurrentValue();
			focus = IntroStartFocus.GetCurrentValue();
			if (blend > 1.0f)
			{
				blend = 1.0f;
			}
			current_pos = current_pos + (position - current_pos) * blend;
			CurrentFoc = CurrentFoc + (focus - CurrentFoc) * blend;
			ZoomScale.x *= 1.0f - blend;
			ZoomScale.y *= 1.0f - blend;
		}
		break;
	}
	case INNER_CAMERA_STATE_FLY: {
		LHMatrix orientation = LH3DTech::g_world_to_camera;
		if (LHSystem::GetKeyboard().IsKeyDown(KB_A))
		{
			Velocity.x += orientation._13 * delta_time * 50.0f;
			Velocity.y += orientation._23 * delta_time * 50.0f;
			Velocity.z += orientation._33 * delta_time * 50.0f;
		}
		if (LHSystem::GetKeyboard().IsKeyDown(KB_Z))
		{
			Velocity.x -= orientation._13 * delta_time * 50.0f;
			Velocity.y -= orientation._23 * delta_time * 50.0f;
			Velocity.z -= orientation._33 * delta_time * 50.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
		{
			Rotation.x -= delta_time * 0.1f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
		{
			Rotation.x += delta_time * 0.1f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
		{
			Rotation.y += delta_time * 0.1f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			Rotation.y -= delta_time * 0.1f;
		}
		Velocity *= exp(delta_time * -2.0f);
		Rotation *= exp(delta_time * -2.0f);
		LHMatrix turn;
		turn.SetIdentity();
		turn.SetYXZMatrixOnly(Rotation.x, Rotation.y, 0.0f);
		orientation.PostMultiply(turn);
		current_pos = ZoomerPos.GetCurrentValue() + Velocity * delta_time;
		CurrentFoc = current_pos + LHPoint(orientation._13, orientation._23, orientation._33) * 10.0f;
		ZoomScale.x = ZoomScale.y = 0.0f;
		break;
	}
	case INNER_CAMERA_STATE_THROUGH_DOOR:
		if (button_state != 0 && PrevMouseMessage == 0)
		{
			ExitMode = INNER_CAMERA_EXIT_MODE_FADE_TO_ROOM;
		}
		if (ExitMode == INNER_CAMERA_EXIT_MODE_NONE && StateTime > 1.5f)
		{
			current_pos = DoorOffsets[0];
			CurrentFoc = DoorOffsets[1];
			ZoomerPos.SetDestinationWithTime(current_pos, 7.0f);
			ZoomerFoc.SetDestinationWithTime(CurrentFoc, 7.0f);
			ExitMode = INNER_CAMERA_EXIT_MODE_TO_ROOM;
		}
		StateTime += delta_time;
		ZoomScale.x = ZoomScale.y = 3.0f;
		if (StateTime > 5.0f)
		{
			ExitMode = INNER_CAMERA_EXIT_MODE_TO_LAND;
		}
		BlendToCurrent = false;
		break;
	default:
		NextState = INNER_CAMERA_STATE_FLY;
		break;
	}
}

int InnerCamera::UpdateState(InnerRoom* room, float delta_time, int button_state, int right_button,
                             const LHCoord& coord, bool pressed_outside_control)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_INTRO:
			StateTime = 0.0f;
			IntroTime = 0.0f;
			State = NextState;
			break;
		case INNER_CAMERA_STATE_FREE:
			NextState = INNER_CAMERA_STATE_FLY;
		case INNER_CAMERA_STATE_FLY:
			Rotation = Velocity = LHPoint(0.0f, 0.0f, 0.0f);
			State = NextState;
			break;
		case INNER_CAMERA_STATE_THROUGH_DOOR:
			StateTime = 0.0f;
			ExitMode = INNER_CAMERA_EXIT_MODE_NONE;
			current_pos = DoorCameraPosition;
			CurrentFoc = DoorCameraFocus;
			ZoomerPos.SetDestinationWithTime(current_pos, 3.0f);
			ZoomerFoc.SetDestinationWithTime(CurrentFoc, 3.0f);
			BlendToCurrent = false;
			State = NextState;
			break;
		}
	}
	return -1;
}

void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(HALF_PI_F);
	LH3DTech::SetNearClipping(INNER_CAMERA_NEAR_CLIP);
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

uint32_t InnerCamera::CalcDoorHit(InnerRoom* room, LHCoord coord, float radius, bool wide_door)
{
	LHPoint savedPosition = room->Position;
	float   savedRadius = room->Radius;
	room->Position = LHPoint(0.0f, 0.0f, 0.0f);
	room->Radius = radius;
	int   door = -1;
	float margin = wide_door ? INNER_CAMERA_DOOR_WIDE_MARGIN : INNER_CAMERA_DOOR_NARROW_MARGIN;
	if (State == INNER_CAMERA_STATE_FREE)
	{
		InnerRoom::FastCloseDoor();
	}
	float   hitDistance;
	float   hitAngle;
	float   hitHeight;
	bool    onFloor;
	LHPoint hitPoint;
	if (RayCast(coord.x, coord.y, room, &hitDistance, &hitAngle, &hitHeight, &onFloor, &hitPoint) &&
	    hitDistance > INNER_CAMERA_HIT_NEAR_DISTANCE && !onFloor && hitHeight > INNER_CAMERA_DOOR_MIN_HEIGHT &&
	    hitHeight < INNER_CAMERA_DOOR_MAX_HEIGHT)
	{
		float slotAngle = hitAngle + INNER_CAMERA_DOOR_ANGLE_OFFSET;
		for (door = 0; slotAngle > INNER_CAMERA_DOOR_SLOT_ANGLE; door++)
		{
			slotAngle -= INNER_CAMERA_DOOR_SLOT_ANGLE;
		}
		if (slotAngle < INNER_CAMERA_DOOR_CENTRE - margin && slotAngle > margin)
		{
			door &= INNER_CAMERA_DOOR_SLOTS - 1;
		}
		else
		{
			door = -1;
		}
	}
	room->Position = savedPosition;
	room->Radius = savedRadius;
	return door;
}

int InnerCamera::Update(InnerRoom* room, float delta_time, int button_state, int right_button, const LHCoord& coord,
                        bool pressed_outside_control)
{
	right_button = LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN;
	if ((!pressed_outside_control || Temple::FadeLevel > 0.2f) && button_state == 1)
	{
		button_state = 0;
	}
	PreDraw();
	ZoomScale.y = ZoomScale.x = 0.5f;
	BlendToCurrent = true;
	MouseHitType = INNER_CAMERA_HIT_NONE;
	if (RayCast(coord.x, coord.y, room, &MouseHitDistance, &MouseHitAngle, &MouseHitHeight, &MouseOnFloor,
	            &MouseHitPos))
	{
		if (MouseHitDistance < INNER_CAMERA_HIT_NEAR_DISTANCE)
		{
			MouseHitType = INNER_CAMERA_HIT_NEAR;
		}
		else
		{
			MouseHitType = MouseOnFloor ? INNER_CAMERA_HIT_FLOOR : INNER_CAMERA_HIT_WALL;
		}
	}
	uint16_t halfWidth = LHSystem::GetScreen().Width() / 2;
	MouseOffsetX = (float)coord.x / halfWidth - 1.0f;
	uint16_t halfHeight = LHSystem::GetScreen().Height() / 2;
	MouseOffsetY = (float)coord.y / halfHeight - 1.0f;
	if (button_state != 0 && PrevMouseMessage == 0)
	{
		ClickHitType = MouseHitType;
		ClickHitDistance = MouseHitDistance;
		ClickHitAngle = MouseHitAngle;
		ClickHitHeight = MouseHitHeight;
		ClickHitPos = MouseHitPos;
		LastCoordX = coord.x;
		LastCoordY = coord.y;
	}
	if (right_button != 0 && PrevMouseMessage == 0 && RightButtonDown == 0)
	{
		ClickHitType = MouseHitType;
		ClickHitDistance = MouseHitDistance;
		ClickHitAngle = MouseHitAngle;
		ClickHitHeight = MouseHitHeight;
		ClickHitPos = MouseHitPos;
		LastCoordX = coord.x;
		LastCoordY = coord.y;
	}
	UpdateMain(room, delta_time, button_state, right_button, coord, pressed_outside_control);
	int result = UpdateState(room, delta_time, button_state, right_button, coord, pressed_outside_control);
	if (BlendToCurrent)
	{
		ZoomerPos.SetDestinationWithTime(current_pos, ZoomScale.x);
		ZoomerFoc.SetDestinationWithTime(CurrentFoc, ZoomScale.y);
	}
	ZoomerPos.Update(delta_time);
	ZoomerFoc.Update(delta_time);
	PrevMouseMessage = button_state;
	RightButtonDown = right_button;
	return result;
}

void InnerCamera::Init(char* file_name)
{
	ClickedDoor = -1;
	ZoomProgress = 0.0f;
	BlendToCameraPosition = false;
	BlendFromIntroStart = false;
	Rotation = Velocity = LHPoint(0.0f, 0.0f, 0.0f);
	HighlightedDoor = -1;
	StateTime = 0.0f;
	IntroTime = 0.0f;
	ZoomerPos.SetPosition(LHPoint(LH3DTech::GetCameraPosition()));
	ZoomerFoc.SetPosition(LHPoint(LH3DTech::GetCameraTarget()));
	State = INNER_CAMERA_STATE_FREE;
	PrevMouseMessage = 0;
	if (file_name != NULL)
	{
		strcpy(filename, file_name);
		ReloadCamera(file_name);
		State = INNER_CAMERA_STATE_INTRO;
		LHPoint position;
		LHPoint focus;
		lh3dcamera->GetCamera(NULL, StateTime * 1000.0f, &position, &focus);
		ZoomerPos.SetPosition(position);
		ZoomerFoc.SetPosition(focus);
	}
}

void InnerCamera::ReloadCamera(char* file_name)
{
	if (file_name == NULL)
	{
		file_name = filename;
	}
	if (*file_name == '\0')
	{
		return;
	}
	if (lh3dcamera != NULL)
	{
		lh3dcamera->Release();
	}
	lh3dcamera = NULL;
	uint32_t length;
	LHFileLength(file_name, &length);
	void* data = LH3DMem::Alloc(length);
	LHLoadData(file_name, data, length, NULL);
	lh3dcamera = LH3DCamera::Create(data);
	LH3DMem::Free(data);
}

void InnerCamera::Close()
{
	if (lh3dcamera != NULL)
	{
		lh3dcamera->Release();
	}
	lh3dcamera = NULL;
}

InnerCamera::~InnerCamera()
{
	Close();
}

InnerCamera::InnerCamera()
{
	lh3dcamera = NULL;
	filename[0] = '\0';
}

void MiniMap::Close()
{
	Material->Release();
	Texture->Release();
}

void MiniMap::Init()
{
	memset(Cells, 0, sizeof(Cells));
	TextureFormat format;
	memset(&format, 0, sizeof(format));
	Texture = LH3DTexture::Create(NULL, MINI_MAP_TEXTURE_FLAGS, MINI_MAP_TEXTURE_ID, &format);
	Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, Texture);
	Material->Flags &= ~LH3DMaterial::FLAG_DOUBLE_SIDED;
	Material->Flags &= ~LH3DMaterial::FLAG_NEED_TILLING;
	PlayerColourFade = InfluenceFade = MINI_MAP_FULL_VISIBILITY;
}

void MiniMap::CalcPoint(LHPoint& point, float* land_x, float* land_z)
{
	float z = (OffsetZ * Scale + point.z) / Scale * MINI_MAP_METRES_PER_CELL;
	if (land_x != NULL)
	{
		*land_x = (OffsetX * Scale + point.x) / Scale * MINI_MAP_METRES_PER_CELL;
	}
	if (land_z != NULL)
	{
		*land_z = z;
	}
}
