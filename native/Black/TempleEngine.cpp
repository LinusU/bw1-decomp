// Native, non-matching implementations of the inner room and inner camera code that upstream has not decompiled yet.
// They follow the original control flow; the arithmetic is written with the Zoomer and LHMatrix helpers instead of the
// inlined x87 sequences.
#include <math.h>
#include <string.h>
#include <windows.h>

#include <chlasm/AudioSFX.h>
#include <chlasm/LHSample.h>
#include <Lionhead/LH3DLib/development/Glow.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include <Black/Audio.h>
#include <Black/ControlMap.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/InnerCamera.h>
#include <Black/Temple.h>
#include <Black/TempleRoom.h>

#define INNER_CAMERA_FOV               1.5707964f
#define INNER_CAMERA_NEAR_CLIP         0.2f
#define INNER_CAMERA_MILLISECONDS      1000.0f
#define INNER_CAMERA_INTRO_DOOR_CLOSE  0.4f
#define INNER_CAMERA_INTRO_DOOR_SPEED  1.6f
#define INNER_CAMERA_INTRO_END_PADDING 0.5f
#define INNER_CAMERA_INTRO_BLEND_START 1.0f
#define INNER_CAMERA_SNAP_BLEND_TIME   2.0f
#define INNER_CAMERA_SNAP_BLEND_SCALE  0.5f
#define INNER_CAMERA_ZOOM_TIME         0.5f
#define INNER_CAMERA_DOOR_ZOOM_TIME    3.0f
#define INNER_CAMERA_EXIT_ZOOM_TIME    7.0f
#define INNER_CAMERA_EXIT_OPEN_TIME    1.5f
#define INNER_CAMERA_EXIT_DONE_TIME    5.0f
#define INNER_CAMERA_FLY_ACCELERATION  50.0f
#define INNER_CAMERA_TURN_RATE         0.1f
#define INNER_CAMERA_DAMPING           -2.0f
#define INNER_CAMERA_LOOK_DISTANCE     10.0f
#define INNER_CAMERA_FADE_SKIP_LEVEL   1.0f
#define INNER_CAMERA_FADE_CLICK_LEVEL  0.2f

#define INNER_CAMERA_HIT_NEAR_DISTANCE 16.0f
#define INNER_CAMERA_DOOR_MIN_HEIGHT   7.0f
#define INNER_CAMERA_DOOR_MAX_HEIGHT   23.0f
#define INNER_CAMERA_DOOR_ANGLE_OFFSET 6.4581857f
#define INNER_CAMERA_DOOR_SLOT_ANGLE   0.7853982f
#define INNER_CAMERA_DOOR_CENTRE       0.35f
#define INNER_CAMERA_DOOR_NEAR_MARGIN  0.1f
#define INNER_CAMERA_DOOR_FAR_MARGIN   0.13f
#define INNER_CAMERA_DOOR_SLOTS        8
#define INNER_CAMERA_RAY_FLOOR_EPSILON 0.01f

#define INNER_ROOM_DOOR_OPEN_ANGLE    0.6981317
#define INNER_ROOM_DOOR_SOUND_OPEN    LH_SAMPLE_G_CITADELDOOROPEN_01
#define INNER_ROOM_DOOR_SOUND_CLOSE   LH_SAMPLE_G_CITADELDOORCLOSE_02
#define INNER_ROOM_DOOR_END_POSITION  2.0f
#define INNER_ROOM_DOOR_FAST_SPEED    2.0f
#define INNER_ROOM_DOOR_OPEN_POSITION 1.0f
#define INNER_ROOM_DOOR_REOPEN_MARGIN 0.01f
#define INNER_ROOM_NUM_DOOR_MATRICES  32
#define INNER_ROOM_DRAW_MODE_OTHER    4
#define INNER_ROOM_NO_SUB_MESH        -1

#define INNER_CAMERA_FOCUS_SOUND  LH_SAMPLE_G_WOOSH_01
#define INNER_CAMERA_FOCUS_SOUNDS 4

int InnerRoom::CurrentDoor = -1;

static void PlayDoorSound(unsigned long sample)
{
	GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
}

