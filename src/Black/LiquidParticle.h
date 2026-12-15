#ifndef BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H
#define BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

// Forward Declares

class GInterface;

struct LiquidParticle
{
	LHPoint  Position; /* 0x0 */
	LHPoint  Velocity;
	uint32_t Type; /* 0x18 */
	uint32_t Variant;
	uint32_t Colour; /* 0x20 */
	float    Age;
	float    Size;

	// BW1W120 00845fa0 BW1M119 null
	void Initialise(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00846010 BW1M119 null
	bool32_t Update(float time);
	// BW1W120 00846280 BW1M119 null
	void Draw();
};
static_assert(sizeof(LiquidParticle) == 0x2c, "Data type is of wrong size");

struct LiquidParticleGroup
{
	// BW1W120 00ef7538
	static LiquidParticleGroup* first;
	// BW1W120 00ef753c
	static LiquidParticleGroup* system;

	struct LiquidParticle       ParticleBuffer[0x400]; /* 0x0 */
	uint32_t                    ParticleCount;         /* 0xb000 */
	struct LHPoint              point;
	struct LiquidParticleGroup* next; /* 0xb010 */
	GInterface*                 iface;
	void(__cdecl* sparkle_func)(struct LiquidParticleGroup* param_0, GInterface* param_1);

	// BW1W120 00845d30 BW1M119 01043690 (LHCombined Release)
	void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00845cd0 BW1M119 null
	void Draw();
	// BW1W120 00845ee0 BW1M119 null
	void DrawLiquidParticles_();
	// BW1W120 00845f20 BW1M119 null
	void UpdateLiquidParticles_(float time);
	// BW1W120 00845df0 BW1M119 null
	static void InitialiseLiquidParticles();
	// BW1W120 00845d80 BW1M119 null
	static void UninitialiseLiquidParticles();
	// BW1W120 005529e0 BW1M119 inlined
	void SetPoint(LHPoint new_point) { point = new_point; }
};
static_assert(sizeof(LiquidParticleGroup) == 0xb01c, "Data type is of wrong size");

// BW1W120 005cdfc0 BW1M119 01364360
void __cdecl sparklecbstub__FP19LiquidParticleGroupUl(struct LiquidParticleGroup* param_1, GInterface* param_2);

// BW1W120 00845d00 BW1M119 null
void UpdateLiquidParticles(float time);
// BW1W120 00845c50 BW1M119 null
void DrawLiquidParticles();
// BW1W120 00845c00 BW1M119 null
void InitialiseLiquidParticles();
// BW1W120 00845c10 BW1M119 null
void UninitialiseLiquidParticles();

struct LH3DMaterial;
struct LH3DSprite;

// BW1W120 00ef7534
extern LH3DSprite* LSprite;
// BW1W120 00ef7524
extern LH3DMaterial* AMat;
// BW1W120 00ef7520
extern LH3DMaterial* CMat;
// BW1W120 00ef751c
extern LH3DMaterial* EMat;

#define LIQUID_PARTICLE_TYPE_PUFF 4

// BW1W120 00845c20 BW1M119 01043c90 (LHCombined Release)
void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);

#endif /* BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H */
