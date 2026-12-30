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

#ifndef VQAPLAYP_H
#define VQAPLAYP_H

#include "vqaplay.hh"
#include "vqafile.h"
#include "vqaplay.h"
#include "cmp.h"

#define NULL 0

#if(OLDER_TYPES)
typedef int VQABool;
#else
typedef bool VQABool;
#endif

#if(VQALIB_BUILD < VQALIB_BUILD_D2K103)
#define VQA_VERSION "4.2"
#else
#define VQA_VERSION "5.0"
#endif

// The date in the version tag of each release. VQA_ID_DATE is the one of task.cpp, where that was compiled at another time.
#if(VQALIB_BUILD == VQALIB_BUILD_LOLG)
#define VQA_DATE    "Jun 24 1997 14:39:58"
#elif(VQALIB_BUILD == VQALIB_BUILD_LOLGDX)
#define VQA_DATE    "Sep 05 1997 13:14:31"
#elif(VQALIB_BUILD == VQALIB_BUILD_BR)
#define VQA_DATE    "Oct 31 1997 14:56:40"
#elif DUNE_PATCH == 106
#define VQA_DATE    "Nov 17 1998 10:45:08"
#elif TS_PATCH == 108
#define VQA_DATE    "Jul 19 1999 11:27:50"
#elif TS_PATCH == 113
#define VQA_DATE    "Sep  1 1999 12:31:37"
#define VQA_ID_DATE "Sep  1 1999 12:31:36"
#elif TS_PATCH == 115
#define VQA_DATE    "Nov 30 1999 12:19:26"
#define VQA_ID_DATE "Nov 30 1999 12:19:25"
#elif TS_PATCH == 117
#define VQA_DATE    "Oct 27 1999 01:33:06"
#define VQA_ID_DATE "Oct 27 1999 11:45:24"
#elif TS_PATCH == 200
#define VQA_DATE    "Jan 24 2000 18:38:27"
#elif TS_PATCH == 202
#define VQA_DATE    "Feb 22 2000 10:42:48"
#define VQA_ID_DATE "Feb 22 2000 10:42:47"
#elif TS_PATCH == 203
#define VQA_DATE    "Nov 12 1999 13:58:22"
#elif RA2_PATCH == 1000
#define VQA_DATE    "Sep 29 2000 16:56:29"
#define VQA_ID_DATE "Sep 29 2000 16:56:25"
#elif RA2_PATCH == 1005
#define VQA_DATE    "Jun  1 2001 18:48:47"
#define VQA_ID_DATE "Jun  1 2001 18:48:46"
#elif RA2_PATCH == 1006
#define VQA_DATE    "Jun  6 2001 16:25:28"
#elif YR_PATCH == 1000
#define VQA_DATE    "Aug 22 2001 19:11:41"
#elif YR_PATCH == 1001
#define VQA_DATE    "Oct 30 2001 17:30:47"
#endif

#ifndef VQA_DATE
#define VQA_DATE    __DATE__ " " __TIME__
#endif

#define VQA_IDSTRING "VQA playback " VQA_VERSION " (" VQA_DATE ")"
#define VQA_REQUIRES "Support library " VQA_VERSION " or better."

extern char VerTag[];
extern char ReqTag[];

#define BLOCK_DIM(a,b) (((a&0xFF)<<8)|(b&0xFF))
#define BLOCK_2X2 BLOCK_DIM(2,2)
#define BLOCK_2X3 BLOCK_DIM(2,3)
#define BLOCK_4X2 BLOCK_DIM(4,2)
#define BLOCK_4X4 BLOCK_DIM(4,4)

#define	VQA_MAX_CBBUFS    10
#define	VQA_MAX_FRAMEBUFS 30

#define	VQA_MASK_POINTER 0x8000

typedef struct _ChunkHeader {
	unsigned long id;
	unsigned long size;
} ChunkHeader;

typedef struct _ZAPHeader {
	unsigned short UnCompSize;
	unsigned short CompSize;
} ZAPHeader;

#pragma pack(push,1)

typedef struct _VQAClipper {
	unsigned long Width;
	unsigned long Height;
} VQAClipper;

typedef struct _VQALoopHeader {
	unsigned short Count;
	unsigned long  Flags;
} VQALoopHeader;

typedef struct _VQAPaletteHeader {
	unsigned short Count;
	unsigned long  Flags;
} VQAPaletteHeader;

typedef struct _VQACodebookData {
	unsigned short Frame;
	int            Size;
} VQACodebookData;

