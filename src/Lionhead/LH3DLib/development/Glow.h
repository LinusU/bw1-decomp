#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DMaterial.h" /* For struct LH3DMaterial */
#include "LHPoint.h"      /* For struct LHPoint */

// Forward Declares

class LH3DObject;
struct LH3DColor;
struct LH3DOrientSprite;

#define GLOW_CORE_SIZE_FACTOR 2.0f

class GlowManager
{
public:
	LH3DColor*        Colours; /* 0x0 */
	LHPoint*          Points;
	long*             Indices;
	float*            UVs;
	long              NumVertices; /* 0x10 */
	long              NumIndices;
	LH3DOrientSprite* Sprite; /* 0x18 */
	uint32_t          NumGlows;
	uint8_t*          Data;
	float             Time;

	// Constructors

	// BW1W120 0083d750 BW1M119 010cf0d0 (LHCombined Release)
	GlowManager();
	// BW1W120 0083d7b0 BW1M119 010cf040 (LHCombined Release)
	~GlowManager();

	// Non-virtual methods

	// BW1W120 0083d7d0 BW1M119 010cedf0 (LHCombined Release)
	void Load(char* file_name);
	// BW1W120 0083d8d0 BW1M119 010ce370 (LHCombined Release)
	void Draw(LH3DObject* object, float scale, bool volumetric);
	// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
	void DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size);
	// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
	void DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
	                   float end_radius, unsigned long colour);
};

struct AEChurchLight
{
	int           NumQuads;
	LHPoint       Position;
	float         Radius;
	LH3DMaterial* Material;
	int           QuadsPerBatch;
	LH3DColor*    Colours;
	LHPoint*      Points;
	long*         Indices;
	float*        UVs;
	int           NumVertices;
	int           NumIndices;
	int           NumVertexPairs;

	// Constructors

	// BW1W120 0083d740 BW1M119 010cf560 (LHCombined Release)
	AEChurchLight();
	// BW1W120 0083c8d0 BW1M119 010cf420 (LHCombined Release)
	~AEChurchLight()
	{
		delete[] Colours;
		delete[] Points;
		delete[] Indices;
		delete[] UVs;
		delete Material;
	}

	// Non-virtual methods

	// BW1W120 inlined BW1M119 015444d0
	void Draw() { DrawLight(); }
	// BW1W120 0083d4b0 BW1M119 010cf5d0 (LHCombined Release)
	void DrawLight();
};

class VolLightManager
{
public:
	int            NumLights;
	AEChurchLight* Lights;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	VolLightManager() : NumLights(0), Lights(NULL) {}
	// BW1W120 inlined BW1M119 inlined
	~VolLightManager() { delete[] Lights; }

	// Non-virtual methods

	// BW1W120 0083d520 BW1M119 010cf1c0 (LHCombined Release)
	void Init(LH3DObject* object, float scale);
	// BW1W120 inlined BW1M119 inlined
	void Draw()
	{
		for (int i = 0; i < NumLights; i++)
		{
			Lights[i].Draw();
		}
	}
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
