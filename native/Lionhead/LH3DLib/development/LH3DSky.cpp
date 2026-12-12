// Native implementation of the sky set-up that upstream has not decompiled yet.
#include <stdio.h>
#include <string.h>

#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Lionhead/LH3DLib/development/Bitmap16B.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>

extern LH3DMaterial* sky_material[SKY_ALIGNMENT_LAST];
extern LH3DTexture*  sky_texture[SKY_ALIGNMENT_LAST];
extern LH3DTexture*  g_weather_texture;
extern LH3DTexture*  g_sun_texture;
extern bool32_t      g_jc_caca_first_init_sky;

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
