#ifndef BW1_DECOMP_ERROR_CODES_INCLUDED_H
#define BW1_DECOMP_ERROR_CODES_INCLUDED_H

#include "LHLogger.h" /* For LHErrorCode */

// BW1W120 1001d050 BW1M119 011df5bc (LHCombined Release)
#if defined(BW1_NATIVE)
extern LH_LOG_API LHErrorCode LH_DX_Errors[];
#else
LH_LOG_API LHErrorCode LH_DX_Errors[];
#endif
// BW1W120 1001db38 BW1M119 011e00a4 (LHCombined Release)
#if defined(BW1_NATIVE)
extern LH_LOG_API LHErrorCode LH_WS_Errors[];
#else
LH_LOG_API LHErrorCode LH_WS_Errors[];
#endif

#endif /* BW1_DECOMP_ERROR_CODES_INCLUDED_H */
