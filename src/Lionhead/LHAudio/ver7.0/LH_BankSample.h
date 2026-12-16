#ifndef BW1_DECOMP_LH_BANK_SAMPLE_INCLUDED_H
#define BW1_DECOMP_LH_BANK_SAMPLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <windows.h> /* For MAX_PATH, WAVEFORMATEX */
#include <mmsystem.h>

#include <re_common.h> /* For bool32_t */

#include "LH_SamplePlayOptions.h" /* For LH_SAMPLE_PLAY_TYPE */

#define LH_AUDIO_LOW_WORD(value)  ((value) & 0xffff)
#define LH_AUDIO_HIGH_WORD(value) ((value) >> 16)

#define LH_BANK_SAMPLE_MARKERS_LENGTH 0x100

enum LH_SAMPLE_OVERRIDE
{
	LH_SAMPLE_OVERRIDE_PITCH = 0x1,
	LH_SAMPLE_OVERRIDE_PAN = 0x2,
	LH_SAMPLE_OVERRIDE_POS_X = 0x4,
	LH_SAMPLE_OVERRIDE_POS_Y = 0x8,
	LH_SAMPLE_OVERRIDE_POS_Z = 0x10,
	LH_SAMPLE_OVERRIDE_VOLUME = 0x20,
	LH_SAMPLE_OVERRIDE_LOOP_COUNT = 0x40,
	LH_SAMPLE_OVERRIDE_MIN_DISTANCE = 0x80,
	LH_SAMPLE_OVERRIDE_MAX_DISTANCE = 0x100,
	LH_SAMPLE_OVERRIDE_DISTANCE_SCALE = 0x200,
	LH_SAMPLE_OVERRIDE_PLAY_TYPE = 0x400,
};

struct LH_BankSample
{
	char                FileName[MAX_PATH]; /* 0x0 */
	unsigned long       SampleNumber;       /* 0x104 */
	unsigned long       WaveNumber;         /* 0x108 */
	unsigned long       Size;               /* 0x10c */
	unsigned long       Offset;             /* 0x110 */
	uint32_t            field_0x114;
	unsigned long       Group;                                  /* 0x118 */
	void*               Data;                                   /* 0x11c */
	bool32_t            Loaded;                                 /* 0x120 */
	WAVEFORMATEX        Format;                                 /* 0x124 */
	long                LoopStart;                              /* 0x138 */
	long                LoopEnd;                                /* 0x13c */
	char                Markers[LH_BANK_SAMPLE_MARKERS_LENGTH]; /* 0x140 */
	unsigned long       Priority;                               /* 0x240 */
	unsigned long       OverrideFlags;                          /* 0x244 */
	long                LoopCount;                              /* 0x248 */
	unsigned long       Pan;                                    /* 0x24c */
	float               XPos;                                   /* 0x250 */
	float               YPos;                                   /* 0x254 */
	float               ZPos;                                   /* 0x258 */
	unsigned long       Volume;                                 /* 0x25c */
	unsigned long       Pitch;                                  /* 0x260 */
	unsigned long       PitchVariance;                          /* 0x264 */
	float               MinDistance;                            /* 0x268 */
	float               MaxDistance;                            /* 0x26c */
	float               DistanceScale;                          /* 0x270 */
	LH_SAMPLE_PLAY_TYPE PlayType;                               /* 0x274 */
	bool32_t            Enabled;                                /* 0x278 */
	long                AtmosInterval;                          /* 0x27c */
};
static_assert(sizeof(LH_BankSample) == 0x280, "Data type is of wrong size");

#if defined(BW1_NATIVE)
/*
 * A sample table record as stored in the bank files: the 32-bit x86 layout of LH_BankSample (0x280 bytes). Natively
 * unsigned long and the data pointer are 64 bits wide, so records are converted field by field.
 */
struct LH_BankSampleDisk
{
	char     FileName[MAX_PATH];                    /* 0x0 */
	uint32_t SampleNumber;                          /* 0x104 */
	uint32_t WaveNumber;                            /* 0x108 */
	uint32_t Size;                                  /* 0x10c */
	uint32_t Offset;                                /* 0x110 */
	uint32_t field_0x114;                           /* 0x114 */
	uint32_t Group;                                 /* 0x118 */
	uint32_t Data;                                  /* 0x11c, a pointer at run time; never meaningful on disk */
	uint32_t Loaded;                                /* 0x120 */
	uint8_t  Format[18];                            /* 0x124, packed WAVEFORMATEX */
	uint8_t  padding_0x136[2];                      /* 0x136 */
	int32_t  LoopStart;                             /* 0x138 */
	int32_t  LoopEnd;                               /* 0x13c */
	char     Markers[LH_BANK_SAMPLE_MARKERS_LENGTH]; /* 0x140 */
	uint32_t Priority;                              /* 0x240 */
	uint32_t OverrideFlags;                         /* 0x244 */
	int32_t  LoopCount;                             /* 0x248 */
	uint32_t Pan;                                   /* 0x24c */
	float    XPos;                                  /* 0x250 */
	float    YPos;                                  /* 0x254 */
	float    ZPos;                                  /* 0x258 */
	uint32_t Volume;                                /* 0x25c */
	uint32_t Pitch;                                 /* 0x260 */
	uint32_t PitchVariance;                         /* 0x264 */
	float    MinDistance;                           /* 0x268 */
	float    MaxDistance;                           /* 0x26c */
	float    DistanceScale;                         /* 0x270 */
	uint32_t PlayType;                              /* 0x274 */
	uint32_t Enabled;                               /* 0x278 */
	int32_t  AtmosInterval;                         /* 0x27c */
};
_Static_assert(sizeof(LH_BankSampleDisk) == 0x280, "Bank sample records are 0x280 bytes on disk");
#endif

#endif /* BW1_DECOMP_LH_BANK_SAMPLE_INCLUDED_H */
