#include "LH3DSmoke.h"

#include <math.h>   /* For fabs */
#include <string.h> /* For memcpy */

#include "LH3DIsland.h"                      /* For LH3DIsland */
#include "LH3DMath.h"                        /* For InverseSquareRoot */
#include "LH3DMem.h"                         /* For LH3DMem */
#include "LH3DMesh.h"                        /* For LH3DMesh */
#include "LH3DMist.h"                        /* For LH3DMist */
#include "LH3DObject.h"                      /* For LH3DObject */
#include "LH3DPrimitive.h"                   /* For LH3DPrimitive::MIN_LIGHT */
#include "LH3DBoundingBox.h"                 /* For LH3DBoundingBox */
#include "LH3DRender.h"                      /* For LH3DRender */
#include "LH3DSprite.h"                      /* For LH3DSprite */
#include "LH3DTech.h"                        /* For LH3DTech */
#include "LH3DZSorter.h"                     /* For LH3DZSorter */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include "LHRandom.h"                        /* For Random */

#define LH3D_SMOKE_PUFF_COUNT     10
#define LH3D_SMOKE_PUFF_LIFETIME  900
#define LH3D_SMOKE_HAND_RADIUS_SQ 225.0f
#define LH3D_SMOKE_MAX_FRAME_TIME 100.0f

LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);
float   g_wind_hand_power;

LH3DMist* LH3DMist::g_first_mist;

static LH3DMesh* g_mist_mesh;

static char g_mist_path[] = ".\\data\\Landscape\\mist.l3d";

#define LH3D_MIST_CYCLE_TIME 900

static const float SmokeRiseScale = 2.55f;
static const float SmokeSpinScale = 0.765f;

LH3DSmoke* LH3DSmoke::Create(const LHPoint* position)
{
	LHPoint start;
	if (position != NULL)
	{
		start.Set(position);
	}
	else
	{
		start.SetNull();
	}

	LH3DSmoke* smoke = (LH3DSmoke*)LH3DMem::AllocClear(sizeof(LH3DSmoke));
	smoke->color = LH3DColor(0xffffff);
	smoke->sprite = LH3DSprite::Create(LH3D_SMOKE_PUFF_COUNT, false);
	smoke->pos.Set(start);
	smoke->offset.Set(0.0f, 1.0f, 0.0f);
	smoke->Scale = 1.0f;
	for (int i = 0; i < LH3D_SMOKE_PUFF_COUNT; i++)
	{
		LH3DSprite* puff = &smoke->sprite[i];
		puff->pos.x = 0.0f;
		puff->pos.y = i * 0.5f;
		puff->pos.z = 0.0f;
		puff->pos += start;
		puff->Frame = 0;
		smoke->PuffFinished[i] = true;
		smoke->PuffTime[i] = (int)(i * 90.0f);
		smoke->PuffAngle[i] = Random(0.0f, 3.1415927f);
		smoke->PuffSpinsForward[i] = (int)Random(1.0f, 100.0f) & 1;
		smoke->PuffVelocity[i].SetNull();
	}
	smoke->State = LH3D_SMOKE_STATE_EMITTING;
	smoke->material = g_smoke_mat;
	return smoke;
}

void LH3DSmoke::Release()
{
	sprite->Release();
	LH3DMem::Free(this);
}

void LH3DSmoke::AddDrawing()
{
	if (State != LH3D_SMOKE_STATE_FINISHED)
	{
		LHPoint delta = pos - LH3DTech::g_camera.pos;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DSmoke::Draw, delta * delta, 0);
	}
}

