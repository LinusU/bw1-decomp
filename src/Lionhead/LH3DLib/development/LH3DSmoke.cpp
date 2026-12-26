#include "LH3DSmoke.h"

#include "LH3DBoundingBox.h"                 /* For struct LH3DBoundingBox */
#include "LH3DMem.h"                         /* For class LH3DMem */
#include "LH3DMesh.h"                        /* For class LH3DMesh */
#include "LH3DMist.h"                        /* For class LH3DMist */
#include "LH3DObject.h"                      /* For class LH3DObject */
#include "LH3DRender.h"                      /* For class LH3DRender */
#include "LH3DSprite.h"                      /* For struct LH3DSprite */
#include "LH3DTech.h"                        /* For class LH3DTech */
#include "LH3DZSorter.h"                     /* For class LH3DZSorter */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include "LHRandom.h"                        /* For Random */
#include <math.h>                            /* For fabs */
#include <string.h>                          /* For memcpy */
#include "LH3DIsland.h"                      /* For LH3DIsland */
#include "LH3DMath.h"                        /* For InverseSquareRoot */
#include "LH3DPrimitive.h"                   /* For LH3DPrimitive::MIN_LIGHT */

#define LH3D_SMOKE_PUFF_COUNT     10
#define LH3D_SMOKE_PUFF_LIFETIME  900
#define LH3D_SMOKE_HAND_RADIUS_SQ 225.0f
#define LH3D_SMOKE_MAX_FRAME_TIME 100.0f
#define LH3D_MIST_CYCLE_TIME      900

static const float SmokeRiseScale = 2.55f;
static const float SmokeSpinScale = 0.765f;

LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);
float   g_wind_hand_power;

LH3DMist* LH3DMist::g_first_mist;

LH3DMesh* LH3DMist::g_mesh_mist;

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
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DSmoke::Draw,
		                                  (delta.y * delta.y + delta.x * delta.x) + delta.z * delta.z, 0);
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
		if ((to_hand.y * to_hand.y + to_hand.x * to_hand.x) + to_hand.z * to_hand.z < LH3D_SMOKE_HAND_RADIUS_SQ)
		{
			if (g_wind_hand_power > 1.0f)
			{
				wind.Set(g_wind_hand);
			}
			else
			{
#if defined(BW1_NATIVE)
				// The original evaluates arguments from right to left.
				float z = Random(-3.0f, 3.0f);
				float x = Random(-3.0f, 3.0f);
				wind.Set(x, 0.0f, z);
#else
				wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
#endif
			}
		}
		else
		{
#if defined(BW1_NATIVE)
			// The original evaluates arguments from right to left.
			float z = Random(-3.0f, 3.0f);
			float x = Random(-3.0f, 3.0f);
			wind.Set(x, 0.0f, z);
#else
			wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
#endif
		}
	}
	if (Turbulent)
	{
		wind.y -= 3.0f;
	}

	float elapsed = LH3DTech::GetGameTimeInc() * 0.001f;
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
#if defined(BW1_NATIVE)
				// The original evaluates arguments from right to left.
				float z = Random(-4.0f, 4.0f);
				float y = Random(3.0f, 4.0f);
				float x = Random(-4.0f, 4.0f);
				PuffVelocity[i].Set(x, y, z);
#else
				PuffVelocity[i].Set(Random(-4.0f, 4.0f), Random(3.0f, 4.0f), Random(-4.0f, 4.0f));
#endif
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
	if (g_mesh_mist != NULL)
	{
		g_mesh_mist->Release();
		g_mesh_mist = NULL;
	}
	return true;
}

LH3DMist::LH3DMist()
{
	if (g_mesh_mist == NULL)
	{
		uint32_t length;
		LHFileLength(LH3D_MIST_MESH_PATH, &length);
		void* buffer = LH3DMem::Alloc(length);
		LHLoadData(LH3D_MIST_MESH_PATH, buffer, length, NULL);
		g_mesh_mist = LH3DMesh::Create(buffer, true);
		LH3DMem::Free(buffer);
	}
	field_0x98 = 0;
	Flags = 0;
	AnimTime = (int)Random(0.0f, LH3D_MIST_ANIMATION_FRAMES) & (LH3D_MIST_ANIMATION_FRAMES - 1);
	Scale = 1.0f;
	Ratio = LH3D_MIST_DEFAULT_RATIO;
	Alpha = LH3D_MIST_DEFAULT_ALPHA;
	next = g_first_mist;
	g_first_mist = this;
	SetMesh(g_mesh_mist, NULL, NULL);
	specular = 0;
	color = LH3D_PACK_COLOR(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX,
	                        LH3D_MIST_DEFAULT_ALPHA);
}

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

