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

#ifndef VQAUNVQ_H
#define VQAUNVQ_H

void __cdecl UnVQ2_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ1_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ1_C4_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C4_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C0_4x4_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C0_4x4_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C0_4x4_TRANS_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C0_4x2_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ2_C0_4x2_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

#ifdef __cplusplus
extern "C" {
#endif
void __cdecl UnVQ_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ_4x4_HALF(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ_4x2_HALF(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ1_C1_4x4(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ1_C1_4x2(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ_4x8(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

void __cdecl UnVQ_8x4(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

#ifdef __cplusplus
}
#endif

#endif