#pragma pack(pop)

typedef struct _VQACBNode {
	unsigned char     *Buffer;
	struct _VQACBNode *Next;
#if(LOOP_CODEBOOK)
	struct _VQACBNode *Prev;
#endif
	unsigned long     Flags;
	unsigned long     CBOffset;
	int               CodebookSize;
} VQACBNode;

#define	VQACBB_DOWNLOADED 0
#define VQACBB_CBCOMP     1
#define VQACBB_ALTPTR     2
#define VQACBB_CBFULL     3
#define	VQACBF_DOWNLOADED (1<<VQACBB_DOWNLOADED)
#define	VQACBF_CBCOMP     (1<<VQACBB_CBCOMP)
#define	VQACBF_ALTPTR     (1<<VQACBB_ALTPTR)
#define	VQACBF_CBFULL     (1<<VQACBB_CBFULL)

typedef struct _VQAFrameNode {
	unsigned char        *Pointers;
	VQACBNode            *Codebook;
	unsigned char        *Palette;
	struct _VQAFrameNode *Next;
	struct _VQAFrameNode *Prev;
	unsigned long        Flags;
	unsigned long        PrevFlags;
	long                 FrameNum;
	long                 PtrOffset;
	long                 PalOffset;
	long                 PaletteSize;
} VQAFrameNode;

#define	VQAFRMB_LOADED  0
#define	VQAFRMB_KEY     1
#define	VQAFRMB_PALETTE 2
#define VQAFRMB_PALCOMP 3
#define VQAFRMB_PTRCOMP 4
#define VQAFRMB_RSDCOMP 5
#define VQAFRMB_ALTPTR  6
#define VQAFRMB_HOLD    7
#define VQAFRMB_LOOPED  8
#define VQAFRMB_LOOPJMP 9
#define VQAFRMB_CHUNKS  10
#define VQAFRMB_11      11
#define	VQAFRMF_LOADED  (1<<VQAFRMB_LOADED)
#define	VQAFRMF_KEY     (1<<VQAFRMB_KEY)
#define	VQAFRMF_PALETTE (1<<VQAFRMB_PALETTE)
#define	VQAFRMF_PALCOMP (1<<VQAFRMB_PALCOMP)
#define	VQAFRMF_PTRCOMP (1<<VQAFRMB_PTRCOMP)
#define VQAFRMF_RSDCOMP (1<<VQAFRMB_RSDCOMP)
#define VQAFRMF_ALTPTR  (1<<VQAFRMB_ALTPTR)
#define VQAFRMF_HOLD    (1<<VQAFRMB_HOLD)
#define VQAFRMF_LOOPED  (1<<VQAFRMB_LOOPED)
#define VQAFRMF_LOOPJMP (1<<VQAFRMB_LOOPJMP)
#define VQAFRMF_CHUNKS  (1<<VQAFRMB_CHUNKS)
#define VQAFRMF_11      (1<<VQAFRMB_11)

typedef struct _VQALoader {
	VQACBNode    *CurCB;
	VQACBNode    *FullCB;
	VQACBNode    *PrevCB;
	VQAFrameNode *CurFrame;
	long         NumPartialCB;
	long         PartialCBSize;
	int          CBSize;
	long         CurFrameNum;
	long         LastFrameNum;
	long         WaitsOnDrawer;
	long         WaitsOnAudio;
	long         FrameSize;
	long         MaxFrameSize;
	ChunkHeader  CurChunkHdr;
} VQALoader;

typedef struct _VQADrawer {
	VQAFrameNode  *CurFrame;
	unsigned long Flags;
	unsigned char *ImageBuf;
	long          ImageWidth;
	long          ImageHeight;
	long          X1,Y1;
	long          ScreenOffset;
	long          CurPalSize;
	unsigned char Palette_24[768];
	unsigned char Palette_15[512];
	long          BlocksPerRow;
	long          NumRows;
	long          NumBlocks;
	long          LastFrameNum;
	long          DesiredFrame;
	long          WaitsOnLoader;
} VQADrawer;

#define	VQADRWB_SETPAL    0
#define VQADRWB_STEP      1
#define VQADRWB_REPAINT   2
#define VQADRWB_HOLD      3
#define VQADRWB_FORCEDRAW 4
#define	VQADRWF_SETPAL    (1<<VQADRWB_SETPAL)
#define VQADRWF_STEP      (1<<VQADRWB_STEP)
#define VQADRWF_REPAINT   (1<<VQADRWB_REPAINT)
#define VQADRWF_HOLD      (1<<VQADRWB_HOLD)
#define VQADRWF_FORCEDRAW (1<<VQADRWB_FORCEDRAW)

