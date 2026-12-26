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

#ifndef VQAPLAY_H
#define VQAPLAY_H

#include "vqaplay.hh"

#if __WATCOMC__
#ifndef __BORLANDC__
#ifndef TRUE_FALSE_DEFINED
#define TRUE_FALSE_DEFINED
enum {false=0,true=1};
typedef int bool;
#endif
#endif
#endif

class VQAClass;

#ifdef __WATCOMC__
#define VQASTANDALONE 0
#define VQAVOC_ON     0
#define	VQAMONO_ON    0
#define VQADIRECT_SOUND 0
#define VQAAUDIO_ON   1
#define VQAVIDEO_ON   0
#define VQAMCGA_ON    0
#define VQAXMODE_ON   0
#define VQAVESA_ON    0
#define	VQABLOCK_2X2  0
#define	VQABLOCK_2X3  0
#define	VQABLOCK_4X2  0
#define	VQABLOCK_4X4  0
#define VQAWOOFER_ON  0
#else
#define VQASTANDALONE 0
#define VQAVOC_ON     0
#define	VQAMONO_ON    0
#define VQADIRECT_SOUND 0
#define VQAAUDIO_ON   1
#define VQAVIDEO_ON   0
#define VQAMCGA_ON    0
#define VQAXMODE_ON   0
#define VQAVESA_ON    0
#define	VQABLOCK_2X2  0
#define	VQABLOCK_2X3  0
#define	VQABLOCK_4X2  0
#define	VQABLOCK_4X4  0
#define VQAWOOFER_ON  0
#endif

/// #DECOMP TEMP
#if(VQALIB_BUILD == VQALIB_BUILD_LOLG)
#undef VQAMONO_ON
#define VQAMONO_ON 1
#endif

#define VQAMODE_RUN   0
#define VQAMODE_WALK  1
#define VQAMODE_PAUSE 2
#define VQAMODE_STOP  3

#define VQAPLAYB_STEP    0
#define VQAPLAYB_REPAINT 1
#define VQAPLAYF_STEP    (1<<VQAPLAYB_STEP)
#define VQAPLAYF_REPAINT (1<<VQAPLAYB_REPAINT)

#define VQA_TMETHOD_DEFAULT -1
#define	VQA_TMETHOD_DOS      1
#define	VQA_TMETHOD_INT      2
#define	VQA_TMETHOD_AUDIO    3

#define	VQA_TIMETICKS 60

#define VQALOOP_NORMAL 0
#define VQALOOP_JUMP   1
#define VQALOOP_2      2
#define VQALOOP_3      3

#define INFINITE_LOOP -1

#define VQAERR_OK        0
#define VQAERR_NONE     -1
#define	VQAERR_EOF      -2
#define VQAERR_OPEN     -3
#define	VQAERR_READ     -4
#define VQAERR_WRITE    -5
#define VQAERR_SEEK     -6
#define VQAERR_NOTVQA   -7
#define VQAERR_NOMEM    -8
#define	VQAERR_NOBUFFER -9
#define	VQAERR_NOT_TIME -10
#define	VQAERR_SLEEPING -11
#define VQAERR_VIDEO    -12
#define VQAERR_AUDIO    -13
#define VQAERR_PAUSED   -14
#define VQAERR_NOTIMER  -15
#define VQAERR_NORATE   -16
#define VQAERR_NOCONFIG -17
#define VQAERR_NOAUDSIZ -18
#define VQAERR_AUDSYNC  -19
#define VQAERR_BADBLOCK -20
#define VQAERR_NOAHANDL -21
#define VQAERR_SKIPDRAW -22
#define VQAERR_SETLOOP  -23
#define VQAERR_SETBUFFR -24
#define VQAERR_FORCEDRW -25

#define VQAEVENT_PALETTE  2
#define VQAEVENT_CODEBOOK 3
#define VQAEVENT_LOOPED   4
#define VQAEVENT_LOOPJUMP 5
#define VQAEVENT_LOCK     6
#define VQAEVENT_UNLOCK   7

typedef struct _VQAHandle VQAHandle;