static void MirrorObject(LH3DObject* object)
{
	// Flips the object's up axis, which turns it upside down for the floor reflection.
	object->matrix._21 = -object->matrix._21;
	object->matrix._22 = -object->matrix._22;
	object->matrix._23 = -object->matrix._23;
}

// BW1W120 00795090 BW1M119 01544df0
InnerRoom::~InnerRoom()
{
	CloseLights();
	CloseMesh();
}

// BW1W120 007950b0 BW1M119 01544d10
void InnerRoom::InitLights(char* name)
{
	CloseLights();
	VolLights = NEW(193) VolLightManager;
	VolLights->NumLights = 0;
	VolLights->Lights = NULL;
	VolLights->Init(Object, 1.0f);
	Glow = NEW(195) GlowManager;
	Glow->Load(name);
}

// BW1W120 00795140 BW1M119 01544b70
void InnerRoom::CloseLights()
{
	if (Glow != NULL)
	{
		delete Glow;
	}
	if (VolLights != NULL)
	{
		if (VolLights->Lights != NULL)
		{
			for (int i = VolLights->NumLights - 1; i >= 0; i--)
			{
				VolLight& light = VolLights->Lights[i];
				for (int buffer = 0; buffer < 4; buffer++)
				{
					operator delete(light.Buffers[buffer]);
				}
				if (light.Material != NULL)
				{
					LH3DMaterial::g_count--;
					light.Material->texture = NULL;
					operator delete(light.Material);
				}
			}
			operator delete(VolLights->Lights);
		}
		operator delete(VolLights);
	}
	Glow = NULL;
	VolLights = NULL;
}

// BW1W120 00795210 BW1M119 01544980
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

// BW1W120 007952c0 BW1M119 015448b0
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
	Mesh = NULL;
	Object = NULL;
	FloorMesh = NULL;
	FloorObject = NULL;
}

// BW1W120 00795310 BW1M119 01544630
int InnerRoom::Draw(bool reflection, SubMeshDrawData* sub_mesh_data, int num_sub_meshes)
{
	int               result = INNER_ROOM_NO_SUB_MESH;
	LH3D_2ND_TEX_MODE mode =
		LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF;
	if (FloorObject != NULL && reflection)
	{
		MirrorObject(Object);
		Object->SetNeedClipping(true);
		static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes, mode, (LH3D_2ND_TEX_MODE)INNER_ROOM_DRAW_MODE_OTHER, true, false);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		MirrorObject(Object);
	}
	if (!reflection)
	{
		Object->SetNeedClipping(true);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		result = static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes, mode, (LH3D_2ND_TEX_MODE)INNER_ROOM_DRAW_MODE_OTHER, false, true);
	}
	return result;
}

// BW1W120 00795430 BW1M119 01544520
void InnerRoom::DrawFloor(int alpha)
{
	if (FloorObject == NULL)
	{
		return;
	}
	FloorObject->SetNeedClipping(true);
	FloorObject->SetColorSpecular((Temple::CitadelColour.GetColor() & 0xffffff) + (alpha << 24),
	                              Temple::CitadelSpecular.GetColor());
	FloorObject->SetDrawWithGlobalAlpha(true);
	static_cast<LH3DStaticObject*>(FloorObject)
		->DrawLightMap(
			NULL, 0, LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			(LH3D_2ND_TEX_MODE)INNER_ROOM_DRAW_MODE_OTHER, false, false);
}

// BW1W120 007954a0 BW1M119 015442d0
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

// BW1W120 00794e30 BW1M119 015450c0
void InnerRoom::SetDoorMatrices()
{
	float angle = 0.0f;
	if (Temple::DoorPosition > 0.0f && Temple::DoorPosition < INNER_ROOM_DOOR_END_POSITION)
	{
		angle = (float)((1.0 - cos(Temple::DoorPosition * PI_F)) * INNER_ROOM_DOOR_OPEN_ANGLE);
	}
	for (int i = 0; i < INNER_ROOM_NUM_DOOR_MATRICES; i++)
	{
		LHMatrix& matrix = LH3DMesh::g_my_list_matrix[i];
		matrix.SetIdentity();
		float door_angle = 0.0f;
		if (i == CurrentDoor)
		{
			door_angle = -angle;
		}
		else if (i == CurrentDoor + 1)
		{
			door_angle = angle;
		}
		else
		{
			continue;
		}
		matrix._11 = cosf(door_angle);
		matrix._33 = cosf(door_angle);
		matrix._13 = sinf(door_angle);
		matrix._31 = -sinf(door_angle);
	}
}

