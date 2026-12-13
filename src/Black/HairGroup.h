#ifndef BW1_DECOMP_HAIR_GROUP_INCLUDED_H
#define BW1_DECOMP_HAIR_GROUP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

// Forward Declares

struct LH3DHair;
struct LH3DMaterial;
struct LH3DMesh;
class LHFile;

struct HairGroup
{
	bool      field_0x0;
	int       HairCount;
	uint32_t  field_0x8[0x3];
	uint32_t  field_0x14[0x3];
	uint32_t  field_0x20[0x3];
	float     field_0x2c[0x3];
	float     field_0x38[0x3];
	float     field_0x44[0x3];
	float     field_0x50[0x3];
	uint32_t  Count0x5c;
	uint32_t  field_0x60;
	float     EvilGood;
	uint32_t  field_0x68;
	int       Style;
	uint32_t  field_0x70;
	LH3DHair* hairs;
	uint32_t  field_0x78;

	// Non-virtual methods

	// BW1W120 00847b50 BW1M119 01040650 (LHCombined Release)
	void DeleteHair(int param_1);
	// BW1W120 008479e0 BW1M119 01040980 (LHCombined Release)
	void Init(long param_1);
	// BW1W120 00848180 BW1M119 01138420 (LHCombined Release)
	void ReadBinary(LHFile* file);
	// BW1W120 00847ce0 BW1M119 inlined (LHCombined Release)
	void Draw();
#if defined(BW1_NATIVE)
	// BW1W120 00847c90 BW1M119 inlined (LHCombined Release)
	void Update(LH3DMesh* mesh, float param_2, float param_3, LH3DMaterial* material);
#endif
	// BW1W120 00848040 BW1M119 011399c0 (LHCombined Release)
	void WriteBinary(LHFile* file);
};

#endif /* BW1_DECOMP_HAIR_GROUP_INCLUDED_H */
