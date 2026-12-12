// Native implementation of the sky set-up that upstream has not decompiled yet.
#include <stdio.h>
#include <string.h>

#include <ddraw.h> /* For DDSURFACEDESC2 */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Lionhead/LH3DLib/development/Bitmap16B.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

extern LH3DMaterial* sky_material[SKY_ALIGNMENT_LAST];
extern LH3DTexture*  sky_texture[SKY_ALIGNMENT_LAST];
extern LH3DTexture*  g_weather_texture;
extern LH3DTexture*  g_sun_texture;
extern bool32_t      g_jc_caca_first_init_sky;
extern int           g_b_zbuffer_16b;

namespace
{
const char SKY_TEXTURE_DIRECTORY[] = "Data\\WeatherSystem\\sky_";
const char SKY_MESH_PATH[] = "data\\weathersystem\\sky.l3d";
const char MOON_MESH_PATH[] = "Data\\WeatherSystem\\moon.l3d";
const char SUN_MESH_PATH[] = "Data\\WeatherSystem\\sun.l3d";
const char SKY_ALIGNMENT_NAMES[SKY_ALIGNMENT_LAST][5] = {"good", "ntrl", "evil"};
const char SKY_TYPE_SUFFIXES[SKY_TYPE_LAST][11] = {"_day.555", "_dusk.555", "_night.555"};

const float         SKY_MOON_SIZE = 4.0f;
const float         SKY_NIGHT_FULL_TIME = 4.5f;
const float         SKY_DUSK_START_TIME = 7.0f;
const float         SKY_DUSK_END_TIME = 7.5f;
const float         SKY_DAY_FULL_TIME = 8.25f;
const float         SKY_DOME_CENTRE = 2560.0f;
const float         SKY_DOME_SCALE = 5.0f;
const unsigned long SKY_TEXTURE_FLAGS = LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_HI_COLOUR;

const float         SKY_BRIGHTEN_DIVISOR_BASE = 200.0f;
const float         SKY_BRIGHTEN_DIVISOR_BOOST_SCALE = 130.0f;
const unsigned long SKY_CHANNEL_MAX = 0xff;

// BW1W120 00869770 BW1M119 inlined
unsigned int ClampSkyChannel(unsigned int channel)
{
	return channel > SKY_CHANNEL_MAX ? SKY_CHANNEL_MAX : channel;
}

void SetMeshMaterials(LH3DMesh* mesh, LH3DTexture* texture, bool sun)
{
	for (int i = 0; i < mesh->SubmeshCount; i++)
	{
		LH3DSubMesh* submesh = mesh->submeshes[i];
		for (int j = 0; j < submesh->NumPrimitives; j++)
		{
			LH3DMaterial* material = (LH3DMaterial*)submesh->primitives_[j];
			if (sun)
			{
				material->render_mode = LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ;
				material->Flags |= 1;
			}
			material->texture = texture;
		}
	}
}

LH3DMesh* LoadMeshFile(const char* path)
{
	uint32_t length;
	LHFileLength(path, &length);
	void* buffer = LH3DMem::Alloc(length);
	LHLoadData((char*)path, buffer, length, NULL);
	LH3DMesh* mesh = LH3DMesh::Create(buffer, false);
	LH3DMem::Free(buffer);
	return mesh;
}

LH3DObject* CreateStaticObject(LH3DMesh* mesh)
{
	LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
	object->SetMesh(mesh, NULL, NULL);
	object->SetDynamicLighting(false);
	return object;
}
} // namespace

// BW1W120 00869790 BW1M119 01038270 (LHCombined Release)
unsigned long BRIGHTENINTERP(unsigned long from, unsigned long to, unsigned long amount)
{
	unsigned long divisor = (unsigned long)(SKY_BRIGHTEN_DIVISOR_BASE -
	                                        LH3DLevelOfDetail::g_colour_boost * SKY_BRIGHTEN_DIVISOR_BOOST_SCALE);
	unsigned long result = from & 0xff000000;
	for (int shift = 0; shift < 24; shift += 8)
	{
		unsigned long blended =
			(((from >> shift) & 0xff) * (SKY_CHANNEL_MAX - amount) + ((to >> shift) & 0xff) * amount) / divisor;
		result |= ClampSkyChannel(blended) << shift;
	}
	return result;
}