// BW1W120 00794f70 BW1M119 01544f90
void InnerRoom::FastCloseDoor()
{
	if (CurrentDoor >= 0)
	{
		PlayDoorSound(INNER_ROOM_DOOR_SOUND_CLOSE);
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION;
		Temple::DoorSpeed = INNER_ROOM_DOOR_FAST_SPEED;
	}
}

// BW1W120 00794ee0 BW1M119 01545270
void InnerRoom::UpdateDoorState(float delta_time)
{
	if (CurrentDoor < 0)
	{
		Temple::DoorPosition = 0.0f;
	}
	else if (Temple::DoorPosition < INNER_ROOM_DOOR_OPEN_POSITION)
	{
		bool was_closed = Temple::DoorPosition <= 0.0f;
		Temple::DoorPosition += Temple::DoorSpeed * delta_time;
		if (was_closed && Temple::DoorPosition > 0.0f)
		{
			PlayDoorSound(INNER_ROOM_DOOR_SOUND_OPEN);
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
	SetDoorMatrices();
}

// BW1W120 00794f10 BW1M119 01545040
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

// BW1W120 00794fb0
void InnerRoom::CloseDoor(int door, float speed)
{
	if (door >= 0)
	{
		CurrentDoor = door;
	}
	if (CurrentDoor >= 0 && Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION)
	{
		PlayDoorSound(INNER_ROOM_DOOR_SOUND_CLOSE);
		Temple::DoorSpeed = speed;
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION - Temple::DoorPosition;
		if (Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION)
		{
			Temple::DoorPosition += INNER_ROOM_DOOR_REOPEN_MARGIN;
		}
	}
}

// BW1W120 007974c0 BW1M119 015420d0
InnerCamera::~InnerCamera()
{
	Close();
}

// BW1W120 00797420 BW1M119 015421d0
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
	lh3dcamera = LH3DCamera::Create(data, false);
	LH3DMem::Free(data);
}

// BW1W120 007974a0 BW1M119 01542160
void InnerCamera::Close()
{
	if (lh3dcamera != NULL)
	{
		lh3dcamera->Release();
	}
	lh3dcamera = NULL;
}

// BW1W120 007885f0 BW1M119 0128b780
void InnerCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
}

// BW1W120 00797140 BW1M119 015422d0
void InnerCamera::Init(char* name)
{
	ZoomProgress = 0.0f;
	IntroBlend = false;
	SnapActive = false;
	Velocity = LHPoint(0.0f, 0.0f, 0.0f);
	StateTime = 0.0f;
	IntroTime = 0.0f;
	Rotation = LHPoint(0.0f, 0.0f, 0.0f);
	FocusedSubMesh = -1;
	HighlightedDoor = -1;
	ZoomerPos.SetPosition(LH3DTech::g_camera.pos);
	ZoomerFoc.SetPosition(LH3DTech::g_camera.foc);
	State = INNER_CAMERA_STATE_IDLE;
	PreviousClick = 0;
	if (name != NULL)
	{
		strcpy(filename, name);
		ReloadCamera(name);
		State = INNER_CAMERA_STATE_INTRO;
		LHPoint position;
		LHPoint focus;
		lh3dcamera->GetCamera(NULL, (unsigned long)(StateTime * INNER_CAMERA_MILLISECONDS), &position, &focus);
		ZoomerPos.SetPosition(position);
		ZoomerFoc.SetPosition(focus);
	}
}

// BW1W120 00796920 BW1M119 01542ac0
void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(INNER_CAMERA_FOV);
	LH3DTech::g_info_transform.NearClip = INNER_CAMERA_NEAR_CLIP;
	LH3DTech::SetMeterScreen();
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

