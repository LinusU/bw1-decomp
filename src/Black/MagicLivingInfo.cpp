#include "MagicLivingInfo.h"

// BW1W120 00d37dc8
GMagicLivingInfo GMagicLivingInfo::Infos[2];

// BW1W120 005fb900 BW1M119 inlined
MESH_LIST GMagicLivingInfo::GetMesh() const
{
	return Mesh;
}

// BW1W120 005fb910 BW1M119 inlined
GBaseInfo* GMagicLivingInfo::GetBaseInfo(uint32_t& param_1)
{
	param_1 = 2;
	return Infos;
}

// BW1W120 005fb980 BW1M119 inlined
GMagicLivingInfo::~GMagicLivingInfo() {}