typedef void (__cdecl *UNVQ_FUNC)(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

typedef long (__cdecl *VQA_H_FUNC)(VQAHandle *vqa, long action, void *buffer, long nbytes);

typedef long (__cdecl *VQA_DC_FUNC)(VQAHandle *vqa, long framenum);

typedef unsigned long (__cdecl *VQA_TC_FUNC)(VQAHandle *vqa);

typedef unsigned long (__cdecl *VQA_UC_FUNC)(VQAHandle *vqa);

typedef struct _VQAConfig {
	VQA_H_FUNC    StreamHandler;
	VQA_H_FUNC    MemoryHandler;
	VQA_H_FUNC    EventHandler;
	VQA_DC_FUNC   DrawerCallback;
	VQA_TC_FUNC   TimerCallback;
#if(CONFIG_PLAY_CALLBACK)
	VQA_UC_FUNC   PlayCallback;
#endif
	VQA_H_FUNC    AudioHandler;
#if(CONFIG_VBIBIT)
	long          VBIBit;
#endif
	unsigned char *ImageBuf;
	long          ImageWidth;
	long          ImageHeight;
	long          X1;
	long          Y1;
	long          FrameRate;
	long          DrawRate;
	long          RefreshRate;

#if(PAD_CONFIG_STRUCT2)
	int           field_3C;
#endif
	long          DrawFlags;
	long          OptionFlags;
	long          NumFrameBufs;
	long          NumCBBufs;
	char          *VocFile;
	unsigned char *AudioBuf;
	long          AudioBufSize;
	long          HMIBufSize;
	long          AudioRate;
	long          Volume;
	int           field_68;
	VQAClass      *Owner;
	int           InitialLoopID;
	int           InitialLoopIterations;
	int           StreamFileHandle;
	int           field_7C;
	int           field_80;
	unsigned long LatencyAdjustment;
#if(PAD_CONFIG_STRUCT)
	int           UNKNOWN1;
#endif
} VQAConfig;

#define	VQACFGB_BUFFER   0
#define	VQACFGB_NODRAW   1
#define VQACFGB_NOSKIP   2
#define VQACFGB_OFFSET   3
#define	VQACFGB_VRAMCB   3
#define VQACFGB_ORIGIN   4
#define VQACFGB_HALFSIZE 6
#define	VQACFGB_SCALEX2  6
#define VQACFGB_NOTRANS  7
#define VQACFGB_WOOFER   7
#define	VQACFGF_BUFFER   (1<<VQACFGB_BUFFER)
#define	VQACFGF_NODRAW   (1<<VQACFGB_NODRAW)
#define	VQACFGF_NOSKIP   (1<<VQACFGB_NOSKIP)
#define	VQACFGF_OFFSET   (1<<VQACFGB_OFFSET)
#define	VQACFGF_ORIGIN   (3<<VQACFGB_ORIGIN)
#define	VQACFGF_HALFSIZE (1<<VQACFGB_HALFSIZE)
#define	VQACFGF_NOTRANS  (1<<VQACFGB_NOTRANS)
#define	VQACFGF_TOPLEFT  (0<<VQACFGB_ORIGIN)
#define	VQACFGF_TOPRIGHT (1<<VQACFGB_ORIGIN)
#define	VQACFGF_BOTRIGHT (2<<VQACFGB_ORIGIN)
#define	VQACFGF_BOTLEFT  (3<<VQACFGB_ORIGIN)

#define	VQAOPTB_AUDIO     0
#define	VQAOPTB_STEP      1
#define	VQAOPTB_MONO      2
#define VQAOPTB_PALOFF    3
#define	VQAOPTB_SLOWPAL   4
#define VQAOPTB_HMIINIT   5
#define VQAOPTB_LOOPS     5
#define VQAOPTB_ALTAUDIO  6
#define VQAOPTB_CAPTIONS  7
#define VQAOPTB_EVA       8
#define VQAOPTB_LOOPCACHE 8
#define VQAOPTB_WAITFILL  9
#define	VQAOPTF_AUDIO     (1<<VQAOPTB_AUDIO)
#define VQAOPTF_STEP      (1<<VQAOPTB_STEP)
#define VQAOPTF_MONO      (1<<VQAOPTB_MONO)
#define VQAOPTF_PALOFF    (1<<VQAOPTB_PALOFF)
#define VQAOPTF_SLOWPAL   (1<<VQAOPTB_SLOWPAL)
#define VQAOPTF_LOOPS     (1<<VQAOPTB_LOOPS)
#define	VQAOPTF_ALTAUDIO  (1<<VQAOPTB_ALTAUDIO)
#define VQAOPTF_LOOPCACHE (1<<VQAOPTB_LOOPCACHE)
#define VQAOPTF_WAITFILL  (1<<VQAOPTB_WAITFILL)

typedef struct _VQAHandle {
	unsigned long VQAio;
} VQAHandle;

#define VQACMD_INIT     1
#define VQACMD_CLEANUP  2
#define VQACMD_OPEN     3
#define VQACMD_CLOSE    4
#define VQACMD_READ     5
#define VQACMD_WRITE    6
#define VQACMD_SEEK     7
#define VQACMD_SEEKPEEK 8
#define VQACMD_SIZE     9

#define VQAMEM_1         1
#define VQAMEM_ALLOC     2
#define VQAMEM_FREE      3
#define VQAMEM_LOCK      4
#define VQAMEM_UNLOCK    5
#define VQAMEM_QUERYSIZE 6

#define VQAAUDIO_INIT  1
#define VQAAUDIO_OPEN  2
#define VQAAUDIO_CLOSE 3
#define VQAAUDIO_START 4
#define VQAAUDIO_LOAD  5
#define VQAAUDIO_PAUSE 6
#define VQAAUDIO_STOP  7
/// #TODO Serviced by Stream_Audio_Handler (case 8 -> Play_Audio_Handler) but
/// nothing in VQALib ever sends it, so either it is legacy or we are missing a
/// call site. Resume_Audio_Handler has no action at all.
#define VQAAUDIO_PLAY  8

void VQA_INIConfig(VQAConfig *config);
void VQA_DefaultConfig(VQAConfig *config);

void VQA_Reset(VQAHandle *vqa);

long VQA_Open(char const *filename, VQAConfig *config, VQAHandle **handle);
void VQA_Free(VQAHandle *vqa);
void VQA_Close(VQAHandle *vqa);
long VQA_Play(VQAHandle *vqa, long mode, int flags);
long VQA_SeekFrame(VQAHandle *vqa, long framenum, long fromwhere);
long VQA_SetStop(VQAHandle *vqa, long stop);
long VQA_SetLoop(VQAHandle *vqa, int id, int iterations, int mode);
long VQA_SetLoop_Internal(VQAHandle *vqa, int start, int end, int iterations, int mode);

long VQA_SetUnVQ(VQAHandle *vqa, UNVQ_FUNC unvq1, UNVQ_FUNC unvq2);

long VQA_Set_DrawBuffer(VQAHandle *vqa, unsigned char *buffer, unsigned long width,
		unsigned long height, long xpos, long ypos);
long VQA_ResetLastFrameNum(VQAHandle *vqa);

long VQA_GetBlockInfo(VQAHandle *vqa, long &blockw, long &blockh, long &clrmode);

#endif