// BW1W120 007957c0 BW1M119 01543b70
void InnerCamera::TriggerIntro(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	State = INNER_CAMERA_STATE_INTRO;
	StateTime = 0.0f;
	IntroTime = 0.0f;
	if (snap)
	{
		SnapActive = true;
		SnapPos.SetPosition(LH3DTech::g_camera.pos);
		SnapFoc.SetPosition(LH3DTech::g_camera.foc);
		if (position != NULL)
		{
			SnapPos = *position;
			ZoomerPos = *position;
		}
		if (focus != NULL)
		{
			SnapFoc = *focus;
			ZoomerFoc = *focus;
		}
	}
}

// BW1W120 00795570 BW1M119 01544050
void InnerCamera::FocusOnSubMesh(LH3DMesh* mesh, int sub_mesh, float offset_x, float offset_y, float offset_z)
{
	FocusedSubMesh = sub_mesh;
	if (sub_mesh < 0 || !mesh->IsContainsNameData())
	{
		return;
	}
	SubmeshName& name = ((SubmeshNameData*)mesh->GetNameData())->Names[sub_mesh];
	LHPoint      centre = (name.BoxMin + name.BoxMax) * 0.5f;
	LHPoint      position = LHPoint(centre.x + offset_x, centre.y + offset_y, centre.z + offset_z);
	name.Transform.TransformPoint(position);
	name.Transform.TransformPoint(centre);
	FocusPosition = position;
	FocusTarget = centre;
	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL,
		                                       INNER_CAMERA_FOCUS_SOUND + (GetTickCount() % INNER_CAMERA_FOCUS_SOUNDS),
		                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
}

// BW1W120 00795980 BW1M119 015435b0
bool InnerCamera::RayCast(int x, int y, InnerRoom* room, float* distance, float* angle, float* height, bool* on_floor,
                          LHPoint* point)
{
	LHPoint screen_point;
	LH3DTech::Get3DPointFromScreen(LHCoord(x, y), screen_point, 0.0f);
	LHPoint origin = LH3DTech::g_camera.pos - room->Position;
	LHPoint direction = screen_point - LH3DTech::g_camera.pos;

	bool   floor_hit = false;
	double floor_t = 0.0;
	if (room->HasFloor && fabs(direction.y) > INNER_CAMERA_RAY_FLOOR_EPSILON)
	{
		floor_t = -origin.y / direction.y;
		floor_hit = floor_t > 0.0;
	}

	double a = direction.x * direction.x + direction.z * direction.z;
	double b = 2.0 * (direction.x * origin.x + direction.z * origin.z);
	double c = origin.x * origin.x + origin.z * origin.z - room->Radius * room->Radius;
	double discriminant = b * b - 4.0 * a * c;
	bool   wall_hit = false;
	double t = 0.0;
	if (a != 0.0 && discriminant > 0.0)
	{
		double root = sqrt(discriminant);
		t = c < 0.0 ? (root - b) / (2.0 * a) : (-b - root) / (2.0 * a);
		wall_hit = t > 0.0;
	}
	if (!wall_hit && !floor_hit)
	{
		return false;
	}
	if (floor_hit && (!wall_hit || !(t < floor_t)))
	{
		*on_floor = true;
		HitNormal = LHPoint(0.0f, 1.0f, 0.0f);
		t = floor_t;
	}
	else
	{
		*on_floor = false;
		LHPoint normal = LHPoint(-direction.x, -direction.y, -direction.z);
		float   length = sqrtf(normal * normal);
		if (length != 0.0f)
		{
			normal *= 1.0f / length;
		}
		HitNormal = normal;
	}
	LHPoint hit = origin + direction * (float)t;
	if (distance != NULL)
	{
		*distance = sqrtf(hit.x * hit.x + hit.z * hit.z);
	}
	if (angle != NULL)
	{
		*angle = atan2f(hit.z, hit.x);
	}
	LHPoint world = hit + room->Position;
	if (point != NULL)
	{
		*point = world;
	}
	if (height != NULL)
	{
		*height = world.y;
	}
	return true;
}

