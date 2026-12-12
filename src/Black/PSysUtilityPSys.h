#ifndef BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H
#define BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H

#include <stdint.h> /* For uint8_t */

class PSysUtilityPSys
{
public:
	uint8_t field_0x0[0x40];

	// BW1W120 00d4e0e8
	static PSysUtilityPSys* Instance;

	// BW1W120 inlined BW1M119 inlined
	PSysUtilityPSys();

	// BW1W120 006722a0 BW1M119 013e69f0
	void InitialiseOneTimeOnly();
	// BW1W120 006722b0 BW1M119 013e69b0
	void CloseOneTimeOnly();
};

#endif /* BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H */
