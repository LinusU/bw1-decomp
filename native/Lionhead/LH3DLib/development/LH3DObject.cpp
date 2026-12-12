// Native, non-matching implementations of the base-class virtual functions of LH3DObject that upstream has not
// decompiled yet: the flag accessors and the defaults that derived objects override.
#include <Lionhead/LH3DLib/development/LH3DObject.h>

#include <Lionhead/LH3DLib/development/LH3DMesh.h>

#define LH3D_OBJECT_STAGE_DEFAULT       0.5f
#define LH3D_OBJECT_NASTY_DEFAULT       0.5f
#define LH3D_OBJECT_STAGE_SCALE_DEFAULT 0x7f
#define LH3D_OBJECT_FAST_BLEND_ALPHA    255.0f

// BW1W120 007f96e0 BW1M119 010293e0 (LHCombined Release)
float LH3DObject::GetU()
{
	return u;
}

// BW1W120 007f96f0 BW1M119 010293b0 (LHCombined Release)
float LH3DObject::GetV()
{
	return v;
}

// BW1W120 007f9700 BW1M119 010606e0 (LHCombined Release)
void LH3DObject::SetNoSnow(bool32_t no_snow)
{
	Flags2 = (Flags2 & ~LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW) |
	         ((no_snow & 1) << LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW_BIT);
}

// BW1W120 007f9720 BW1M119 0109d530 (LHCombined Release)
bool32_t LH3DObject::IsNoSnow()
{
	return (Flags2 >> LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW_BIT) & 1;
}

// BW1W120 007f9730 BW1M119 01020630 (LHCombined Release)
void LH3DObject::SetPosition(float x, float y, float z)
{
	matrix.SetIdentity();
	matrix._41 = x;
	matrix._42 = y;
	matrix._43 = z;
}

// BW1W120 007f9770 BW1M119 010205e0 (LHCombined Release)
void LH3DObject::SetColorSpecular(unsigned long color, unsigned long specular)
{
	this->color = (LH3DColorWord)color;
	this->specular = (LH3DColorWord)specular;
}

// BW1W120 007f9780 BW1M119 01019f00 (LHCombined Release)
void LH3DObject::SetWindowColor(unsigned long color)
{
	WindowColor = LH3DColor(color);
}

// BW1W120 007f9790 BW1M119 01092730 (LHCombined Release)
void LH3DObject::SetSnowlevel(int level)
{
	SnowLevel = level;
}

// BW1W120 007f97a0 BW1M119 01007860 (LHCombined Release)
void LH3DObject::SetNeedSorting(bool32_t value)
{
	NeedSorting = value ? true : false;
}

// BW1W120 007f97c0 BW1M119 01027f40 (LHCombined Release)
bool32_t LH3DObject::IsNeedSorting()
{
	return NeedSorting;
}

// BW1W120 007f97d0 BW1M119 01029410 (LHCombined Release)
bool32_t LH3DObject::IsDynamicLighting()
{
	return DynamicLighting;
}

// BW1W120 007f97e0 BW1M119 010bb0e0 (LHCombined Release)
void LH3DObject::SetEnumFlag(bool32_t flag)
{
	EnumFlag = flag ? true : false;
}

// BW1W120 007f9800 BW1M119 010bafd0 (LHCombined Release)
bool32_t LH3DObject::GetEnumFlag()
{
	return EnumFlag;
}

// BW1W120 007f9810 BW1M119 0109f360 (LHCombined Release)
void LH3DObject::SetSpecialLight(bool32_t special_light)
{
	if (special_light)
	{
		Flags2 |= LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	}
	else
	{
		Flags2 &= ~LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	}
}

// BW1W120 007f9830 BW1M119 01017cf0 (LHCombined Release)
bool32_t LH3DObject::GetSpecialLight()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT) != 0;
}

// BW1W120 007f9840 BW1M119 010b0270 (LHCombined Release)
void LH3DObject::SetDontDraw(bool32_t dont_draw)
{
	if (dont_draw)
	{
		Flags2 |= LH3D_OBJECT_FLAGS2_DONT_DRAW;
	}
	else
	{
		Flags2 &= ~LH3D_OBJECT_FLAGS2_DONT_DRAW;
	}
}

// BW1W120 007f9860 BW1M119 010274e0 (LHCombined Release)
bool32_t LH3DObject::GetDontDraw()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_DONT_DRAW) != 0;
}

// BW1W120 007f9870 BW1M119 010294a0 (LHCombined Release)
bool32_t LH3DObject::IsCastDynamicShadow()
{
	return CastDynamicShadow;
}

// BW1W120 007f9880 BW1M119 01046b50 (LHCombined Release)
void LH3DObject::SetShadowOnTexture(bool32_t shadow_on_texture)
{
	ShadowOnTexture = shadow_on_texture ? true : false;
}

// BW1W120 007f98a0 BW1M119 01070570 (LHCombined Release)
bool32_t LH3DObject::IsShadowOnTexture()
{
	return ShadowOnTexture;
}

