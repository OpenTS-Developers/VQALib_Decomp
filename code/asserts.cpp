/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef size_of
#define size_of(typ,id) sizeof(((typ*)0)->id)
#endif

#ifndef offsetof
#define offsetof(__typ,__id) __offsetof(__typ,__id)
#endif

#if defined(__INTELLISENSE__) || _MSC_VER > 1200
#define SIZE_MESSAGE(CUR, EXP) #CUR " size mismatch (expected " #EXP ")"
#define DATA_SIZE_ASSERT(CUR, EXP) \
	static_assert(sizeof(CUR) == (EXP), SIZE_MESSAGE(CUR, EXP))
#define MEMBER_SIZE_ASSERT(CLS, CUR, EXP) \
	static_assert(sizeof(CLS::CUR) == (EXP), SIZE_MESSAGE(CUR, EXP))
#define SIZE_ASSERT(CUR, EXP) \
	static_assert(sizeof(CUR) == (EXP), SIZE_MESSAGE(CUR, EXP))
#else
#define PASTE(a, b) a##b
#define TOKEN_PASTE(a, b) PASTE(a, b)

#if __WATCOMC__
#define typename class
#endif

template <typename T, int cur, int exp>
struct SizeAssert
{
	typedef char static_assertion[(cur == exp) ? 1 : -1];
};

struct NO_TYPE {};

#define DATA_SIZE_ASSERT(CUR, EXP) \
	SizeAssert<NO_TYPE, sizeof(CUR), EXP> \
			TOKEN_PASTE(__size_assert__, __LINE__);

#define SIZE_ASSERT(CUR, EXP) \
	SizeAssert<CUR, sizeof(CUR), EXP> \
			TOKEN_PASTE(__size_assert__, __LINE__);

#define MEMBER_SIZE_ASSERT(CLS, CUR, EXP) \
	SizeAssert<NO_TYPE, size_of(CLS, CUR), EXP> \
			TOKEN_PASTE(__size_assert__, __LINE__);

#define MEMBER_OFFSET_ASSERT(CLS, CUR, EXP) \
	SizeAssert<NO_TYPE, offsetof(CLS, CUR), EXP> \
			TOKEN_PASTE(__size_assert__, __LINE__);

#endif

#include "vqaplay.hh"
#include "vqaplay.h"
#include "vqaplayp.h"
#include "vqafile.h"
#include "iff.h"
#include "ahandle.h"

#if(VQALIB_BUILD == VQALIB_BUILD_LOLG)

#define BOOL_SIZE        0x4
#define CONFIG_SIZE      0x88
#define LOOP_INFO_SIZE   0xA
#define PAL_INFO_SIZE    0xA
#define AUDIO_SIZE       0x78
#define ADPCM_SIZE       0x3C
#define HANDLEP_SIZE     0x7BE
#define CBINFO_OFFSET    0x708
#define VQACLASS_SIZE    0x0

MEMBER_OFFSET_ASSERT(VQAHandleP, CodebookInfo, CBINFO_OFFSET);

#elif(VQALIB_BUILD == VQALIB_BUILD_LOLGDX)

#define BOOL_SIZE        0x4
#define CONFIG_SIZE      0x90
#define LOOP_INFO_SIZE   0xA
#define PAL_INFO_SIZE    0xA
#define AUDIO_SIZE       0x80
#define ADPCM_SIZE       0x3C
#define HANDLEP_SIZE     0x7F6
#define CBINFO_OFFSET    0x738
#define VQACLASS_SIZE    0x0

MEMBER_OFFSET_ASSERT(VQAHandleP, CodebookInfo, CBINFO_OFFSET);

#elif(VQALIB_BUILD == VQALIB_BUILD_BR)

#define BOOL_SIZE        0x1
#define CONFIG_SIZE      0x90
#define LOOP_INFO_SIZE   0xA
#define PAL_INFO_SIZE    0xA
#define AUDIO_SIZE       0x80
#define ADPCM_SIZE       0x3C
#define HANDLEP_SIZE     0x80A
#define VQACLASS_SIZE    0x0

#elif(VQALIB_BUILD == VQALIB_BUILD_D2K106)

#define BOOL_SIZE        0x1
#define CONFIG_SIZE      0x90
#define LOOP_INFO_SIZE   0xC
#define PAL_INFO_SIZE    0xC
#define AUDIO_SIZE       0x50
#define ADPCM_SIZE       0xC
#define HANDLEP_SIZE     0x7E0
#define VQACLASS_SIZE    0x0

#else

#define BOOL_SIZE        0x1
#define CONFIG_SIZE      0x88
#define LOOP_INFO_SIZE   0xC
#define PAL_INFO_SIZE    0xC
#define AUDIO_SIZE       0x50
#define ADPCM_SIZE       0xC
#define HANDLEP_SIZE     0x7DC
#define VQACLASS_SIZE    0x0

#endif

SIZE_ASSERT(bool, BOOL_SIZE);

MEMBER_SIZE_ASSERT(VQAHandleP, Config, CONFIG_SIZE);
MEMBER_SIZE_ASSERT(VQAHandleP, Header, 0x2A);
MEMBER_SIZE_ASSERT(VQAHandleP, Clipper, 0x8);
MEMBER_SIZE_ASSERT(VQAHandleP, Loader, 0x3C);
MEMBER_SIZE_ASSERT(VQAHandleP, Drawer, 0x53C);
MEMBER_SIZE_ASSERT(VQAHandleP, Flipper, 0x8);

MEMBER_SIZE_ASSERT(VQAHandleP, LoopCache, 0x20);
MEMBER_SIZE_ASSERT(VQAHandleP, LoopInfo, LOOP_INFO_SIZE);

MEMBER_SIZE_ASSERT(VQAHandleP, MFCInfo, 0x1C);
SIZE_ASSERT(VQAMFCInfo::HEADER, 0x10);
SIZE_ASSERT(VQAMFCInfo::DATA, 0x18);
SIZE_ASSERT(VQAMFCInfo::TABLE, 0x10);
SIZE_ASSERT(VQAMFCInfo::DATA2, 0xC);
SIZE_ASSERT(VQAMFCInfo::DATA2::DATA, 0xC);

#if(MSCI_CHUNKS)
MEMBER_SIZE_ASSERT(VQAHandleP, MSCInfo, 0x10);
SIZE_ASSERT(VQAMSCInfo::HEADER, 0x8);
SIZE_ASSERT(VQAMSCInfo::TABLE, 0x10);
SIZE_ASSERT(VQAMSCInfo::DATA2, 0xC);
SIZE_ASSERT(VQAMSCInfo::DATA2::DATA, 0xC);
#endif

MEMBER_SIZE_ASSERT(VQAHandleP, CodebookInfo, 0xC);

MEMBER_SIZE_ASSERT(VQAHandleP, PaletteInfo, PAL_INFO_SIZE);

MEMBER_SIZE_ASSERT(VQAHandleP, Audio, AUDIO_SIZE);
MEMBER_SIZE_ASSERT(VQAAudio, ADPCM_Info, ADPCM_SIZE);

SIZE_ASSERT(VQAHandleP, HANDLEP_SIZE);

#if(VQACLASS_SIZE != 0)
SIZE_ASSERT(VQAClass, VQACLASS_SIZE);
#endif