typedef struct _VQAFlipper {
	VQAFrameNode *CurFrame;
	long         LastFrameNum;
} VQAFlipper;

typedef struct _VQAAudio {
	unsigned char *Buffer;
	unsigned long AudBufPos;
#if(OLDER_TYPES)
	short         *IsLoaded;
#else
	bool          *IsLoaded;
#endif
	short         *BlockRepeats;
	unsigned long NumAudBlocks;
	unsigned long NextBlock;
	unsigned long CurBlock;
	unsigned char *TempBuf;
#if(AUDIO_PRELOAD_EXACT)
	unsigned long BufferOffset;
#endif
	unsigned long TempBufLen;
	unsigned long TempBufSize;
#if(WAITFILL_AUDIO)
	void          *HMIBuffer;
#endif
	unsigned long Flags;
	unsigned long PlayPosition;
	unsigned long BufferPosition;
	int           field_3C;
	unsigned long BytesPerSec;
	VQASOS        ADPCM_Info;
} VQAAudio;

#define VQAAUDB_DIGIINIT    0
#define VQAAUDB_TIMERINIT   2
#define VQAAUDB_HMITIMER    4
#define VQAAUDB_ISPLAYING   6
#define VQAAUDB_ISREPEATING 7
#define VQAAUDB_ISENDOFFILE 8
#define VQAAUDB_ISDONE      9
#define VQAAUDB_ISSTARVED   10
#define VQAAUDB_MEMLOCKED   30
#define VQAAUDB_MODLOCKED   31
#define VQAAUDF_ISPLAYING   (1<<VQAAUDB_ISPLAYING)
#define VQAAUDF_ISREPEATING (1<<VQAAUDB_ISREPEATING)
#define VQAAUDF_ISENDOFFILE (1<<VQAAUDB_ISENDOFFILE)
#define VQAAUDF_ISDONE      (1<<VQAAUDB_ISDONE)
#define VQAAUDF_ISSTARVED   (1<<VQAAUDB_ISSTARVED)
#define VQAAUDF_MEMLOCKED   (1<<VQAAUDB_MEMLOCKED)
#define VQAAUDF_MODLOCKED   (1<<VQAAUDB_MODLOCKED)

#define VQADATB_LSLEEP     0
#define VQADATB_DDONE      1
#define VQADATB_LDONE      2
#define VQADATB_PRIMED     3
#define VQADATB_BUFCONFIG  4
#define VQADATB_ALTIMG     5
#define VQADATB_PAUSED     6
#define VQADATB_LOOPED     7
#define VQADATB_LOOPJMP    8
#define VQADATB_AUDIOSYNC  9
#define VQADATB_REFILLED   10
#define VQADATB_FRAMESTALL 11
#define VQADATF_LSLEEP     (1<<VQADATB_LSLEEP)
#define VQADATF_DDONE      (1<<VQADATB_DDONE)
#define VQADATF_LDONE      (1<<VQADATB_LDONE)
#define VQADATF_PRIMED     (1<<VQADATB_PRIMED)
#define VQADATF_BUFCONFIG  (1<<VQADATB_BUFCONFIG)
#define VQADATF_ALTIMG     (1<<VQADATB_ALTIMG)
#define VQADATF_PAUSED     (1<<VQADATB_PAUSED)
#define VQADATF_LOOPED     (1<<VQADATB_LOOPED)
#define VQADATF_LOOPJMP    (1<<VQADATB_LOOPJMP)
#define VQADATF_AUDIOSYNC  (1<<VQADATB_AUDIOSYNC)
#define VQADATF_REFILLED   (1<<VQADATB_REFILLED)
#define VQADATF_FRAMESTALL (1<<VQADATB_FRAMESTALL)

#define VQAABUFB_ALTCB   0
#define VQAABUFB_ALTPTR  1
#define VQAABUFB_ALTLOOP 2
#define VQAABUFF_ALTCB   (1<<VQAABUFB_ALTCB)
#define VQAABUFF_ALTPTR  (1<<VQAABUFB_ALTPTR)
#define VQAABUFF_ALTLOOP (1<<VQAABUFB_ALTLOOP)