void LH3DSmoke::Draw()
{
	LHPoint wind;
	if (IgnoreWind)
	{
		wind.SetNull();
	}
	else
	{
		LHPoint to_hand = g_pos_hand - pos;
		if (to_hand * to_hand < LH3D_SMOKE_HAND_RADIUS_SQ)
		{
			if (g_wind_hand_power > 1.0f)
			{
				wind.Set(g_wind_hand);
			}
			else
			{
				wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
			}
		}
		else
		{
			wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
		}
	}
	if (Turbulent)
	{
		wind.y -= 3.0f;
	}

	float elapsed = LH3DTech::GetGameTimeInc() * 0.001;
	bool  fading = State == LH3D_SMOKE_STATE_FADING;
	if (elapsed > LH3D_SMOKE_MAX_FRAME_TIME)
	{
		elapsed = LH3D_SMOKE_MAX_FRAME_TIME;
	}
	float spin = elapsed * SmokeSpinScale;
	int   drawn = 0;
	int   step = (int)(elapsed * 255.0f);

	LH3DRender::SetMaterial(material, 0);

	for (int i = 0; i < LH3D_SMOKE_PUFF_COUNT; i++)
	{
		LH3DSprite* puff = &sprite[i];
		PuffTime[i] += step;
		if (PuffSpinsForward[i])
		{
			PuffAngle[i] += spin;
		}
		else
		{
			PuffAngle[i] -= spin;
		}
		if (PuffTime[i] > LH3D_SMOKE_PUFF_LIFETIME)
		{
			puff->pos.Set(pos);
			if (PuffTime[i] > LH3D_SMOKE_PUFF_LIFETIME)
			{
				PuffTime[i] %= LH3D_SMOKE_PUFF_LIFETIME;
			}
			PuffFinished[i] = fading;
			if (Turbulent)
			{
				PuffVelocity[i].Set(Random(-4.0f, 4.0f), Random(3.0f, 4.0f), Random(-4.0f, 4.0f));
			}
			else
			{
				PuffVelocity[i].SetNull();
			}
			float   age = PuffTime[i] * (1.0f / 255.0f);
			LHPoint old_velocity = PuffVelocity[i];
			PuffVelocity[i] = old_velocity + wind * (age * 1.5f);
			puff->pos += (old_velocity + PuffVelocity[i]) * (age * 0.5f);
			puff->pos += offset * (age * SmokeRiseScale);
		}
		else
		{
			LHPoint old_velocity = PuffVelocity[i];
			PuffVelocity[i] = old_velocity + wind * (elapsed * 1.5f);
			puff->pos += (old_velocity + PuffVelocity[i]) * (elapsed * 0.5f);
			puff->pos += offset * (elapsed * SmokeRiseScale);
		}

		puff->SetFrame((long)(float)(PuffTime[i] * 45 / LH3D_SMOKE_PUFF_LIFETIME) & 0xf);
		puff->SetSize((PuffTime[i] * (1.0f / 450.0f) + 0.5f) * Scale);

		unsigned long alpha;
		if (PuffTime[i] > 225)
		{
			alpha = (225 - PuffTime[i]) * 79 / 675 + 79;
		}
		else if (Turbulent && PuffTime[i] < 100)
		{
			alpha = PuffTime[i] * 79 / 100;
		}
		else
		{
			alpha = 79;
		}
		puff->colour = LH3DColor((alpha << 24) | color.GetColor());
		puff->angle = PuffAngle[i];
		if (!PuffFinished[i])
		{
			drawn++;
			puff->Draw();
		}
	}
	if (State == LH3D_SMOKE_STATE_FADING && drawn == 0)
	{
		State = LH3D_SMOKE_STATE_FINISHED;
	}
}

bool32_t LH3DMist::Close()
{
	if (g_mist_mesh != NULL)
	{
		g_mist_mesh->Release();
		g_mist_mesh = NULL;
	}
	return true;
}

LH3DMist::LH3DMist()
{
	if (g_mist_mesh == NULL)
	{
		uint32_t length;
		LHFileLength(g_mist_path, &length);
		void* buffer = LH3DMem::Alloc(length);
		LHLoadData(g_mist_path, buffer, length, NULL);
		g_mist_mesh = LH3DMesh::Create(buffer, true);
		LH3DMem::Free(buffer);
	}
	field_0x98 = 0;
	Flags = 0;
	AnimTime = (int)Random(0.0f, 16.0f) & 0xf;
	Scale = 1.0f;
	Ratio = 3.0f;
	Alpha = 0x80;
	next = g_first_mist;
	g_first_mist = this;
	SetMesh(g_mist_mesh, NULL, NULL);
	specular = 0;
	color = 0x80ffffff;
}

inline LH3DStaticObject::~LH3DStaticObject()
{
	g_count_static_object--;
}

LH3DMist::~LH3DMist()
{
	LH3DMist* previous = NULL;
	for (LH3DMist* mist = g_first_mist; mist != this; mist = mist->next)
	{
		previous = mist;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		g_first_mist = next;
	}
}

void LH3DMist::Release()
{
	delete this;
}

bool32_t LH3DMist::IsFootPrintOnTexture()
{
	return false;
}

