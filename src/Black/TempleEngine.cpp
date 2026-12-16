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

#include "Audio.h"
#include "ControlMap.h"
#include "Game.h"
#include "Global.h"
#include "InnerCamera.h"
#include "Temple.h"
#include "TempleRoom.h"

#include <stdint.h>

#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DTechHelpers.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

#include "MiniMap.h"
#include <re_common.h> /* For CLAMP */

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

InnerRoom::~InnerRoom()
{
	CloseLights();
	CloseMesh();
}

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
				// The original inlines the destructor here and has no out-of-line copy to link against.
				VolLight& light = VolLights->Lights[i];
				operator delete(light.Colours);
				operator delete(light.Points);
				operator delete(light.Indices);
				operator delete(light.UVs);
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
	Mesh = NULL;
	Object = NULL;
	FloorMesh = NULL;
	FloorObject = NULL;
}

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

void InnerRoom::FastCloseDoor()
{
	if (CurrentDoor >= 0)
	{
		PlayDoorSound(INNER_ROOM_DOOR_SOUND_CLOSE);
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION;
		Temple::DoorSpeed = INNER_ROOM_DOOR_FAST_SPEED;
	}
}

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

InnerCamera::~InnerCamera()
{
	Close();
}

#define MINI_MAP_TEXTURE_FLAGS          0x44
#define MINI_MAP_TEXTURE_ID             0xffffffff
#define MINI_MAP_FULL_VISIBILITY        0xff
#define MINI_MAP_LAND_PER_CELL          80.0f
#define MINI_MAP_CELLS_PER_LAND         (1.0f / MINI_MAP_LAND_PER_CELL)
#define MINI_MAP_BLOCKS_PER_SIDE        LAND_BLOCKS_SIDE
#define MINI_MAP_SOURCE_BLOCK_SPLIT     4
#define MINI_MAP_FIXED_POINT_SHIFT      8
#define MINI_MAP_SCALE_NUMERATOR        11.0f
#define MINI_MAP_UNSET_BLOCK            0x100
#define LH3D_LOW_RES_TEXTURE_FULL_WIDTH 0x100
#define MINI_MAP_BAND_ROWS              4
#define MINI_MAP_ROW_POINTS             (MINI_MAP_SIZE + 1)
#define MINI_MAP_BAND_POINTS            ((MINI_MAP_BAND_ROWS + 1) * MINI_MAP_ROW_POINTS)
#define MINI_MAP_UV_STEP                (1.0f / MINI_MAP_SIZE)
#define MINI_MAP_CELLS_PER_BLOCK_SIDE   (LAND_MESH_LOD_0_CELLS / 2)
#define MINI_MAP_SHORE_ALTITUDES        4
#define MINI_MAP_OPAQUE_SHIFT           8

// The alpha of the sea floor and the shore, the deeper the more see through.
static const uint32_t MINI_MAP_SHORE_ALPHA[MINI_MAP_SHORE_ALTITUDES] = {0x00000000, 0x55000000, 0xaa000000, 0xff000000};