typedef long (*VQAD_FUNC)(VQAHandle *vqa);
typedef long (*VQAP_FUNC)(VQAHandle *vqa);

#if(PACK_HANDLE)
#pragma pack(push,1)
#endif
struct VQALoopInfo {
	typedef VQALoopHeader HEADER;
	HEADER Header;

	struct DATA {
		unsigned short StartFrame;
		unsigned short EndFrame;
	};
	DATA *Data;
};

#define VQALOOPB_DATAVALID 0
#define VQALOOPB_2         1
#define VQALOOPF_DATAVALID (1<<VQALOOPB_DATAVALID)
#define VQALOOPF_2         (1<<VQALOOPB_2)

struct VQAPaletteInfo {
	typedef VQAPaletteHeader HEADER;
	HEADER Header;

	struct DATA {
		unsigned short Frame;
	};
	DATA *Data;
};

struct VQACodebookInfo {
	struct HEADER {
		unsigned short Count;
		unsigned short Groupsize;
		unsigned short Flags;
		unsigned short Pad;
	};
	HEADER Header;

	typedef VQACodebookData DATA;
	DATA *Data;
};

struct VQAMFCInfo {
	struct HEADER {
		unsigned long StaticCount;
		unsigned long Count;
		int           field_8;
		int           field_C;
	};
	HEADER Header;

	struct DATA {
		int           KeyFrame;
		unsigned long ChunkID;
		char          Pad[0x10];
	};
	DATA *StaticData;

	struct TABLE {
		unsigned long ChunkID;
		int           Interval;
		int           Size;
		int           field_C;
	};
	TABLE *Table;

	struct DATA2 {
		unsigned long Count;
		int           WriteIndex;
		struct DATA {
			unsigned char *Buffer;
			unsigned long Size;
			long          Frame;
		};
		DATA *Data;
	};
	DATA2 *Data2;
};

#if(MSCI_CHUNKS)
struct VQAMSCInfo {
	struct HEADER {
		unsigned long Count;
		int           field_4;
	};
	HEADER Header;

	struct TABLE {
		unsigned long ChunkID;
		int           Size;
		int           field_8;
		int           field_C;
	};
	TABLE *Table;

	struct DATA2 {
		unsigned long Count;
		int           WriteIndex;
		struct DATA {
			unsigned char *Buffer;
			unsigned long Size;
			long          Frame;
		};
		DATA *Data;
	};
	DATA2 *Data2;
};
#endif

struct VQALoopCache {
	unsigned char *Ptr;
	int           Size;
	unsigned char *Buffer;
	int           Bytes;
	int           Offset;
	int           Min;
	int           Max;
	int           ID;
};

typedef struct _VQAHandleP {
#if(STORE_HEADER_VERSION)
	unsigned short  Version;
#endif
	unsigned short  ImageWidth;
	unsigned short  ImageHeight;
	unsigned char   *ImageBuf;
	unsigned short  ColorMode;
	unsigned short  FrameRate;
	long            NumFrames;
	long            LoadedFrames;
	long            DrawnFrames;
	int             SkippedFrames;
	long            StartTime;
	long            EndTime;
#if(CONFIG_PLAY_CALLBACK)
	int             LastCallbackCount;
	int             MaxCallbackDelta;
#endif
	long            MemUsed;
	int             AudioHandleIndex;
	int             RepeatedBuffers;
	unsigned short  SampleRate;
	unsigned char   Channels;
	unsigned char   BitsPerSample;
	VQAConfig       Config;
#if(STORE_FILENAME)
	char            Filename[32];
#endif
	VQAHeader       Header;
	VQAClipper      Clipper;
	int             StopFrame;
	int             LoopID;
	int             LoopIterations;
	int             LoopStartFrame0;
	int             LoopEndFrameMode2;
	int             LoopEndFrameJump;
#if(LOOP_JUMP_DELAYED)
	int             LoopIterationsJump;
#endif
	int             LoopEndFrameNormal;
	int             LoopStartFrame1;
	int             LoopEndFrame2;
	int             LoopStartFrame2;
	int             TickOffset;
	int             field_14C;
	unsigned long   Flags;
	unsigned long   AltBufferFlags;
	unsigned char   *AltImageBuf;
	int             AltImageWidth;
	int             AltImageHeight;
	VQALoader       Loader;
	VQADrawer       Drawer;
	VQAFlipper      Flipper;
	VQAFrameNode    *FrameData;
	unsigned char   *AltPtrBuffer;
	VQACBNode       *CBData;
	unsigned char   *AltCBBuffer;
	VQALoopCache    LoopCache;
	VQALoopInfo     LoopInfo;
	VQAMFCInfo      MFCInfo;
#if(MSCI_CHUNKS)
	VQAMSCInfo      MSCInfo;
#endif
	VQACodebookInfo CodebookInfo;
	VQAPaletteInfo  PaletteInfo;
	long            *Foff;
	long            Max_CB_Size;
	long            Max_Ptr_Size;
	long            Max_Pal_Size;
	int             CBBufferSize;
	int             PtrBufferSize;
	VQAD_FUNC       Draw_Frame;
	VQAP_FUNC       Page_Flip;
	UNVQ_FUNC       UnVQ1;
	UNVQ_FUNC       UnVQ2;
	#if(VQAAUDIO_ON)
	VQAAudio        Audio;
	#endif
} VQAHandleP;
#if(PACK_HANDLE)
#pragma pack(pop)
#endif

