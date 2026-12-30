/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#ifndef VQACMP_H
#define VQACMP_H

#pragma once

#include "vqaplay.hh"

#if defined(__WATCOMC__) || defined(_MSC_VER)
#pragma pack(push,1)
#endif

struct _VQA_SOS_COMPRESS_INFO {
#if(ADPCM_STEREO)
	long          dwPredicted;
	short         wIndex;
	long          dwPredicted2;
	short         wIndex2;
#else
	char          *lpSource;
	char          *lpDest;
	unsigned long dwCompSize;
	unsigned long dwUnCompSize;
	unsigned long dwSampleIndex;
	long          dwPredicted;
	long          dwDifference;
	short         wCodeBuf;
	short         wCode;
	short         wStep;
	short         wIndex;

	unsigned long dwSampleIndex2;
	long          dwPredicted2;
	long          dwDifference2;
	short         wCodeBuf2;
	short         wCode2;
	short         wStep2;
	short         wIndex2;
	short         wBitSize;
	short         wChannels;
#endif
};

typedef _VQA_SOS_COMPRESS_INFO VQASOS;

extern "C" {
unsigned long __cdecl VQA_LCW_Uncompress(char const *source, char *dest,
		unsigned long length);
}

extern "C" {
long __cdecl AudioUnzap(void *source, void *dest, long);
}

extern "C" {
#if(SOS_LIBRARY_NAMES)
#define VQA_sosCODECInitStream sosCODECInitStream
#define VQA_sosCODECDecompressData sosCODECDecompressData
#define sosCODECInitStream_VQASNJ sosSetIndexAndPredicted
void __cdecl sosCODECInitStream_VQASNJ(_VQA_SOS_COMPRESS_INFO *, unsigned int idx, unsigned int pred);
#else
void __cdecl sosCODECInitStream_VQASNJ(_VQA_SOS_COMPRESS_INFO *, unsigned short idx, unsigned int pred);
#endif
void __cdecl VQA_sosCODECInitStream(_VQA_SOS_COMPRESS_INFO *);
#if(ADPCM_STEREO)
void __cdecl VQA_sosCODECDecompressData(void *src, void *dst, unsigned short wBitSize,
		unsigned short wChannels, unsigned long dwUnCompSize, _VQA_SOS_COMPRESS_INFO *sosinfo);
#else
unsigned long __cdecl VQA_sosCODECDecompressData(_VQA_SOS_COMPRESS_INFO *, unsigned long);
#endif
}

#if defined(__WATCOMC__) || defined(_MSC_VER)
#pragma pack(pop)
#endif

#endif
