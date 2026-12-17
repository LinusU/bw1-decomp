#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include <stdint.h> /* For uint32_t, uint8_t */

#include "LHPoint.h" /* For struct LHPoint */

// Forward Declares

class LH3DObject;
struct LH3DColor;
struct LH3DMaterial;
struct LH3DSubMesh;
struct LHMatrix;
struct LH3DOrientSprite;
struct SubmeshName;

#define GLOW_CORE_SIZE_FACTOR 2.0f

// The glow sprites of a citadel room: a list of positions loaded from the room's lights file, drawn as one batch of
// orient sprites.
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

	// BW1W120 0083d750
	GlowManager();
	// BW1W120 0083d7b0
	~GlowManager();

	// Non-virtual methods

	// BW1W120 0083d7d0
	void Load(char* file_name);
	// BW1W120 0083d8d0
	void Draw(LH3DObject* object, float scale, bool volumetric);
	// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
	void DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size);
	// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
	void DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
	                   float end_radius, unsigned long colour);
};

#ifndef VERSION_BW1W100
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
	~AEChurchLight();

	// Non-virtual methods

	// BW1W120 0083ce80
	void Build(LHMatrix* matrix, LH3DSubMesh* sub_mesh, unsigned long colour, LHPoint position, float radius);
	// BW1W120 0083d3c0
	void SetShape(float radius, LHPoint* position);
	// BW1W120 0083d4b0
	void Draw();
};
#endif

// The light shafts of a citadel room, one per flagged sub mesh of its mesh.
class VolLightManager
{
public:
	int            NumLights;
	AEChurchLight* Lights;

	// Non-virtual methods

	// BW1W120 0083d520
	void Init(LH3DObject* object, float scale);
	void Draw();
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