void LH3DObject::SetNoSnow(bool32_t no_snow)
{
	Flags2 = (Flags2 & ~0x20) | (no_snow & 1) << 5;
}

bool32_t LH3DObject::IsNoSnow()
{
	return Flags2 >> 5 & 1;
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

void LH3DObject::SetSnowlevel(int level)
{
	SnowLevel = level;
}

void LH3DObject::SetNeedSorting(bool32_t value)
{
	if (value)
		Flags1 |= LH3D_OBJECT_FLAGS1_NEED_SORTING;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_NEED_SORTING;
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
		Flags1 |= LH3D_OBJECT_FLAGS1_ENUM_FLAG;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_ENUM_FLAG;
}

bool32_t LH3DObject::GetEnumFlag()
{
	return EnumFlag;
}

void LH3DObject::SetSpecialLight(bool32_t special_light)
{
	if (special_light)
		Flags2 |= LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	else
		Flags2 &= ~LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
}

bool32_t LH3DObject::GetSpecialLight()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT) != 0;
}

void LH3DObject::SetDontDraw(bool32_t dont_draw)
{
	if (dont_draw)
		Flags2 |= LH3D_OBJECT_FLAGS2_DONT_DRAW;
	else
		Flags2 &= ~LH3D_OBJECT_FLAGS2_DONT_DRAW;
}

bool32_t LH3DObject::GetDontDraw()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_DONT_DRAW) != 0;
}

bool32_t LH3DObject::IsCastDynamicShadow()
{
	return CastDynamicShadow;
}

void LH3DObject::SetShadowOnTexture(bool32_t shadow_on_texture)
{
	if (shadow_on_texture)
		Flags1 |= LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE;
}

bool32_t LH3DObject::IsShadowOnTexture()
{
	return ShadowOnTexture;
}

void LH3DObject::SetShadowOnTextureChroma(bool32_t shadow_on_texture_chroma)
{
	if (shadow_on_texture_chroma)
		Flags1 |= LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE_CHROMA;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE_CHROMA;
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
	return NeedClipping || (Flags2 & LH3D_OBJECT_FLAGS2_NEED_CLIPPING);
}

int LH3DObject::GetVisageId()
{
	return VisageId;
}

void LH3DObject::SetVisage(long visage_id)
{
	VisageId = visage_id;
}

bool32_t LH3DObject::IsHuman()
{
	return Human;
}

void LH3DObject::SetHuman()
{
	Human = true;
}

bool32_t LH3DObject::IsInBuild()
{
	return InBuild;
}

void LH3DObject::SetInBuild(bool32_t in_build)
{
	if (in_build)
	{
		InBuild = true;
	}
	else
	{
		InBuild = false;
	}
}

bool32_t LH3DObject::IsHumanShadowed()
{
	return HumanShadowed;
}

void LH3DObject::SetHumanShadowed(bool32_t human_shadowed)
{
	if (human_shadowed)
		Flags1 |= LH3D_OBJECT_FLAGS1_HUMAN_SHADOWED;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_HUMAN_SHADOWED;
}

bool32_t LH3DObject::IsGlowing()
{
	return Glowing;
}

void LH3DObject::SetIsGlowing(bool32_t is_glowing)
{
	if (is_glowing)
	{
		Glowing = true;
	}
	else
	{
		Glowing = false;
	}
}

bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

void LH3DObject::SetSuperSortedPolys(bool32_t super_sorted_polys)
{
	if (super_sorted_polys)
	{
		SuperSortedPolys = true;
	}
	else
	{
		SuperSortedPolys = false;
	}
}

bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

