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

#ifndef VQAFILE_H
#define VQAFILE_H

#include "iff.h"

#if defined(__WATCOMC__) || defined(_MSC_VER)
#pragma pack(push,1)
#endif

typedef struct _VQAHeader {
	unsigned short Version;
	unsigned short Flags;
	unsigned short Frames;
	unsigned short ImageWidth;
	unsigned short ImageHeight;
	unsigned char  BlockWidth;
	unsigned char  BlockHeight;
	unsigned char  FPS;
	unsigned char  Groupsize;
	unsigned short Num1Colors;
	unsigned short CBentries;
	unsigned short Xpos;
	unsigned short Ypos;
	unsigned short MaxFramesize;
	unsigned short SampleRate;
	unsigned char  Channels;
	unsigned char  BitsPerSample;
	unsigned short AltSampleRate;
	unsigned char  AltChannels;
	unsigned char  AltBitsPerSample;
	unsigned char  ColorMode;
	unsigned char  Pad;

	unsigned long  MaxCBSize;

	unsigned long  AudioPreload;
} VQAHeader;

#define VQAHD_VER1 1
#define VQAHD_VER2 2
#define VQAHD_VER3 3

#define VQAHDB_AUDIO    0
#define VQAHDB_ALTAUDIO 1
#define VQAHDB_TRANS    2
#define VQAHDB_SNDJUMP  3
#define VQAHDB_4        4
#define VQAHDF_AUDIO    (1<<VQAHDB_AUDIO)
#define VQAHDF_ALTAUDIO (1<<VQAHDB_ALTAUDIO)
#define VQAHDF_TRANS    (1<<VQAHDB_TRANS)
#define VQAHDF_SNDJUMP  (1<<VQAHDB_SNDJUMP)
#define VQAHDF_4        (1<<VQAHDB_4)

#define VQAFINB_KEY  31
#define VQAFINB_PAL  30
#define VQAFINB_SYNC 29
#define VQAFINF_KEY  (1L<<VQAFINB_KEY)
#define VQAFINF_PAL  (1L<<VQAFINB_PAL)
#define VQAFINF_SYNC (1L<<VQAFINB_SYNC)

#define VQAFINF_OFFSET 0x0FFFFFFFL
#define VQAFINF_FLAGS  0xF0000000L
#define VQAFRAME_OFFSET(a) (((a & VQAFINF_OFFSET)<<1))

#define VPC_ONE_SINGLE    0xF000
#define VPC_ONE_SEMITRANS 0xE000
#define VPC_SHORT_DUMP    0xD000
#define VPC_LONG_DUMP     0xC000
#define VPC_SHORT_RUN     0xB000
#define VPC_LONG_RUN      0xA000

#define LRC_SEMITRANS 0xC000
#define LRC_SINGLE    0x8000

#define MIN_SHORT_RUN_LENGTH  2
#define MAX_SHORT_RUN_LENGTH  15
#define MIN_LONG_RUN_LENGTH   2
#define MAX_LONG_RUN_LENGTH   4095
#define MIN_SHORT_DUMP_LENGTH 3
#define MAX_SHORT_DUMP_LENGTH 15
#define MIN_LONG_DUMP_LENGTH  2
#define MAX_LONG_DUMP_LENGTH  4095

#define WORD_HI_BIT 0x8000

#define ID_WVQA MAKE_ID('W','V','Q','A')
#define ID_VQHD MAKE_ID('V','Q','H','D')
#define ID_NAME MAKE_ID('N','A','M','E')
#define ID_FINF MAKE_ID('F','I','N','F')
#define ID_VQFR MAKE_ID('V','Q','F','R')
#define ID_VQFK MAKE_ID('V','Q','F','K')
#define ID_VQFL MAKE_ID('V','Q','F','L')
#define ID_CBF0 MAKE_ID('C','B','F','0')
#define ID_CBFZ MAKE_ID('C','B','F','Z')
#define ID_CBP0 MAKE_ID('C','B','P','0')
#define ID_CBPZ MAKE_ID('C','B','P','Z')
#define ID_VPT0 MAKE_ID('V','P','T','0')
#define ID_VPTZ MAKE_ID('V','P','T','Z')
#define ID_VPTK MAKE_ID('V','P','T','K')
#define ID_VPTD MAKE_ID('V','P','T','D')
#define ID_VPTR MAKE_ID('V','P','T','R')
#define ID_VPRZ MAKE_ID('V','P','R','Z')
#define ID_CPL0 MAKE_ID('C','P','L','0')
#define ID_CPLZ MAKE_ID('C','P','L','Z')
#define ID_SND0 MAKE_ID('S','N','D','0')
#define ID_SND1 MAKE_ID('S','N','D','1')
#define ID_SND2 MAKE_ID('S','N','D','2')
#define ID_SNDZ MAKE_ID('S','N','D','Z')

#define ID_SNA0 MAKE_ID('S','N','A','0')
#define ID_SNA1 MAKE_ID('S','N','A','1')
#define ID_SNA2 MAKE_ID('S','N','A','2')
#define ID_SNAZ MAKE_ID('S','N','A','Z')
#define ID_SN2J MAKE_ID('S','N','2','J')

#define ID_CAP0 MAKE_ID('C','A','P','0')
#define ID_EVA0 MAKE_ID('E','V','A','0')

#define ID_CINF MAKE_ID('C','I','N','F')
#define ID_CINH MAKE_ID('C','I','N','H')
#define ID_CIND MAKE_ID('C','I','N','D')
#define ID_PINF MAKE_ID('P','I','N','F')
#define ID_PINH MAKE_ID('P','I','N','H')
#define ID_PIND MAKE_ID('P','I','N','D')
#define ID_LINF MAKE_ID('L','I','N','F')
#define ID_LINH MAKE_ID('L','I','N','H')
#define ID_LIND MAKE_ID('L','I','N','D')

#define ID_CLIP MAKE_ID('C','L','I','P')

#define ID_MSCI MAKE_ID('M','S','C','I')
#define ID_MSCH MAKE_ID('M','S','C','H')
#define ID_MSCT MAKE_ID('M','S','C','T')
#define ID_MFCI MAKE_ID('M','F','C','I')
#define ID_MFCH MAKE_ID('M','F','C','H')
#define ID_MFCD MAKE_ID('M','F','C','D')
#define ID_MFCT MAKE_ID('M','F','C','T')

#define ID_VPKZ MAKE_ID('V','P','K','Z')
#define ID_VPDZ MAKE_ID('V','P','D','Z')

#if defined(__WATCOMC__) || defined(_MSC_VER)
#pragma pack(pop)
#endif

#endif
