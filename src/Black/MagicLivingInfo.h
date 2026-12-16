#ifndef BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "LivingInfo.h" /* For struct GLivingInfo */

// Forward Declares

class Base;
class GBaseInfo;
class GObjectInfo;

class GMagicLivingInfo : public GLivingInfo
{
public:
	uint8_t   field_0x1f4[0xc];
	MESH_LIST Mesh; /* 0x200 */
	uint32_t  field_0x204;

	// Override methods

	// BW1W120 005fb980 BW1M119 inlined
	virtual ~GMagicLivingInfo();
	// BW1W120 005fb910 BW1M119 inlined
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);
	// BW1W120 005fb900 BW1M119 inlined
	virtual MESH_LIST GetMesh() const;

	// Static data

	// BW1W120 00d37dc8
	static GMagicLivingInfo Infos[2];
};

#endif /* BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H */