// The bounding box of the mist is centred on it and as large as its quad.
void LH3DMist::AddDrawing()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * 0.55f;
	box.centre.SetNull();
	if (box.CheckRegionOnScreen(this))
	{
		float dz = matrix._43 - LH3DTech::g_camera.pos.z;
		float dy = matrix._42 - LH3DTech::g_camera.pos.y;
		float dx = matrix._41 - LH3DTech::g_camera.pos.x;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DObject::Draw,
		                                  dx * dx + dy * dy + dz * dz, 0);
	}
}

bool32_t LH3DMist::DrawWithClipping()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * 0.55f;
	box.centre.SetNull();
	if (!box.CheckRegionOnScreen(this))
	{
		return false;
	}
	Draw();
	return true;
}

void LH3DMist::Draw()
{
	LH3DRender::SetMaterial(g_smoke_mat, 0);
	LH3DMaterial::g_b_force_double_sided = true;
	LH3DRender::g_b_do_update_material = false;
	SetNeedClipping(true);
	float*   m = matrix.m;
	LHPoint* pos = &matrix.GetPos();
	memcpy(m, LH3DTech::g_mist.m, 9 * sizeof(float));
	*pos = matrix.GetPos();
	if (Flags & LH3D_MIST_FLAG_ANIMATED)
	{
		AnimTime = AnimTime + (int)(LH3DTech::GetGameTimeInc() * 0.255);
		if (AnimTime > LH3D_MIST_CYCLE_TIME)
		{
			AnimTime %= LH3D_MIST_CYCLE_TIME;
		}
		unsigned long frame = (long)(float)(AnimTime * 45 / LH3D_MIST_CYCLE_TIME) & 0xf;
		SetAnimatedUV((frame & 7) * 0.125f, ((frame >> 3) & 7) * 0.125f + 0.25f);

		LHPoint toCamera = *LH3DTech::GetCameraPosition() - *pos;
		float   invLength =
			InverseSquareRoot(toCamera.x * toCamera.x + toCamera.y * toCamera.y + toCamera.z * toCamera.z);
		float flatness = 1.0f - (float)fabs(invLength * toCamera.y);
		float stretch = Scale / (flatness * (Ratio - 1.0f) + 1.0f);
		m[0] *= Scale;
		m[1] *= Scale;
		m[2] *= Scale;
		m[3] *= stretch;
		m[4] *= stretch;
		m[5] *= stretch;
		m[6] *= stretch;
		m[7] *= stretch;
		m[8] *= stretch;

		LHPoint sun = LH3DTech::g_sun_light;
		LH3DTech::SetSun(LHPoint(0.0f, 500000.0f, 0.0f));
		LH3DPrimitive::MIN_LIGHT = 210;
		LH3DStaticObject::Draw();
		LH3DPrimitive::MIN_LIGHT = 90;
		LH3DTech::SetSun(sun);
	}
	else
	{
		m[0] *= Scale;
		m[1] *= Scale;
		m[2] *= Scale;
		m[3] *= Scale;
		m[4] *= Scale;
		m[5] *= Scale;
		m[6] *= Scale;
		m[7] *= Scale;
		m[8] *= Scale;
		AnimTime = AnimTime + (int)(LH3DTech::GetGameTimeInc() * 0.255);
		if (AnimTime > LH3D_MIST_CYCLE_TIME)
		{
			AnimTime %= LH3D_MIST_CYCLE_TIME;
		}
		unsigned long frame = (long)(float)(AnimTime * 45 / LH3D_MIST_CYCLE_TIME) & 0xf;
		SetAnimatedUV((frame & 7) * 0.125f, ((frame >> 3) & 7) * 0.125f);

		LH3DColorWord oldColor = color;
		LH3DColorWord lit = oldColor;
		LH3DIsland::GetColorAndSpecularWithFog(pos, &lit, &specular);
		LH3DColor litChannels(lit);
		LH3DColor oldChannels(oldColor);
		color = LH3DColor(oldChannels.r * litChannels.r / 255, oldChannels.g * litChannels.g / 255,
		                  oldChannels.b * litChannels.b / 255, oldChannels.a)
		            .GetColor();
		LH3DStaticObject::Draw();
		color = oldColor;
	}
	LH3DMaterial::g_b_force_double_sided = false;
	LH3DRender::g_b_do_update_material = true;
}

// The out-of-line copies of LH3DObject's virtual accessors, which the original compiled where its vtable is.