// BW1W120 00869670 BW1M119 inlined
bool UseBlendedSkyTextures()
{
	return LH3DLevelOfDetail::g_b_use_day_and_night && !LH3DTexture::g_b_use_low_res;
}

// BW1W120 0086a3b0 BW1M119 010b12a0 (LHCombined Release)
void LH3DSky::Init(float time, float alignment)
{
	g_jc_caca_first_init_sky = true;
	SetDayNightTimes(SKY_NIGHT_FULL_TIME, SKY_DUSK_START_TIME, SKY_DUSK_END_TIME, SKY_DAY_FULL_TIME);
	moonsize = SKY_MOON_SIZE;
	memset(bitmaps, 0, sizeof(bitmaps));

	int type_count = UseBlendedSkyTextures() ? SKY_TYPE_LAST : 1;
	for (int type = 0; type < type_count; type++)
	{
		for (int alignment_index = 0; alignment_index < SKY_ALIGNMENT_LAST; alignment_index++)
		{
			char name[256];
			sprintf(name, "%s%s%s", SKY_TEXTURE_DIRECTORY, SKY_ALIGNMENT_NAMES[alignment_index],
			        SKY_TYPE_SUFFIXES[type]);
			bitmaps[type][alignment_index] = Bitmap16B::CreateFromHD(name, false);
		}
		if (bitmaps[type][SKY_ALIGNMENT_GOOD] == NULL)
		{
			bitmaps[type][SKY_ALIGNMENT_GOOD] = bitmaps[type][SKY_ALIGNMENT_NEUTRAL];
		}
		if (bitmaps[type][SKY_ALIGNMENT_EVIL] == NULL)
		{
			bitmaps[type][SKY_ALIGNMENT_EVIL] = bitmaps[type][SKY_ALIGNMENT_NEUTRAL];
		}
	}

	TextureFormat format;
	format.Type = LH3D_TEXTURE_FORMAT_555;
	for (int i = 0; i < SKY_ALIGNMENT_LAST; i++)
	{
		sky_texture[i] = LH3DTexture::Create(NULL, SKY_TEXTURE_FLAGS, 0, &format);
		sky_material[i] = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED, sky_texture[i]);
	}

	int texture_height = LH3DTexture::g_b_use_low_res ? SKY_TEXTURE_HEIGHT_LOW : SKY_TEXTURE_HEIGHT;
	CalculateTextures(Time2SkyType(time), 0, texture_height);
	cury = texture_height;
	newst = 0.0f;
	evil = alignment * 2.0f;
	curst = 0.0f;
	SetTime(time);
	overcast = 0.0f;
	CalculateColours();

	skymesh = LoadMeshFile(SKY_MESH_PATH);
	sky = CreateStaticObject(skymesh);
	sky->SetPosition(LHPoint(SKY_DOME_CENTRE, 0.0f, SKY_DOME_CENTRE), 0.0f, SKY_DOME_SCALE);

	moon = LH3DMesh::CreateFromHD((char*)MOON_MESH_PATH, true);
	SetMeshMaterials(moon, g_weather_texture, false);
	sun = LH3DMesh::CreateFromHD((char*)SUN_MESH_PATH, true);
	SetMeshMaterials(sun, g_sun_texture, true);
	moonobj = CreateStaticObject(moon);
	sunobj = LH3DObject::Create(LH3DObject::STATIC);
	sunobj->SetMesh(sun, NULL, NULL);
}

namespace
{
enum
{
	SUN_VISIBILITY_SAMPLE_COUNT = 5,
	SUN_ZBUFFER_DETAIL_B = 4,
	SUN_ZBUFFER_DETAIL_C = 6,
	SUN_ZBUFFER_NEAREST_OCCLUDER = 0xfde8,
};

const float SUN_VISIBILITY_SAMPLE_OFFSET = 500.0f;
const float SUN_VISIBILITY_MIN_HEIGHT = 10.0f;
const float SUN_VISIBILITY_SAMPLE_WEIGHT = 0.2f;
const float SUN_VISIBILITY_SCALE = 255.0f;
} // namespace