// BW1W120 007f98b0 BW1M119 01145eb0 (LHCombined Release)
void LH3DObject::SetShadowOnTextureChroma(bool32_t shadow_on_texture_chroma)
{
	ShadowOnTextureChroma = shadow_on_texture_chroma ? true : false;
}

// BW1W120 007f98d0 BW1M119 0100d800 (LHCombined Release)
bool32_t LH3DObject::IsShadowOnTextureChroma()
{
	return ShadowOnTextureChroma;
}

// BW1W120 007f9900 BW1M119 01027fc0 (LHCombined Release)
bool32_t LH3DObject::IsDisappear()
{
	return Disappear;
}

// BW1W120 007f9930 BW1M119 01028510 (LHCombined Release)
bool32_t LH3DObject::IsNeedClipping()
{
	return NeedClipping || (Flags2 & LH3D_OBJECT_FLAGS2_NEED_CLIPPING);
}

// BW1W120 007f9950 BW1M119 010e01b0 (LHCombined Release)
int LH3DObject::GetVisageId()
{
	return VisageId;
}

// BW1W120 007f9960 BW1M119 010ad500 (LHCombined Release)
void LH3DObject::SetVisage(long visage_id)
{
	VisageId = visage_id;
}

// BW1W120 007f9980 BW1M119 01027070 (LHCombined Release)
bool32_t LH3DObject::IsHuman()
{
	return Human;
}

// BW1W120 007f9990 BW1M119 010bfe00 (LHCombined Release)
void LH3DObject::SetHuman()
{
	Human = 1;
}

// BW1W120 007f99b0 BW1M119 010d0ff0 (LHCombined Release)
bool32_t LH3DObject::IsInBuild()
{
	return InBuild;
}

// BW1W120 007f99c0 BW1M119 010b4ea0 (LHCombined Release)
void LH3DObject::SetInBuild(bool32_t in_build)
{
	InBuild = in_build ? true : false;
}

// BW1W120 007f99e0 BW1M119 0101f050 (LHCombined Release)
bool32_t LH3DObject::IsHumanShadowed()
{
	return HumanShadowed;
}

// BW1W120 007f99f0 BW1M119 0111ca20 (LHCombined Release)
void LH3DObject::SetHumanShadowed(bool32_t human_shadowed)
{
	HumanShadowed = human_shadowed ? true : false;
}

// BW1W120 007f9a10 BW1M119 0101e9d0 (LHCombined Release)
bool32_t LH3DObject::IsGlowing()
{
	return Glowing;
}

// BW1W120 007f9a20 BW1M119 01001ac0 (LHCombined Release)
void LH3DObject::SetIsGlowing(bool32_t is_glowing)
{
	Glowing = is_glowing ? true : false;
}

// BW1W120 007f9a40 BW1M119 010156d0 (LHCombined Release)
bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

// BW1W120 007f9a50 BW1M119 010a2d40 (LHCombined Release)
void LH3DObject::SetSuperSortedPolys(bool32_t super_sorted_polys)
{
	SuperSortedPolys = super_sorted_polys ? true : false;
}

// BW1W120 007f9a70 BW1M119 0101c280 (LHCombined Release)
bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

// BW1W120 007f9a80 BW1M119 01066720 (LHCombined Release)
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
	float alpha = blend * LH3D_OBJECT_FAST_BLEND_ALPHA;
	Alpha = (uint8_t)(int)alpha;
	FastBlendingMesh = mesh2;
	if (alpha != 0.0f)
	{
		FastBlending = true;
	}
}

// BW1W120 007f9b10 BW1M119 01098e80 (LHCombined Release)
void LH3DObject::SetNeedTilling(bool32_t need_tilling)
{
	NeedTilling = need_tilling ? true : false;
}

// BW1W120 007f9b30 BW1M119 01029370 (LHCombined Release)
bool32_t LH3DObject::IsNeedTilling()
{
	return NeedTilling;
}

// BW1W120 007f9b40 BW1M119 01019280 (LHCombined Release)
void LH3DObject::SetAnimatedUV(bool32_t animated)
{
	AnimatedUV = animated ? true : false;
}

// BW1W120 007f9b70 BW1M119 010191c0 (LHCombined Release)
void LH3DObject::SetAnimatedUV(float u_speed, float v_speed)
{
	if (u_speed == 0.0f && v_speed == 0.0f)
	{
		SetAnimatedUV(false);
		u = 0.0f;
		v = 0.0f;
	}
	else
	{
		u = u_speed;
		v = v_speed;
		SetAnimatedUV(true);
	}
}

// BW1W120 007f9b60 BW1M119 010aeaf0 (LHCombined Release)
bool32_t LH3DObject::IsAnimatedUV()
{
	return AnimatedUV;
}

// BW1W120 007f9bd0 BW1M119 01028000 (LHCombined Release)
bool32_t LH3DObject::IsComplex()
{
	return false;
}