bool32_t LH3DObject::IsPreSetup()
{
	return HumanShadowed | SuperSortedPolys | FastBlending | Human | VisageId;
}

float LH3DObject::GetU()
{
	return u;
}

float LH3DObject::GetV()
{
	return v;
}

void LH3DObject::SetPosition(float x, float y, float z)
{
	matrix.Translation(LHPoint(x, y, z));
}

void LH3DObject::SetColorSpecular(unsigned long color, unsigned long specular)
{
	this->color = color;
	this->specular = specular;
}

void LH3DObject::SetWindowColor(unsigned long color)
{
	WindowColor = *(LH3DColor*)&color;
}

void LH3DObject::SetNeedSorting(bool32_t value)
{
	if (value)
	{
		NeedSorting = true;
	}
	else
	{
		NeedSorting = false;
	}
}

bool32_t LH3DObject::IsNeedSorting()
{
	return NeedSorting;
}

bool32_t LH3DObject::IsDynamicLighting()
{
	return DynamicLighting;
}

void LH3DObject::SetEnumFlag(bool32_t flag)
{
	if (flag)
	{
		EnumFlag = true;
	}
	else
	{
		EnumFlag = false;
	}
}

bool32_t LH3DObject::GetEnumFlag()
{
	return EnumFlag;
}

bool32_t LH3DObject::GetSpecialLight()
{
	return Flags2 >> 3 & 1;
}

void LH3DObject::SetDontDraw(bool32_t dont_draw)
{
	if (dont_draw)
	{
		Flags2 |= 0x10;
	}
	else
	{
		Flags2 &= ~0x10;
	}
}

bool32_t LH3DObject::GetDontDraw()
{
	return Flags2 >> 4 & 1;
}

bool32_t LH3DObject::IsCastDynamicShadow()
{
	return CastDynamicShadow;
}

void LH3DObject::SetShadowOnTexture(bool32_t shadow_on_texture)
{
	if (shadow_on_texture)
	{
		ShadowOnTexture = true;
	}
	else
	{
		ShadowOnTexture = false;
	}
}

bool32_t LH3DObject::IsShadowOnTexture()
{
	return ShadowOnTexture;
}

void LH3DObject::SetShadowOnTextureChroma(bool32_t shadow_on_texture_chroma)
{
	if (shadow_on_texture_chroma)
	{
		ShadowOnTextureChroma = true;
	}
	else
	{
		ShadowOnTextureChroma = false;
	}
}

bool32_t LH3DObject::IsShadowOnTextureChroma()
{
	return ShadowOnTextureChroma;
}

bool32_t LH3DObject::IsDisappear()
{
	return Disappear;
}

bool32_t LH3DObject::IsNeedClipping()
{
	return NeedClipping || (Flags2 & 0x80);
}

bool32_t LH3DObject::IsHuman()
{
	return Human;
}

void LH3DObject::SetHuman()
{
	Human = 1;
}

bool32_t LH3DObject::IsHumanShadowed()
{
	return HumanShadowed;
}

void LH3DObject::SetHumanShadowed(bool32_t human_shadowed)
{
	if (human_shadowed)
	{
		HumanShadowed = true;
	}
	else
	{
		HumanShadowed = false;
	}
}

bool32_t LH3DObject::IsGlowing()
{
	return Glowing;
}

bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

bool32_t LH3DObject::IsNeedTilling()
{
	return NeedTilling;
}

void LH3DObject::SetAnimatedUV(bool32_t animated)
{
	if (animated)
	{
		AnimatedUV = true;
	}
	else
	{
		AnimatedUV = false;
	}
}

void LH3DObject::SetAnimatedUV(float u_speed, float v_speed)
{
	if (u_speed == 0.0f && v_speed == 0.0f)
	{
		SetAnimatedUV(false);
		u = v = 0.0f;
	}
	else
	{
		u = u_speed;
		v = v_speed;
		SetAnimatedUV(true);
	}
}

bool32_t LH3DObject::IsComplex()
{
	return false;
}

bool32_t LH3DObject::IsAnimated()
{
	return false;
}

bool32_t LH3DObject::IsHDO()
{
	return false;
}

long LH3DObject::GetLod()
{
	return Lod;
}

void LH3DObject::SetStatus(long status)
{
	Status = status;
}

long LH3DObject::GetStatus()
{
	return Status;
}

bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

bool32_t LH3DObject::IsTemple()
{
	return false;
}
