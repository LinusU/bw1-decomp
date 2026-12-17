#ifndef BW1_DECOMP_LH3D_HAIR_INCLUDED_H
#define BW1_DECOMP_LH3D_HAIR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include "MeshIntersect.h" /* For struct MeshIntersect */
#include "LHPoint.h"       /* For struct LHPoint */

// Forward Declares

struct HairGroup;
class LHFile;

struct LH3DHairPoint
{
	LHPoint field_0x0[0x3];
};

struct LH3DHair
{
	LHPoint        field_0x0[0x3];
	uint32_t       field_0x24;
	uint32_t       field_0x28;
	uint32_t       field_0x2c;
	uint32_t       field_0x30;
	LH3DHairPoint* field_0x34;
	MeshIntersect  intersect;
	HairGroup*     hair_group; /* 0x60 */

	// Constructors

	// BW1W120 00846680 BW1M119 inlined
	LH3DHair();
	// BW1W120 inlined BW1M119 011122d0
	~LH3DHair()
	{
		if (field_0x34 != NULL)
		{
			delete[] field_0x34;
		}
	}

	// Non-virtual methods

	// BW1W120 00847890 BW1M119 01040b30 (LHCombined Release)
	void ReadBinary(LHFile* file, uint32_t param_3, uint32_t point_count, HairGroup* group);
	// BW1W120 00847060 BW1M119 inlined (LHCombined Release)
	void Draw();
	// BW1W120 008467c0 BW1M119 inlined (LHCombined Release)
	void Update(float param_1);
};

#endif /* BW1_DECOMP_LH3D_HAIR_INCLUDED_H */