// BW1W120 007969e0 BW1M119 01542890
uint32_t InnerCamera::CalcDoorHit(InnerRoom* room, LHCoord coord, float radius, bool near_hit)
{
	LHPoint saved_position = room->Position;
	float   saved_radius = room->Radius;
	room->Position = LHPoint(0.0f, 0.0f, 0.0f);
	room->Radius = radius;
	float margin = near_hit ? INNER_CAMERA_DOOR_NEAR_MARGIN : INNER_CAMERA_DOOR_FAR_MARGIN;
	int   door = -1;
	if (State == INNER_CAMERA_STATE_IDLE)
	{
		InnerRoom::FastCloseDoor();
	}
	float   hit_distance;
	float   hit_angle;
	float   hit_height;
	bool    on_floor;
	LHPoint hit_point;
	if (RayCast(coord.x, coord.y, room, &hit_distance, &hit_angle, &hit_height, &on_floor, &hit_point) &&
	    hit_distance <= INNER_CAMERA_HIT_NEAR_DISTANCE && !on_floor && hit_height > INNER_CAMERA_DOOR_MIN_HEIGHT &&
	    hit_height < INNER_CAMERA_DOOR_MAX_HEIGHT)
	{
		int   slot = 0;
		float slot_angle = hit_angle + INNER_CAMERA_DOOR_ANGLE_OFFSET;
		while (slot_angle > INNER_CAMERA_DOOR_SLOT_ANGLE)
		{
			slot_angle -= INNER_CAMERA_DOOR_SLOT_ANGLE;
			slot++;
		}
		if (slot_angle < INNER_CAMERA_DOOR_CENTRE - margin && slot_angle > margin)
		{
			door = slot & (INNER_CAMERA_DOOR_SLOTS - 1);
		}
	}
	room->Position = saved_position;
	room->Radius = saved_radius;
	return door;
}

// BW1W120 00796b60 BW1M119 015424c0
void InnerCamera::Update(InnerRoom* room, float delta_time, int click, int apply, const LHCoord& coord, bool dragging)
{
	bool right_held = (LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN) != 0;
	if (!dragging || Temple::FadeLevel > INNER_CAMERA_FADE_CLICK_LEVEL)
	{
		if (click == 1)
		{
			click = 0;
		}
	}
	PreDraw();
	PositionBlendTime = INNER_CAMERA_ZOOM_TIME;
	FocusBlendTime = INNER_CAMERA_ZOOM_TIME;
	BlendToCurrent = true;
	MouseHitType = INNER_CAMERA_HIT_NONE;
	if (RayCast(coord.x, coord.y, room, &MouseDistance, &MouseAngle, &MouseHeight, &MouseOnFloor, &MouseHitPoint))
	{
		MouseHitType = MouseDistance < INNER_CAMERA_HIT_NEAR_DISTANCE
		                   ? INNER_CAMERA_HIT_NEAR
		                   : (MouseOnFloor ? INNER_CAMERA_HIT_FLOOR : INNER_CAMERA_HIT_WALL);
	}
	MouseX = (float)coord.x / (LHSys::TheSystem.screen.width >> 1) - 1.0f;
	MouseY = (float)coord.y / (LHSys::TheSystem.screen.height >> 1) - 1.0f;
	if ((click != 0 && !PreviousClick) || (right_held && !PreviousClick && !PreviousRightHeld))
	{
		ClickHitType = MouseHitType;
		ClickAngle = MouseAngle;
		ClickDistance = MouseDistance;
		ClickHeight = MouseHeight;
		ClickPoint = MouseHitPoint;
		ClickX = coord.x;
		ClickY = coord.y;
	}
	UpdateMain(room, delta_time, click, right_held, coord, dragging);
	UpdateState(room, delta_time, click, right_held, coord, dragging);
	if (BlendToCurrent)
	{
		ZoomerPos.SetDestinationWithSpeedAndTime(current_pos, 0.0f, PositionBlendTime);
		ZoomerFoc.SetDestinationWithSpeedAndTime(CurrentFoc, 0.0f, FocusBlendTime);
	}
	ZoomerPos.Update(delta_time);
	ZoomerFoc.Update(delta_time);
	PreviousRightHeld = right_held;
	PreviousClick = click;
}