// How much of the sun can be seen, from 0 to 255: five points about the sun count as hidden when the land or the
// depth buffer is in front of them.
// BW1W120 0086bd00 BW1M119 01018d00 (LHCombined Release)
float LH3DSky::GetSunVisibility()
{
	LHPoint direction = g_sun_pos - LH3DTech::g_camera.pos;
	if (direction.x != 0.0f || direction.y != 0.0f || direction.z != 0.0f)
	{
		float scale = LH3DTech::g_info_transform.NearClip /
		              sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
		direction.x *= scale;
		direction.y *= scale;
		direction.z *= scale;
	}

	LHPoint samples[SUN_VISIBILITY_SAMPLE_COUNT] = {
		LHPoint(0.0f, 0.0f, 0.0f),
		LHPoint(-SUN_VISIBILITY_SAMPLE_OFFSET, -SUN_VISIBILITY_SAMPLE_OFFSET, 0.0f),
		LHPoint(-SUN_VISIBILITY_SAMPLE_OFFSET, SUN_VISIBILITY_SAMPLE_OFFSET, 0.0f),
		LHPoint(SUN_VISIBILITY_SAMPLE_OFFSET, -SUN_VISIBILITY_SAMPLE_OFFSET, 0.0f),
		LHPoint(SUN_VISIBILITY_SAMPLE_OFFSET, SUN_VISIBILITY_SAMPLE_OFFSET, 0.0f),
	};

	bool32_t       use_zbuffer = g_b_zbuffer_16b;
	DDSURFACEDESC2 surface_desc;
	HRESULT        lock_result = 1;
	long           detail = LH3DLevelOfDetail::g_detail_idx;
	if (detail != LH3D_DETAIL_DEFAULT && detail != SUN_ZBUFFER_DETAIL_B && detail != SUN_ZBUFFER_DETAIL_C)
	{
		use_zbuffer = false;
	}
	else if (use_zbuffer)
	{
		memset(&surface_desc, 0, sizeof(surface_desc));
		surface_desc.dwSize = sizeof(surface_desc);
		lock_result = LH3DRender::ZBufferSurface->Lock(NULL, &surface_desc,
		                                               DDLOCK_WAIT | DDLOCK_READONLY | DDLOCK_NOSYSLOCK, NULL);
	}

	float hidden = 0.0f;
	for (int i = 0; i < SUN_VISIBILITY_SAMPLE_COUNT; i++)
	{
		LHPoint& sample = samples[i];
		sample = g_sun_pos + sample + direction;
		if (sample.y < SUN_VISIBILITY_MIN_HEIGHT)
		{
			sample.y = SUN_VISIBILITY_MIN_HEIGHT;
		}
		float    hit_x, hit_z;
		bool32_t blocked = LH3DIsland::RayCast(LH3DTech::g_camera.pos, sample, &hit_x, &hit_z);
		if (!blocked && lock_result == 0 && use_zbuffer)
		{
			int screen_x, screen_y;
			if (LH3DTech::ProjectPoint(&sample, &screen_x, &screen_y) == 2)
			{
				screen_x = screen_x < 0 ? 0 : screen_x;
				screen_y = screen_y < 0 ? 0 : screen_y;
				if ((uint32_t)screen_x >= surface_desc.dwWidth)
				{
					screen_x = surface_desc.dwWidth - 1;
				}
				if ((uint32_t)screen_y >= surface_desc.dwHeight)
				{
					screen_y = surface_desc.dwHeight - 1;
				}
				const uint16_t* depth = (const uint16_t*)surface_desc.lpSurface;
				if (depth[(surface_desc.lPitch * screen_y) / 2 + screen_x] < SUN_ZBUFFER_NEAREST_OCCLUDER)
				{
					blocked = true;
				}
			}
		}
		hidden += blocked ? 1.0f : 0.0f;
	}
	if (use_zbuffer)
	{
		LH3DRender::ZBufferSurface->Unlock(NULL);
	}
	return (1.0f - hidden * SUN_VISIBILITY_SAMPLE_WEIGHT) * SUN_VISIBILITY_SCALE;
}