void LH3DObject::SetFastBlending(float blend, LH3DMesh* mesh1, LH3DMesh* mesh2)
{
	if (blend < 0.0f)
	{
		blend = 0.0f;
	}
	else if (blend > 1.0f)
	{
		blend = 1.0f;
	}
	GetMesh()->Blend(mesh1, mesh2, blend, false);
	Alpha = (uint8_t)(blend * 255.0f);
	FastBlendingMesh = mesh2;
	if (blend * 255.0f != 0.0f)
	{
		FastBlending = true;
	}
}

void LH3DObject::SetNeedTilling(bool32_t need_tilling)
{
	if (need_tilling)
	{
		NeedTilling = true;
	}
	else
	{
		NeedTilling = false;
	}
}

bool32_t LH3DObject::IsNeedTilling()
{
	return NeedTilling;
}

void LH3DObject::SetAnimatedUV(bool32_t animated)
{
	if (animated)
		Flags1 |= LH3D_OBJECT_FLAGS1_ANIMATED_UV;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_ANIMATED_UV;
}

bool32_t LH3DObject::IsAnimatedUV()
{
	return AnimatedUV;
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

void LH3DObject::SetHDO() {}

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

bool32_t LH3DObject::IsMorphWithLand()
{
	return false;
}

bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

bool32_t LH3DObject::IsTemple()
{
	return false;
}

bool32_t LH3DObject::IsChangedSize()
{
	return false;
}

void LH3DObject::SetTempleLife(float life) {}

LH3DMesh* LH3DObject::GetTempleEntrance()
{
	return NULL;
}

bool32_t LH3DObject::ProcessAlignement()
{
	return false;
}

void LH3DObject::SetStage(float stage) {}

long LH3DObject::GetStage(float scale)
{
	return 0x7f;
}

float LH3DObject::GetStage()
{
	return 0.5f;
}

void LH3DObject::SetNasty(float nasty) {}

float LH3DObject::GetNasty()
{
	return 0.5f;
}

void LH3DObject::InitTemple(LHPoint* point, float percent_built) {}

void LH3DObject::SetPaper(bool32_t paper) {}

bool32_t LH3DObject::IsPaper()
{
	return false;
}

void LH3DObject::DrawPartialyBuilt(float built) {}

void LH3DObject::DrawSpecialLight(float time, unsigned long special_color) {}

void LH3DObject::DrawExtraMetric() {}

void LH3DObject::DrawTextureShadow32x32(SubCollideDataRender* collide, SRTextured* rasterizer, TShadowInfo* shadow) {}

bool32_t LH3DObject::GetExtraPos(long index, LHMatrix* matrix)
{
	return false;
}

bool32_t LH3DObject::GetNewEP(long index, long type, LHMatrix* matrix)
{
	return false;
}

long LH3DObject::HowManyNewEp(long type)
{
	return 0;
}

inline LH3DStaticObject::~LH3DStaticObject()
{
	g_count_static_object--;
}

bool32_t LH3DMist::IsFootPrintOnTexture()
{
	return false;
}

bool32_t LH3DMist::DrawWithClipping()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDING_BOX_SCALE;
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
		AnimTime = AnimTime + (int)(LH3DTech::GetGameTimeInc() * 0.255f);
		if (AnimTime > LH3D_MIST_CYCLE_TIME)
		{
			AnimTime %= LH3D_MIST_CYCLE_TIME;
		}
		unsigned long frame = (long)(float)(AnimTime * 45 / LH3D_MIST_CYCLE_TIME) & 0xf;
		SetAnimatedUV((frame & 7) * 0.125f, ((frame >> 3) & 7) * 0.125f + 0.25f);

		LHPoint toCamera = *LH3DTech::GetCameraPosition() - *pos;
		float   invLength =
			InverseSquareRoot((toCamera.y * toCamera.y + toCamera.x * toCamera.x) + toCamera.z * toCamera.z);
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
		AnimTime = AnimTime + (int)(LH3DTech::GetGameTimeInc() * 0.255f);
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

void LH3DMist::AddDrawing()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDING_BOX_SCALE;
	box.centre.SetNull();
	if (box.CheckRegionOnScreen(this))
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DObject::Draw,
		                                  LH3DTech::GetValueForZSorter(matrix.GetPos()), 0);
	}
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
