#include "CameraModeCannon.h"

#ifdef VERSION_BW1WCI

#include <math.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "Camera.h"
#include "ControlMap.h"
#include "Game.h"
#include "Global.h"
#include "HelpSystem.h"
#include "alexmfc.h"

float CameraModeCannon::CannonAlpha = 0.0f;
float CameraModeCannon::CannonSize = 0.0f;
float CameraModeCannon::CannonStrength = 0.0f;

CameraModeCannon::CameraModeCannon(GCamera* camera, float min_pitch, float max_pitch, float min_heading,
                                   float max_heading)
	: CameraMode(camera)
{
	if (dynamic_cast<CameraModeCannon*>(camera->GetCurrentMode()) != NULL)
	{
		delete this;
		return;
	}

	CannonSize = 1.0f;
	CannonStrength = 0.0f;
	LHPoint origin;
	LHPoint focus;
	origin = this->camera->CameraOriginZoomer.GetCurrentValue();
	focus = this->camera->CameraHeadingZoomer.GetCurrentValue();
	GCamera::GetHeadingAndPitchFromPoints(origin, focus, &Heading, &Pitch);
	InitialHeading = angle_correct(Heading);
	Heading = 0.0f;
	Pitch = CLAMPED(Pitch, min_pitch, max_pitch);
	MinPitch = min_pitch;
	MaxPitch = max_pitch;
	MinHeading = min_heading;
	MaxHeading = max_heading;
	KeyMoveY = 0.0f;
	KeyMoveX = 0.0f;
	this->camera->SwitchToViewMode(this);
}

void CameraModeCannon::Update()
{
	LHCoord delta = ControlMap::DeltaPos();
	LHSys.mouse.ClearDeltaPos();
	ControlMap::MouseDelta = LHCoord(0, 0);

	LHPoint origin = camera->CameraOriginZoomer.GetCurrentValue();
	float   dt = camera->TimeDelta;
	CannonAlpha += dt;
	if (CannonAlpha > 1.0f)
	{
		CannonAlpha = 1.0f;
	}

	KeyMoveY = 0.0f;
	KeyMoveX = 0.0f;
	Pitch += delta.y * CANNON_CAMERA_MOUSE_SPEED + KeyMoveY * CANNON_CAMERA_KEY_PITCH;
	Heading += delta.x * CANNON_CAMERA_MOUSE_SPEED + KeyMoveX * CANNON_CAMERA_KEY_HEADING;
	Pitch = CLAMPED(angle_correct(Pitch), MinPitch, MaxPitch);
	Heading = CLAMPED(angle_correct(Heading), MinHeading, MaxHeading);

	LHPoint focus;
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&focus, origin, -CANNON_CAMERA_FOCUS_DISTANCE,
	                                                  InitialHeading + Heading, Pitch);
	camera->CameraHeadingZoomer.SetDestinationWithTime(focus, CANNON_CAMERA_FOCUS_TIME);
}