// BW1W120 007965f0 BW1M119 01542be0
void InnerCamera::UpdateState(InnerRoom* room, float delta_time, int click, int apply, const LHCoord& coord,
                              bool dragging)
{
	if (RequestedState == State || RequestedState > INNER_CAMERA_STATE_THROUGH_DOOR)
	{
		return;
	}
	switch (RequestedState)
	{
	case INNER_CAMERA_STATE_INTRO:
		StateTime = 0.0f;
		IntroTime = 0.0f;
		State = INNER_CAMERA_STATE_INTRO;
		return;
	case INNER_CAMERA_STATE_IDLE:
	case INNER_CAMERA_STATE_FREE_LOOK:
		RequestedState = INNER_CAMERA_STATE_FREE_LOOK;
		Velocity = LHPoint(0.0f, 0.0f, 0.0f);
		Rotation = LHPoint(0.0f, 0.0f, 0.0f);
		State = RequestedState;
		return;
	case INNER_CAMERA_STATE_THROUGH_DOOR:
		current_pos = ReturnPos;
		CurrentFoc = ReturnFoc;
		StateTime = 0.0f;
		ExitMode = INNER_CAMERA_EXIT_MODE_NONE;
		ZoomerPos.SetDestinationWithSpeedAndTime(current_pos, 0.0f, INNER_CAMERA_DOOR_ZOOM_TIME);
		ZoomerFoc.SetDestinationWithSpeedAndTime(CurrentFoc, 0.0f, INNER_CAMERA_DOOR_ZOOM_TIME);
		BlendToCurrent = false;
		State = RequestedState;
		return;
	}
}

