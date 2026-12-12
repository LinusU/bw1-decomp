#ifndef BW1_DECOMP_LANGUAGE_INCLUDED_H
#define BW1_DECOMP_LANGUAGE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

class LHDLL;

class GLanguage : public Base
{
public:
#if defined(BW1_NATIVE)
	LHDLL* field_0x8; /* the language plug-in, a pointer natively */
#else
	uint32_t field_0x8;
#endif

	// Override methods

	// BW1W120 005e6770 BW1M119 01516d40
	virtual ~GLanguage();

	// Constructors

	// BW1W120 005e6750 BW1M119 0113ed40
	GLanguage();

	// Non-virtual methods

	// BW1W120 005e67c0 BW1M119 0143f4a0
	void Load();
};

#endif /* BW1_DECOMP_LANGUAGE_INCLUDED_H */