void CameraModeCannon::ProcessKeyMovement(uint16_t key)
{
	float dt = GGame::g_game->GetCameraTimeInc() * 0.001f;
	KeyMoveX = 0.0f;
	KeyMoveY = 0.0f;
	if (!GGlobal::Global.EditorMode)
	{
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
		{
			KeyMoveY -= dt * CANNON_CAMERA_KEY_SPEED;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			KeyMoveY -= dt * -CANNON_CAMERA_KEY_SPEED;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
		{
			KeyMoveX -= dt * CANNON_CAMERA_KEY_SPEED;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
		{
			KeyMoveX -= dt * -CANNON_CAMERA_KEY_SPEED;
		}
	}
}

void CameraModeCannon::DrawCannonOnScreen()
{
	static LH3DMaterial* maskMaterial = NULL;
	static LH3DTexture*  texture = NULL;
	static LH3DMaterial* material = NULL;

	float alpha = CannonAlpha;
	if (alpha < CANNON_SIGHT_MIN_ALPHA)
	{
		return;
	}
	if (alpha > 1.0f)
	{
		alpha = 1.0f;
	}

	float outerRadius = LHSys.screen.width * (1.0f / 1.4f);
	float radius = outerRadius;
	int   height = LHSys.screen.height;
	if (GGame::g_game->help_system->WideScreen)
	{
		height -=
			(int)(LH3DTech::g_info_transform.resolution.y - LH3DTech::g_info_transform.resolution.x * 9.0f / 16.0f);
	}
	height = (int)(height * CannonAlpha);
	radius += (height * 0.5f - radius) * alpha;
	float      z = LH3DTech::GetNearClipping() * 1.5f;
	long*      indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
	LHPoint*   points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	LH3DColor* colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	float*     uvs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];
	for (int i = 0; i < CANNON_SIGHT_SEGMENTS; i++)
	{
		int next = (i + 1) % CANNON_SIGHT_SEGMENTS;
		uvs[0] = uvs[1] = uvs[2] = uvs[3] = 0.0f;
		uvs += 4;
		*colours++ = LH3D_COLOR_BLACK;
		*colours++ = LH3D_COLOR_BLACK;
		*indices++ = i * 2;
		*indices++ = i * 2 + 1;
		*indices++ = next * 2 + 1;
		*indices++ = next * 2 + 1;
		*indices++ = next * 2;
		*indices++ = i * 2;

		float angle = i * TWO_PI / CANNON_SIGHT_SEGMENTS;
		*points++ = LHPoint(CLAMPED(LHSys.screen.Width() / 2 + sin(angle) * radius, 0.0, LHSys.screen.Width()),
		                    CLAMPED(LHSys.screen.Height() / 2 + cos(angle) * radius, 0.0, LHSys.screen.Height()), z);
		*points++ =
			LHPoint(CLAMPED(LHSys.screen.Width() / 2 + sin(angle) * outerRadius, 0.0, LHSys.screen.Width()),
		            CLAMPED(LHSys.screen.Height() / 2 + cos(angle) * outerRadius, 0.0, LHSys.screen.Height()), z);
	}

	if (!maskMaterial)
	{
		maskMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_SMOOTH_ALPHA, NULL);
		maskMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}

	LH3DRender::SetMaterial(maskMaterial, 0);
	LH3DRender::SetDoUpdateMaterial(false);
	unsigned long zWriteEnable;
	LH3DRender::GetRenderState(D3DRENDERSTATE_ZWRITEENABLE, zWriteEnable);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	LH3DTech::Draw3DScreenTriangle(CANNON_SIGHT_SEGMENTS * 2, LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED],
	                               LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED],
	                               LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED], CANNON_SIGHT_SEGMENTS * 2,
	                               LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED], maskMaterial, false);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, zWriteEnable);
	LH3DRender::SetDoUpdateMaterial(true);

	unsigned long black = LH3D_PACK_COLOR(0, 0, 0, (int)(alpha * LH3D_COLOR_OPAQUE));
	int           savedAlpha = SetupThing::DrawAlpha;
	SetupThing::DrawAlpha = black >> 24;
	SetupThing::DrawLine(LHSys.screen.Width() / 2, 0, LHSys.screen.Width() / 2, LHSys.screen.Height() / 4, black, false,
	                     0.0f, CANNON_SIGHT_DISTANCE);
	SetupThing::DrawLine(LHSys.screen.Width() / 2, LHSys.screen.Height() * 3 / 4, LHSys.screen.Width() / 2,
	                     LHSys.screen.Height(), black, false, 0.0f, CANNON_SIGHT_DISTANCE);

	LHPoint origin(LH3DTech::GetCameraPosition());
	LHPoint focus(LH3DTech::GetCameraTarget());
	float   heading = 0.0f;
	float   pitch;
	GCamera::GetHeadingAndPitchFromPoints(origin, focus, &heading, &pitch);
	heading = angle_correct(heading);
	pitch = angle_correct(pitch);

	int width = (int)(LHSys.screen.Width() / 2.5);
	int left = LHSys.screen.Width() / 2 - width / 2;
	int right = LHSys.screen.Width() / 2 + width / 2;
	int top = LHSys.screen.Height() / 2 - width / (CANNON_SIGHT_SCALE_ASPECT * 2);
	int bottom = LHSys.screen.Height() / 2 + width / (CANNON_SIGHT_SCALE_ASPECT * 2);
	if (!material || !texture)
	{
		texture =
			LH3DTexture::Create(CANNON_SIGHT_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, texture);
	}

	SetupThing::DrawBoxTextureOnSide(LHSys.screen.Width() / 2 - CANNON_SIGHT_HALF_THICKNESS, 0,
	                                 LHSys.screen.Width() / 2 + CANNON_SIGHT_HALF_THICKNESS, LHSys.screen.Height() / 4,
	                                 1.0f, 0.75f, 0.25f, 0.875f, material, &LH3DColor(255, 255, 255), false,
	                                 -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
	SetupThing::DrawBoxTextureOnSide(
		LHSys.screen.Width() / 2 - CANNON_SIGHT_HALF_THICKNESS, LHSys.screen.Height() * 3 / 4,
		LHSys.screen.Width() / 2 + CANNON_SIGHT_HALF_THICKNESS, LHSys.screen.Height(), 0.25f, 0.75f, 1.0f, 0.875f,
		material, &LH3DColor(255, 255, 255), false, -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
	SetupThing::DrawBox(
		0, LHSys.screen.Height() / 2 - CANNON_SIGHT_HALF_THICKNESS, LHSys.screen.Width() / 2 - radius * 0.75,
		LHSys.screen.Height() / 2 + CANNON_SIGHT_HALF_THICKNESS, 0.25f, 0.75f, 1.0f, 0.875f, material,
		&LH3DColor(255, 255, 255), false, -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
	SetupThing::DrawBox(
		LHSys.screen.Width() / 2 + radius * 0.75f, LHSys.screen.Height() / 2 - CANNON_SIGHT_HALF_THICKNESS,
		LHSys.screen.Width(), LHSys.screen.Height() / 2 + CANNON_SIGHT_HALF_THICKNESS, 1.0f, 0.75f, 0.25f, 0.875f,
		material, &LH3DColor(255, 255, 255), false, -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);

	float strength = 1.0f - CannonStrength;
	int   size = width / 5;
	int   y = (int)(size / 2 + (LHSys.screen.Height() - size * 2) * strength);
	float offset = (float)(y * 2) / size;
	float u = 0.25 + (offset - (int)offset) * 0.125;
	float uEnd = u + 0.125;
	for (int barY = size / 2; barY < LHSys.screen.Height() - size; barY += size / 2)
	{
		SetupThing::DrawBoxTextureOnSide(CANNON_STRENGTH_LEFT, barY, CANNON_STRENGTH_LEFT + size / 2, barY + size / 2,
		                                 u, 0.875f, uEnd, 1.0f, material, &LH3DColor(255, 255, 255), false,
		                                 -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
	}
	SetupThing::DrawBoxTextureOnSide(CANNON_STRENGTH_LEFT, y, CANNON_STRENGTH_LEFT + size / 2, y + size / 2, 0.625f,
	                                 0.875f, 0.75f, 1.0f, material, &LH3DColor(255, 255, 255), false, -SETUP_NO_CLIP,
	                                 SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
	SetupThing::DrawBoxRota(0, 0, size, size, 0.0f, 0.75f, 0.25f, 1.0f, material, &LH3DColor(255, 255, 255), false, 0,
	                        SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true,
	                        -strength * TWO_PI * CANNON_STRENGTH_TURNS);
	SetupThing::DrawBoxTextureOnSide(CANNON_STRENGTH_LEFT, LHSys.screen.Height() - size,
	                                 CANNON_STRENGTH_LEFT + size / 2, LHSys.screen.Height(), 0.75f, 0.875f, 1.0f, 1.0f,
	                                 material, &LH3DColor(255, 255, 255), false, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
	                                 CANNON_SIGHT_DISTANCE, true);

	for (int direction = -CANNON_SIGHT_DIRECTIONS; direction <= CANNON_SIGHT_DIRECTIONS; direction++)
	{
		int   row = direction & (CANNON_SIGHT_DIRECTIONS - 1);
		float pos = direction - heading * 2.0f / PI_F;
		float x1 = pos * width;
		float x2 = (pos + 1.0f) * width;
		if (x1 < right && x2 >= left)
		{
			float u1 = 0.0f;
			float u2 = 1.0f;
			if (x1 < left)
			{
				u1 = (left - x1) / width;
				x1 = left;
			}
			if (x2 > right)
			{
				u2 = 1.0f - (x2 - right) / width;
				x2 = right;
			}
			SetupThing::DrawBox(x1, top, x2, bottom, u1, row * CANNON_SIGHT_ROW_HEIGHT, u2,
			                    (row + 1) * CANNON_SIGHT_ROW_HEIGHT, material, &LH3DColor(255, 255, 255), false,
			                    -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
		}
	}

	width /= 2;
	int centre = LHSys.screen.Width() * 7 / 32;
	left = centre - width / CANNON_SIGHT_SCALE_ASPECT;
	right = centre + width / CANNON_SIGHT_SCALE_ASPECT;
	top = LHSys.screen.Height() / 2 - width / 2;
	bottom = LHSys.screen.Height() / 2 + width / 2;
	for (int section = 0; section <= 1; section++)
	{
		int   row = section + CANNON_SIGHT_DIRECTIONS;
		float pos = 0.5f - pitch * 2.0f / PI_F + section;
		float y1 = pos * width;
		float y2 = (pos + 1.0f) * width;
		if (y1 < bottom && y2 >= top)
		{
			float u1 = 0.0f;
			float u2 = 1.0f;
			if (y1 < top)
			{
				u1 = (top - y1) / width;
				y1 = top;
			}
			if (y2 > bottom)
			{
				u2 = 1.0f - (y2 - bottom) / width;
				y2 = bottom;
			}
			SetupThing::DrawBoxTextureOnSide(left, y1, right, y2, u1, (row + 1) * CANNON_SIGHT_ROW_HEIGHT, u2,
			                                 row * CANNON_SIGHT_ROW_HEIGHT, material, &LH3DColor(255, 255, 255), false,
			                                 -SETUP_NO_CLIP, SETUP_NO_CLIP, false, CANNON_SIGHT_DISTANCE, true);
		}
	}
	SetupThing::DrawAlpha = savedAlpha;
}

#endif