// BW1W120 00795ce0 BW1M119 01542d90
void InnerCamera::UpdateMain(InnerRoom* room, float delta_time, int click, int apply, const LHCoord& coord,
                             bool dragging)
{
	RequestedState = State;
	switch (State)
	{
	case INNER_CAMERA_STATE_INTRO:
		StateTime += delta_time;
		IntroTime += delta_time;
		if (IntroTime > INNER_CAMERA_INTRO_DOOR_CLOSE)
		{
			InnerRoom::CloseDoor(-1, INNER_CAMERA_INTRO_DOOR_SPEED);
		}
		lh3dcamera->GetCamera(NULL, (unsigned long)(StateTime * INNER_CAMERA_MILLISECONDS), &current_pos, &CurrentFoc);
		FocusBlendTime = INNER_CAMERA_ZOOM_TIME;
		PositionBlendTime = INNER_CAMERA_ZOOM_TIME;
		{
			float duration = lh3dcamera->Duration * 0.001f;
			if (StateTime > duration + INNER_CAMERA_INTRO_END_PADDING)
			{
				RequestedState = INNER_CAMERA_STATE_IDLE;
			}
			if (click != 0 && !PreviousClick)
			{
				RequestedState = INNER_CAMERA_STATE_IDLE;
				Temple::FadeLevel = INNER_CAMERA_FADE_SKIP_LEVEL;
			}
			float blend = StateTime - (duration - INNER_CAMERA_INTRO_BLEND_START);
			if (blend > 0.0f && IntroBlend)
			{
				if (blend > 1.0f)
				{
					blend = 1.0f;
				}
				current_pos += (IntroEndPos - current_pos) * blend;
				CurrentFoc += (IntroEndFoc - CurrentFoc) * blend;
			}
		}
		{
			float blend = (INNER_CAMERA_SNAP_BLEND_TIME - IntroTime) * INNER_CAMERA_SNAP_BLEND_SCALE;
			if (blend > 0.0f && SnapActive)
			{
				SnapPos.Update(delta_time);
				SnapFoc.Update(delta_time);
				LHPoint snap_pos = SnapPos.GetCurrentValue();
				LHPoint snap_foc = SnapFoc.GetCurrentValue();
				if (blend > 1.0f)
				{
					blend = 1.0f;
				}
				current_pos += (snap_pos - current_pos) * blend;
				CurrentFoc += (snap_foc - CurrentFoc) * blend;
				PositionBlendTime *= 1.0f - blend;
				FocusBlendTime *= 1.0f - blend;
			}
		}
		break;
	case INNER_CAMERA_STATE_FREE_LOOK: {
		LHMatrix orientation = LH3DTech::g_world_to_camera;
		LHPoint  forward(orientation.m[2], orientation.m[5], orientation.m[8]);
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_A))
		{
			Velocity += forward * (delta_time * INNER_CAMERA_FLY_ACCELERATION);
		}
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_Z))
		{
			Velocity -= forward * (delta_time * INNER_CAMERA_FLY_ACCELERATION);
		}
		ControlMap* controls = GGame::g_game->control_map;
		if (controls->IsActionPerformed((BINDABLE_ACTIONS)7))
		{
			Rotation.x -= delta_time * INNER_CAMERA_TURN_RATE;
		}
		if (controls->IsActionPerformed((BINDABLE_ACTIONS)8))
		{
			Rotation.x += delta_time * INNER_CAMERA_TURN_RATE;
		}
		if (controls->IsActionPerformed((BINDABLE_ACTIONS)9))
		{
			Rotation.y += delta_time * INNER_CAMERA_TURN_RATE;
		}
		if (controls->IsActionPerformed((BINDABLE_ACTIONS)10))
		{
			Rotation.y -= delta_time * INNER_CAMERA_TURN_RATE;
		}
		float damping = expf(delta_time * INNER_CAMERA_DAMPING);
		Velocity *= damping;
		Rotation *= damping;
		LHMatrix turn;
		turn.SetYXZMatrixOnly(Rotation.x, Rotation.y, 0.0f);
		orientation.PostMultiply(turn);
		current_pos = ZoomerPos.GetCurrentValue() + Velocity * delta_time;
		CurrentFoc =
			current_pos + LHPoint(orientation.m[2], orientation.m[5], orientation.m[8]) * INNER_CAMERA_LOOK_DISTANCE;
		PositionBlendTime = 0.0f;
		FocusBlendTime = 0.0f;
		break;
	}
	case INNER_CAMERA_STATE_THROUGH_DOOR:
		if (click != 0 && !PreviousClick)
		{
			ExitMode = INNER_CAMERA_EXIT_MODE_FADE_TO_ROOM;
		}
		if (ExitMode == INNER_CAMERA_EXIT_MODE_NONE && StateTime > INNER_CAMERA_EXIT_OPEN_TIME)
		{
			current_pos = ExitPos;
			CurrentFoc = ExitFoc;
			ZoomerPos.SetDestinationWithSpeedAndTime(current_pos, 0.0f, INNER_CAMERA_EXIT_ZOOM_TIME);
			ZoomerFoc.SetDestinationWithTime(CurrentFoc, INNER_CAMERA_EXIT_ZOOM_TIME);
			ExitMode = INNER_CAMERA_EXIT_MODE_TO_ROOM;
		}
		StateTime += delta_time;
		PositionBlendTime = INNER_CAMERA_DOOR_ZOOM_TIME;
		FocusBlendTime = INNER_CAMERA_DOOR_ZOOM_TIME;
		if (StateTime > INNER_CAMERA_EXIT_DONE_TIME)
		{
			ExitMode = INNER_CAMERA_EXIT_MODE_TO_LAND_FROM_ROOM;
		}
		BlendToCurrent = false;
		break;
	default:
		RequestedState = INNER_CAMERA_STATE_FREE_LOOK;
		break;
	}
}

#define SUB_MESH_NAME_FLAG_VOLUME_LIGHT 1

// BW1W120 0083d520
void VolLightManager::Init(LH3DObject* object, float scale)
{
	NumLights = 0;
	Lights = NULL;
	if (object == NULL)
	{
		return;
	}
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL || !mesh->IsContainsNameData())
	{
		return;
	}
	SubmeshNameData* names = (SubmeshNameData*)mesh->GetNameData();
	for (uint32_t i = 0; i < names->Count; i++)
	{
		if (names->Names[i].field_0x20[0x20] & SUB_MESH_NAME_FLAG_VOLUME_LIGHT)
		{
			NumLights++;
		}
	}
	Lights = static_cast<VolLight*>(operator new(NumLights * sizeof(VolLight) + sizeof(VolLight)));
	memset(Lights, 0, NumLights * sizeof(VolLight));
	for (uint32_t i = 0; i < names->Count; i++)
	{
		if (names->Names[i].field_0x20[0x20] & SUB_MESH_NAME_FLAG_VOLUME_LIGHT)
		{
			BuildLight(names->Names[i], scale);
		}
	}
}

void VolLightManager::Draw()
{
	for (int i = 0; i < NumLights; i++)
	{
		Lights[i].Draw();
	}
}