// BW1W120 007f9be0 BW1M119 010078d0 (LHCombined Release)
bool32_t LH3DObject::IsAnimated()
{
	return false;
}

// BW1W120 007f9bf0 BW1M119 0101df30 (LHCombined Release)
bool32_t LH3DObject::IsHDO()
{
	return false;
}

// BW1W120 007f9c00 BW1M119 010b9cb0 (LHCombined Release)
void LH3DObject::SetHDO() {}

// BW1W120 007f9c30 BW1M119 01029270 (LHCombined Release)
long LH3DObject::GetLod()
{
	return Lod;
}

// BW1W120 007f9c40 BW1M119 010b3250 (LHCombined Release)
void LH3DObject::SetStatus(long status)
{
	Status = status;
}

// BW1W120 007f9c60 BW1M119 010284d0 (LHCombined Release)
long LH3DObject::GetStatus()
{
	return Status;
}

// BW1W120 007f9c70 BW1M119 01070530 (LHCombined Release)
bool32_t LH3DObject::IsMorphWithLand()
{
	return false;
}

// BW1W120 007f9c80 BW1M119 0114cdc0 (LHCombined Release)
bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

// BW1W120 007f9c90 BW1M119 0100ba10 (LHCombined Release)
bool32_t LH3DObject::IsTemple()
{
	return false;
}

// BW1W120 007f9ca0 BW1M119 010705b0 (LHCombined Release)
bool32_t LH3DObject::IsChangedSize()
{
	return false;
}

// BW1W120 007f9cb0 BW1M119 010705f0 (LHCombined Release)
void LH3DObject::SetTempleLife(float temple_life) {}

// BW1W120 007f9cc0 BW1M119 01070630 (LHCombined Release)
LH3DMesh* LH3DObject::GetTempleEntrance()
{
	return NULL;
}

// BW1W120 007f9cd0 BW1M119 01070670 (LHCombined Release)
bool32_t LH3DObject::ProcessAlignement()
{
	return false;
}

// BW1W120 007f9ce0 BW1M119 010706b0 (LHCombined Release)
void LH3DObject::SetStage(float stage) {}

// BW1W120 007f9cf0 BW1M119 01070720 (LHCombined Release)
long LH3DObject::GetStage(float scale)
{
	return LH3D_OBJECT_STAGE_SCALE_DEFAULT;
}

// BW1W120 007f9d00 BW1M119 010706e0 (LHCombined Release)
float LH3DObject::GetStage()
{
	return LH3D_OBJECT_STAGE_DEFAULT;
}

// BW1W120 007f9d10 BW1M119 01070760 (LHCombined Release)
void LH3DObject::SetNasty(float nasty) {}

// BW1W120 007f9d20 BW1M119 01070790 (LHCombined Release)
float LH3DObject::GetNasty()
{
	return LH3D_OBJECT_NASTY_DEFAULT;
}

// BW1W120 007f9d30 BW1M119 01129d90 (LHCombined Release)
void LH3DObject::InitTemple(LHPoint* point, float percent_built) {}

// BW1W120 007fa250 BW1M119 01081470 (LHCombined Release)
void LH3DObject::SetPaper(bool32_t paper) {}

// BW1W120 007fa260 BW1M119 010814a0 (LHCombined Release)
bool32_t LH3DObject::IsPaper()
{
	return false;
}

// BW1W120 007fa270 BW1M119 01081430 (LHCombined Release)
void LH3DObject::DrawPartialyBuilt(float built) {}

// BW1W120 007fa280 BW1M119 010814e0 (LHCombined Release)
void LH3DObject::DrawSpecialLight(float time, unsigned long special_color) {}

// BW1W120 007fa290 BW1M119 01081520 (LHCombined Release)
void LH3DObject::DrawExtraMetric() {}

// BW1W120 007fa2a0 BW1M119 010699c0 (LHCombined Release)
void LH3DObject::DrawTextureShadow32x32(SubCollideDataRender* collide, SRTextured* rasterizer, TShadowInfo* shadow) {}

// BW1W120 007fa2b0 BW1M119 01081560 (LHCombined Release)
bool32_t LH3DObject::GetExtraPos(long index, LHMatrix* matrix)
{
	return false;
}

// BW1W120 007fa2c0 BW1M119 010815a0 (LHCombined Release)
bool32_t LH3DObject::GetNewEP(long index, long type, LHMatrix* matrix)
{
	return false;
}

// BW1W120 007fa2d0 BW1M119 010815e0 (LHCombined Release)
long LH3DObject::HowManyNewEp(long type)
{
	return 0;
}

// Folds the visage, human and blending flags into two bits; non-zero when any of them is set.
// BW1W120 007f96a0 BW1M119 inlined
bool32_t LH3DObject::IsPreSetup()
{
	uint32_t blending = FastBlending | SuperSortedPolys | HumanShadowed;
	uint32_t low = (VisageId & 1) | (Human & 1) | blending;
	uint32_t high = (VisageId >> 1) | (Human >> 1);
	return low | (high << 1);
}