#define VQALOADB_NOPAL 0
#define VQALOADB_NOSND 1
#define VQALOADB_NOPTR 2
#define VQALOADB_NOPCB 3
#define VQALOADB_NOFCB 4
#define VQALOADB_NOLFR 5
#define VQALOADF_NOPAL (1<<VQALOADB_NOPAL)
#define VQALOADF_NOSND (1<<VQALOADB_NOSND)
#define VQALOADF_NOPTR (1<<VQALOADB_NOPTR)
#define VQALOADF_NOPCB (1<<VQALOADB_NOPCB)
#define VQALOADF_NOFCB (1<<VQALOADB_NOFCB)
#define VQALOADF_NOLFR (1<<VQALOADB_NOLFR)

long VQA_LoadFrame(VQAHandleP *vqap, long flags);
long VQA_Configure_Drawer(VQAHandleP *vqap);
long User_Update(VQAHandle *vqa);

long PrimeBuffers(VQAHandle *vqa);
long Load_FINF(VQAHandleP *vqap, unsigned long iffsize);
long Load_CINF(VQAHandleP *vqap);
long Load_PINF(VQAHandleP *vqap);
long Load_LINF(VQAHandleP *vqap);
long Load_CLIP(VQAHandleP *vqap, unsigned long iffsize);
long Load_MFCI(VQAHandleP *vqap);
#if(MSCI_CHUNKS)
long Load_MSCI(VQAHandleP *vqap);
#endif

VQABool VQA_IsFrameStartOfLoop(VQAHandleP *vqap, long framenum);
long VQA_ReloadPalette(VQAHandleP *vqap, long framenum, int reset);
#if(LOOP_CODEBOOK)
long VQA_SeekGroup(VQAHandleP *vqap, long framenum, long groupsize, VQABool preloadaudio,
		VQABool reset, VQABool &skipcodebook);
#else
long VQA_SeekGroup(VQAHandleP *vqap, long framenum, long groupsize, int preloadaudio, int reset);
#endif
void VQA_ResetCache(VQAHandleP *vqap);

void VQA_DispatchFrameChunks(VQAHandleP *vqap, long frame);
void __cdecl UnVQ_Nop(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

long __cdecl VQA_Memory_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);
long __cdecl Disk_VQA_Stream_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);
long __cdecl Memory_VQA_Stream_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);

void VQA_SetTimer(VQAHandleP *vqap, long time);
void VQA_StepTimer(VQAHandleP *vqap, long step);
unsigned long VQA_GetTime(VQAHandleP *vqap);
unsigned long VQA_GetMovieTime(VQAHandle *vqa);

#if(VQAAUDIO_ON)
long VQA_OpenAudio(VQAHandleP *vqap);
void VQA_CloseAudio(VQAHandleP *vqap);
void VQA_StartAudio(VQAHandleP *vqap);
void VQA_PauseAudio(VQAHandleP *vqap);
void VQA_StopAudio(VQAHandleP *vqap);
long CopyAudio(VQAHandleP *vqap);
long __cdecl VQA_AudioFillCallback(VQAHandleP *vqap);
long __cdecl VQA_AudioDoneCallback(VQAHandleP *vqap, unsigned long);
#endif

void VQA_InitMono(VQAHandleP *vqap);
void VQA_UpdateMono(VQAHandleP *vqap);

long AllocBuffers(VQAHandleP *vqap);
long VQA_Configure_Buffer(VQAHandleP *vqap);
void FreeBuffers(VQAHandleP *vqap);

#endif