// Projects the vertex from clipping space onto the screen.
static void ProjectMiniMapVertex(Vertex3D* vertex)
{
	vertex->rhw = 1.0f / vertex->rhw;
	vertex->x = (vertex->rhw * vertex->x + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
	CLAMP(vertex->x, 0.0f, LH3DTech::g_max_screen[0]);
	vertex->y = LH3DTech::g_info_transform.HalfRes.y - vertex->rhw * vertex->y * LH3DTech::g_info_transform.HalfRes.y;
	CLAMP(vertex->y, 0.0f, LH3DTech::g_max_screen[1]);
	vertex->rhw = LH3DTech::g_info_transform.NearClip * vertex->rhw;
	vertex->z = 1.0f - vertex->rhw;
}

void MiniMap::Close()
{
	Material->texture = NULL;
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
	PlayerColourFade = MINI_MAP_FULL_VISIBILITY;
	InfluenceFade = MINI_MAP_FULL_VISIBILITY;
}

LHPoint MiniMap::CalcPoint(float x, float z, float* map_height)
{
	float cell_x = x * MINI_MAP_CELLS_PER_LAND;
	float cell_z = z * MINI_MAP_CELLS_PER_LAND;
	float point_x = cell_x * Scale - OffsetX * Scale;
	float point_z = cell_z * Scale - OffsetZ * Scale;
	int   ix = (int)cell_x;
	int   iz = (int)cell_z;
	float fraction_x = cell_x - ix;
	float fraction_z = cell_z - iz;

	uint8_t heights[2][2];
	for (int dz = 0; dz < 2; dz++)
	{
		for (int dx = 0; dx < 2; dx++)
		{
			int  cx = ix + dx;
			int  cz = iz + dz;
			bool inside = cx >= 0 && cz >= 0 && cx <= MINI_MAP_SIZE && cz <= MINI_MAP_SIZE;
			heights[dz][dx] = inside ? Cells[cz][cx].Altitude : 0;
		}
	}
	float north = heights[0][0] + fraction_x * (heights[0][1] - heights[0][0]);
	float south = heights[1][0] + fraction_x * (heights[1][1] - heights[1][0]);
	float height = north + fraction_z * (south - north);
	if (map_height != NULL)
	{
		*map_height = height;
	}
	return LHPoint(point_x, height * (LH3DIsland::g_height_unit * Scale * MINI_MAP_CELLS_PER_LAND), point_z);
}

void MiniMap::MapPointToLand(const LHPoint& point, float* land_x, float* land_z)
{
	float z = (OffsetZ * Scale + point.z) / Scale * MINI_MAP_LAND_PER_CELL;
	if (land_x != NULL)
	{
		*land_x = (OffsetX * Scale + point.x) / Scale * MINI_MAP_LAND_PER_CELL;
	}
	if (land_z != NULL)
	{
		*land_z = z;
	}
}

void MiniMap::DrawMap()
{
	LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;
	LH3DRender::SetMaterial(Material, 0);

	PlayerColourFade = MINI_MAP_FULL_VISIBILITY;
	InfluenceFade = MINI_MAP_FULL_VISIBILITY;
	LHPoint origin(0.0f, 0.0f, 0.0f);
	float   visibility = 1.0f - LH3DPrimitive::GetFogFactor(origin);
	PlayerColourFade = (int)(PlayerColourFade * visibility);
	InfluenceFade = (int)(InfluenceFade * visibility);

	for (int band = 0; band < MINI_MAP_SIZE; band += MINI_MAP_BAND_ROWS)
	{
		const LHMatrix& matrix = *LH3DTech::g_current_matrix;
		Vertex3D*       vertex = LH3DTech::g_cache_t_points;
		unsigned long*  clip = LH3DTech::g_cache_flags;
		float           v = band * MINI_MAP_UV_STEP;
		float           z = (float)band * Scale - OffsetZ * Scale;

		for (int row = band; row <= band + MINI_MAP_BAND_ROWS; row++)
		{
			float x = -(OffsetX * Scale);
			float u = 0.0f;
			for (int column = 0; column < MINI_MAP_ROW_POINTS; column++, vertex++, clip++)
			{
				float      height = 0.0f;
				LandBlock* block = NULL;
				int        index = LH3DIsland::GetIndex(column >> 1, row >> 1);
				if (index != 0)
				{
					block = LH3DIsland::g_ptr_blocks[index];
				}
				if (block == NULL)
				{
					vertex->color = 0;
					vertex->specular = 0;
				}
				else
				{
					MiniMapCell& cell = Cells[row][column];
					LandCell&    land = block->Cells[(column & 1) * MINI_MAP_CELLS_PER_BLOCK_SIDE]
					                                [(row & 1) * MINI_MAP_CELLS_PER_BLOCK_SIDE];

					cell.Altitude = land.altitude;
					vertex->specular = cell.Influence;
					height = land.altitude * (LH3DIsland::g_height_unit * Scale * MINI_MAP_CELLS_PER_LAND);
					vertex->color = cell.Player;

					uint32_t colour = LH3D_BLEND_COLOR(LH3D_COLOR_WHITE, (uint32_t)vertex->color, PlayerColourFade);
					colour = LH3D_SCALE_COLOR(colour, land.darkness);
					int influence_scale = (land.darkness * InfluenceFade) >> MINI_MAP_OPAQUE_SHIFT;
					vertex->specular = LH3D_SCALE_COLOR((uint32_t)vertex->specular, influence_scale);
					if (land.altitude < MINI_MAP_SHORE_ALTITUDES)
					{
						colour = MINI_MAP_SHORE_ALPHA[land.altitude] + (colour & LH3D_COLOR_RGB_MASK);
					}
					vertex->color = colour;
				}

				vertex->uv.x = u;
				vertex->uv.y = v;
				vertex->x = z * matrix._31 + height * matrix._21 + x * matrix._11 + matrix._41;
				vertex->y = z * matrix._32 + height * matrix._22 + x * matrix._12 + matrix._42;
				vertex->rhw = z * matrix._33 + height * matrix._23 + x * matrix._13 + matrix._43;
				x += Scale;
				u += MINI_MAP_UV_STEP;

				SetClipFlags(clip, vertex);
				if (*clip == LH3DTech::CLIP_CODE_NONE)
				{
					ProjectMiniMapVertex(vertex);
				}
			}
			z += Scale;
			v += MINI_MAP_UV_STEP;
		}

		LH3DTech::g_index_count = 0;
		LH3DTech::g_points_count = MINI_MAP_BAND_POINTS;
		LH3DTech::g_clip_with_double_sided = false;
		for (int strip = 0; strip < MINI_MAP_BAND_ROWS; strip++)
		{
			for (int column = 0; column < MINI_MAP_SIZE; column++)
			{
				int index = LH3DIsland::GetIndex(column >> 1, (band + strip) >> 1);
				if (index == 0 || LH3DIsland::g_ptr_blocks[index] == NULL)
				{
					continue;
				}
				int first = strip * MINI_MAP_ROW_POINTS + column;
				for (int half = 0; half < 2; half++)
				{
					uint16_t a, b, c;
					if (half == 0)
					{
						a = first;
						b = first + MINI_MAP_ROW_POINTS + 1;
						c = first + 1;
					}
					else
					{
						a = first + MINI_MAP_ROW_POINTS + 1;
						b = first;
						c = first + MINI_MAP_ROW_POINTS;
					}
					unsigned long* flags = LH3DTech::g_cache_flags;
					if (flags[a] | flags[c] | flags[b])
					{
						if (!(flags[b] & (flags[a] & flags[c])))
						{
							LH3DTech::ClipTriangle(a, b, c, LH3DTech::CLIP_CODE_NEAR);
						}
					}
					else
					{
						Vertex3D* points = LH3DTech::g_cache_t_points;
						float     area = (points[c].y - points[a].y) * (points[b].x - points[a].x) -
						                 (points[b].y - points[a].y) * (points[c].x - points[a].x);
						if (area > 0.0f)
						{
							LH3DTech::g_list_indices[LH3DTech::g_index_count++] = a;
							LH3DTech::g_list_indices[LH3DTech::g_index_count++] = b;
							LH3DTech::g_list_indices[LH3DTech::g_index_count++] = c;
						}
					}
				}
			}
		}
		if (LH3DTech::g_index_count != 0)
		{
			LH3DRender::DrawTriangle(LH3DTech::g_cache_t_points, LH3DTech::g_points_count, LH3DTech::g_list_indices,
			                         LH3DTech::g_index_count);
		}
	}
}

void MiniMap::BuildMapTex()
{
	LH3DSurfDesc map;
	Texture->Lock(&map);
	int      map_pitch = map.Pitch / 2;
	int      block_pixels = map.Width / MINI_MAP_BLOCKS_PER_SIDE;
	uint8_t* block_row = static_cast<uint8_t*>(map.Surface);
	int      block_row_bytes = block_pixels * map_pitch * sizeof(uint16_t);
	int      min_x = MINI_MAP_UNSET_BLOCK;
	int      max_x = 0;
	int      min_z = MINI_MAP_UNSET_BLOCK;
	int      max_z = 0;

	for (int bz = 0; bz < MINI_MAP_BLOCKS_PER_SIDE; bz++)
	{
		uint16_t* destination = reinterpret_cast<uint16_t*>(block_row);
		for (int bx = 0; bx < MINI_MAP_BLOCKS_PER_SIDE; bx++, destination += block_pixels)
		{
			LandBlock* block = NULL;
			uint32_t   index = LH3DIsland::g_index_block[bx][bz];
			if (index != 0)
			{
				block = LH3DIsland::g_ptr_blocks[index];
			}
			bool copied = false;
			if (block != NULL)
			{
				if (bx < min_x)
				{
					min_x = bx;
				}
				if (bx > max_x)
				{
					max_x = bx;
				}
				if (bz < min_z)
				{
					min_z = bz;
				}
				if (bz > max_z)
				{
					max_z = bz;
				}
				if (block->LowRes != NULL && block->LowRes->Texture != NULL)
				{
					LH3DTexture* low_res = block->LowRes->Texture;
					LH3DSurfDesc source;
					low_res->Lock(&source);
					if (source.Surface != NULL)
					{
						int shift = source.Width == LH3D_LOW_RES_TEXTURE_FULL_WIDTH ? 8 : 7;
						int step_x = source.Width / (block_pixels * MINI_MAP_SOURCE_BLOCK_SPLIT);
						int step_z = source.Height / (block_pixels * MINI_MAP_SOURCE_BLOCK_SPLIT);
						int v = ((block->LowResPixelV * source.Height) / (1 << MINI_MAP_FIXED_POINT_SHIFT) *
						             source.Height >>
						         shift) *
						        source.Width;
						int u =
							(block->LowResPixelU * source.Width) / (1 << MINI_MAP_FIXED_POINT_SHIFT) * source.Width >>
							shift;
						uint16_t* row_start = static_cast<uint16_t*>(source.Surface) + v + u;
						uint16_t* row = destination;
						for (int r = 0; r < block_pixels; r++)
						{
							uint16_t* from = row_start;
							for (int c = 0; c < block_pixels; c++)
							{
								row[c] = *from;
								from += step_x * source.Width;
							}
							row += map_pitch;
							row_start += step_z;
						}
						copied = true;
					}
					low_res->Unlock();
				}
			}
			if (!copied)
			{
				uint16_t* row = destination;
				for (int r = 0; r < block_pixels; r++)
				{
					memset(row, 0, block_pixels * sizeof(uint16_t));
					row += map_pitch;
				}
			}
		}
		block_row += block_row_bytes;
	}

	int dz = max_z - min_z;
	int dx = max_x - min_x;
	Scale = MINI_MAP_SCALE_NUMERATOR / sqrtf((float)(dz * dz + dx * dx));
	OffsetX = max_x + min_x + 1;
	OffsetZ = max_z + min_z + 1;
	Texture->Unlock();
	if (Texture->GetType() == LH3D_TEXTURE_TYPE_NAMED || Texture->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		Texture->ReloadPending = true;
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
	lh3dcamera = LH3DCamera::Create(data, false);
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

void InnerCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
}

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

void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(INNER_CAMERA_FOV);
	LH3DTech::g_info_transform.NearClip = INNER_CAMERA_NEAR_CLIP;
	LH3DTech::SetMeterScreen();
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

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
	    hit_distance > INNER_CAMERA_HIT_NEAR_DISTANCE && !on_floor && hit_height > INNER_CAMERA_DOOR_MIN_HEIGHT &&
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
