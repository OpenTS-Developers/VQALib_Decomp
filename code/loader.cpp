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

#include "cmp.h"
#include <stdio.h>
#include <memory.h>
#include "vqaplayp.h"

#if(OLDER_TYPES)
static long Load_VQF(VQAHandleP *vqap, unsigned long frame_iffsize, int flags);
#else
static long Load_VQF(VQAHandleP *vqap, unsigned long frame_iffsize, char flags);
#endif
static long Load_CBF0(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CBFZ(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CBP0(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CBPZ(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CPL0(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CPLZ(VQAHandleP *vqap, unsigned long iffsize);
static long Load_VPT0(VQAHandleP *vqap, unsigned long iffsize);
static long Load_VPTZ(VQAHandleP *vqap, unsigned long iffsize);

#if(VQAAUDIO_ON)
static long Load_SND0(VQAHandleP *vqap, unsigned long iffsize);
static long Load_SND1(VQAHandleP *vqap, unsigned long iffsize);
static long Load_SND2(VQAHandleP *vqap, unsigned long iffsize);
static long Load_SN2J(VQAHandleP *vqap, unsigned long iffsize);
#endif

static long Load_LINH(VQAHandleP *vqap, unsigned long iffsize);
static long Load_LIND(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CINH(VQAHandleP *vqap, unsigned long iffsize);
static long Load_CIND(VQAHandleP *vqap, unsigned long iffsize);
static long Load_PINH(VQAHandleP *vqap, unsigned long iffsize);
static long Load_PIND(VQAHandleP *vqap, unsigned long iffsize);

#if(MSCI_CHUNKS)
static long Load_MSCH(VQAHandleP *vqap, unsigned long iffsize);
static long Load_MSCT(VQAHandleP *vqap, unsigned long iffsize);
#endif

static long Load_MFCH(VQAHandleP *vqap, unsigned long iffsize);
static long Load_MFCD(VQAHandleP *vqap, unsigned long iffsize);
static long Load_MFCT(VQAHandleP *vqap, unsigned long iffsize);

static long VQA_GetCodebookSize(VQAHandleP *vqap, long framenum);
static long VQA_MFCIPrepare(VQAHandleP *vqap, unsigned long index);
static long VQA_MFCICalcCount(VQAHandleP *vqap, unsigned long chunkid,
		long count, unsigned long interval);
static VQABool VQA_MFCISpansLoop(VQAHandleP *vqap, unsigned long chunkid, unsigned long interval);

#if(MSCI_CHUNKS)
static long VQA_MSCIPrepare(VQAHandleP *vqap, unsigned long index);
static long VQA_MSCIReadData(VQAHandleP *vqap, unsigned long iffsize, long index);
#endif

static long VQA_MFCIIndexFromChunkID(VQAHandleP *vqap, unsigned long chunkid);
static long VQA_MFCIReadData(VQAHandleP *vqap, unsigned long iffsize, long index);
static long VQA_MSCIIndexFromChunkID(VQAHandleP *vqap, unsigned long chunkid);

static long VQA_GetPaletteFrameRange(VQAHandleP *vqap, long framenum, long *start, long *end);
static long VQA_SeekLoop(VQAHandleP *vqap, long framenum, long flags);
static long VQA_GetCodebookFrameRange(VQAHandleP *vqap, long framenum, long *start, long *end);
static long VQA_LoadLoop(VQAHandleP *vqap, long framenum);

static long VQA_LoadFrame_Internal(VQAHandleP *vqap, long f);

// D2K: 0x004A7F90
// TS: 0x006AB8D0
// RA2: 0x00778680
// YR: 0x007BF470
long VQA_LoadFrame(VQAHandleP *vqap, long flags)
{
	VQAConfig    *config;
	VQALoader    *loader;
	VQALoopCache *cache;
	int          frame;
	int          loopsize;
	int          loopframe;
	int          tocache;
	VQA_H_FUNC   handler;
	unsigned int rc;
	int          fsize;
	VQA_H_FUNC   oldhandler;
	bool         restorehandler;
	long         foffset;
	long         *foff;

	#if(!INIT_LOCALS)
	restorehandler = false;
	#else
	oldhandler = NULL;
	foffset = 0;
	#endif

	config = &vqap->Config;
	loader = &vqap->Loader;
	foff = vqap->Foff;
	frame = loader->CurFrameNum;

	#if(!BETTER_LOOP_CACHING)
	foffset = VQAFRAME_OFFSET(foff[frame]);
	#endif

	restorehandler = false;

	if ((config->OptionFlags & VQAOPTF_LOOPS) && (vqap->AltBufferFlags & VQAABUFF_ALTLOOP)
			&& (vqap->LoopID >= 0)) {
		#if(BETTER_LOOP_CACHING)
		if (frame < vqap->NumFrames) {
			foffset = VQAFRAME_OFFSET(foff[frame]);
		}
		#endif

		cache = &vqap->LoopCache;

		if ((frame == vqap->LoopStartFrame0) && (vqap->LoopID != cache->ID)) {
			if (frame != cache->Min) {
				cache->Buffer = (unsigned char *)foffset;
				cache->Bytes = 0;
				cache->Offset = 0;
			}

			cache->ID = vqap->LoopID;
			cache->Min = vqap->LoopStartFrame0;
			cache->Max = -1;
			loopsize = 0;

			for (loopframe = vqap->LoopStartFrame0;
					loopframe <= vqap->LoopEndFrameMode2; loopframe++) {
				if (loopframe < vqap->NumFrames - 1) {
					loopsize += VQAFRAME_OFFSET(foff[loopframe + 1]) - VQAFRAME_OFFSET(foff[loopframe]);
				} else {
					if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SIZE, &fsize, 0)) {
						cache->Max = loopframe - 1;
						break;
					}

					loopsize += fsize - VQAFRAME_OFFSET(foff[vqap->LoopEndFrameMode2]);
				}

				if (loopsize >= cache->Size) {
					cache->Max = loopframe - 1;
					break;
				}
			}

			if ((loopsize < cache->Size) && (cache->Max == -1)) {
				cache->Max = vqap->LoopEndFrameMode2;
			}
		}

		if ((frame >= cache->Min) && (frame <= cache->Max)) {
			if (foffset == (long)cache->Buffer + cache->Bytes) {
				if (frame < vqap->NumFrames - 1) {
					tocache = VQAFRAME_OFFSET(foff[frame + 1]) - foffset;
				} else {
					if (!config->StreamHandler((VQAHandle *)vqap, VQACMD_SIZE, &fsize, 0)) {
						tocache = fsize - foffset;
					} else {
						tocache = 0;
					}
				}

				if (tocache > 0) {
					if (config->StreamHandler != Memory_VQA_Stream_Handler) {
						config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK, NULL, foffset);
					}

					if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ,
							&cache->Ptr[cache->Offset], tocache)) {
						return (VQAERR_READ);
					}

					cache->Bytes += tocache;
				}
			}

			if (foffset < (long)cache->Buffer + cache->Bytes) {
				restorehandler = true;
				cache->Offset = foffset - (long)cache->Buffer;
				oldhandler = config->StreamHandler;
				config->StreamHandler = Memory_VQA_Stream_Handler;
			}
		}
	}

	#if(LOOP_CODEBOOK)
	if (VQA_IsFrameStartOfLoop(vqap, frame)) {
		if ((flags & VQALOADF_NOLFR) == 0) {
			vqap->Loader.FullCB = vqap->Loader.CurCB;
		}
	}
	#endif

	rc = VQA_LoadFrame_Internal(vqap, flags);

	#if(VQALIB_BUILD == VQALIB_BUILD_TS)
	if (restorehandler == true) {
	#else
	if (restorehandler) {
	#endif
		config->StreamHandler = oldhandler;
	}

	return (rc);
}

// D2K: 0x004A8220
// TS: 0x006ABBA0
// RA2: 0x00778950
// YR: 0x007BF740
long VQA_LoadFrame_Internal(VQAHandleP *vqap, long flags)
{
	VQAConfig    *config;
	VQALoader    *loader;
	long         endjump;
	VQADrawer    *drawer;
	VQAFrameNode *curframe;
	ChunkHeader  *chunk;
	bool         looploaded;
	long         rc;
	long         index;

	#if((VQALIB_BUILD == VQALIB_BUILD_D2K) || (VQALIB_BUILD >= VQALIB_BUILD_RA2))
	int  frameloaded;
	int  skip;
	#else
	bool frameloaded;
	bool skip;
	#endif

	#if(LOOP_JUMP_DELAYED)
	int savedstop;
	#endif

	static unsigned long iffsize;

	frameloaded = false;
	looploaded = false;

	config = &vqap->Config;
	loader = &vqap->Loader;
	drawer = &vqap->Drawer;
	curframe = loader->CurFrame;
	chunk = &loader->CurChunkHdr;

	if (config->OptionFlags & VQAOPTF_LOOPS) {
		if ((vqap->LoopIterations > 0) || (vqap->LoopIterations == -1)) {
			if (loader->CurFrameNum > vqap->LoopEndFrameMode2) {
				endjump = vqap->LoopEndFrameJump;
				long endloop = vqap->LoopEndFrameMode2;

				#if(LOOP_JUMP_DELAYED)
				savedstop = vqap->StopFrame;
				#endif

				if (endjump != -1) {
					vqap->LoopEndFrameMode2 = endjump;
					vqap->LoopEndFrameJump = -1;
					#if(LOOP_JUMP_DELAYED)
					vqap->StopFrame = endjump;
					#endif
				}

				#if(!LOOP_JUMP_DELAYED)
				loader->CurFrameNum = vqap->LoopStartFrame0;
				rc = VQA_LoadLoop(vqap, vqap->LoopStartFrame0);
				#else
				if (loader->CurFrameNum != vqap->LoopStartFrame0) {
					loader->CurFrameNum = vqap->LoopStartFrame0;
					rc = VQA_LoadLoop(vqap, vqap->LoopStartFrame0);
				} else {
					rc = VQAERR_NONE;
				}
				#endif

				if ((rc == VQAERR_NONE) || (rc == VQAERR_SLEEPING)) {
					vqap->Flags |= VQADATF_LOOPED;

					if (endjump == -1) {
						curframe->Flags |= VQAFRMF_LOOPED;

						if (vqap->LoopIterations != -1) {
							vqap->LoopIterations--;
						}
					} else {
						curframe->Flags |= VQAFRMF_LOOPJMP;
						vqap->LoopEndFrame2 = endloop;
						#if(LOOP_JUMP_DELAYED)
						vqap->LoopIterations = vqap->LoopIterationsJump;
						vqap->LoopIterationsJump = -1;
						#endif
						vqap->Flags |= VQADATF_LOOPJMP;
					}
				} else {
					vqap->LoopEndFrameMode2 = endloop;
					vqap->LoopEndFrameJump = endjump;
					#if(LOOP_JUMP_DELAYED)
					vqap->StopFrame = savedstop;
					#endif
					loader->CurFrameNum = vqap->LoopEndFrameMode2 + 1;
				}

				return (rc);
			}
		}
	}

	if (loader->CurFrameNum > vqap->StopFrame) {
		#if(WAITFILL_AUDIO)
		if (!(flags & VQALOADF_NOSND) && (config->OptionFlags & VQAOPTF_AUDIO)
				&& !(config->OptionFlags & VQAOPTF_ALTAUDIO)) {
			if (CopyAudio(vqap) == VQAERR_SLEEPING) {
				vqap->Flags |= VQADATF_LSLEEP;
				return (VQAERR_SLEEPING);
			}

			vqap->Flags &= (~VQADATF_LSLEEP);
			vqap->Audio.Flags |= VQAAUDF_ISENDOFFILE;
		}
		#endif
		return (VQAERR_EOF);
	}

	#if(!PAUSED_REPAINT)
	if (curframe->Flags & VQAFRMF_LOADED) {
	#else
	if ((curframe->Flags & VQAFRMF_LOADED) && !(curframe->Flags & VQAFRMF_11)) {
	#endif
		loader->WaitsOnDrawer++;
		return (VQAERR_NOBUFFER);
	}

	if (!(vqap->Flags & VQADATF_LSLEEP)) {
		loader->FrameSize = 0;

		curframe->Codebook = loader->FullCB;
	}

	while (frameloaded == 0) {
		if (!(vqap->Flags & VQADATF_LSLEEP)) {
			if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, chunk, 8)) {
				return (VQAERR_EOF);
			}

			iffsize = REVERSE_LONG(chunk->size);
			loader->FrameSize += iffsize;
		}

		skip = true;

		switch (chunk->id) {
			case ID_VQFR:
				if ((flags & (VQALOADF_NOPAL|VQALOADF_NOPTR|VQALOADF_NOPCB|VQALOADF_NOFCB))
						!= (VQALOADF_NOPAL|VQALOADF_NOPTR|VQALOADF_NOPCB|VQALOADF_NOFCB)) {
					if (Load_VQF(vqap, iffsize, flags) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}

				frameloaded = true;
				break;

			case ID_VQFK:
				if ((flags & (VQALOADF_NOPAL|VQALOADF_NOPTR|VQALOADF_NOPCB|VQALOADF_NOFCB))
						!= (VQALOADF_NOPAL|VQALOADF_NOPTR|VQALOADF_NOPCB|VQALOADF_NOFCB)) {
					if (Load_VQF(vqap, iffsize, flags) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					curframe->Flags |= VQAFRMF_KEY;
					skip = false;
				}

				frameloaded = true;
				break;

			case ID_VQFL:
				#if(!LOOP_CODEBOOK)
				if (flags & VQALOADF_NOLFR) {
					if (Load_VQF(vqap, iffsize, flags) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					frameloaded = true;
				}
				#else
				if ((flags & VQALOADF_NOLFR) == 0) {
					if (Load_VQF(vqap, iffsize, flags) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					looploaded = true;

					if ((vqap->Header.Flags & VQAHDF_4) && (flags & VQALOADF_NOPTR)) {
						frameloaded = true;
					}
				}
				#endif
				break;

			case ID_CBF0:
				if ((flags & VQALOADF_NOFCB) == 0) {
					if (Load_CBF0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBFZ:
				if ((flags & VQALOADF_NOFCB) == 0) {
					if (Load_CBFZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBP0:
				if ((flags & VQALOADF_NOPCB) == 0) {
					if (Load_CBP0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBPZ:
				if ((flags & VQALOADF_NOPCB) == 0) {
					if (Load_CBPZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CPL0:
				if ((flags & VQALOADF_NOPAL) == 0) {
					if (Load_CPL0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					curframe->Flags |= VQAFRMF_PALETTE;
					skip = false;
				}
				break;

			case ID_CPLZ:
				if ((flags & VQALOADF_NOPAL) == 0) {
					if (Load_CPLZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;

					curframe->Flags |= VQAFRMF_PALETTE;
				}
				break;

			case ID_VPTK:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;

					curframe->Flags |= VQAFRMF_KEY;
				}

				frameloaded = true;
				break;

			case ID_VPTR:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;

					curframe->Flags |= VQAFRMF_RSDCOMP;
				}

				frameloaded = true;
				break;

			case ID_VPT0:
			case ID_VPTD:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}

				frameloaded = true;
				break;

			case ID_VPKZ:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;

					curframe->Flags |= VQAFRMF_KEY;
				}

				frameloaded = true;
				break;

			case ID_VPRZ:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;

					curframe->Flags |= VQAFRMF_RSDCOMP;
				}

				frameloaded = true;
				break;

			case ID_VPTZ:
			case ID_VPDZ:
				if ((flags & VQALOADF_NOPTR) == 0) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}

				frameloaded = true;
				break;

			#if(VQAAUDIO_ON)
			case ID_SND0:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& !(config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND0(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SNA0:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& (config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND0(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SND1:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& !(config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND1(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SNA1:
				if ((flags & VQALOADF_NOSND) == 0) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& (config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND1(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SND2:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& !(config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND2(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SNA2:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& (config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (CopyAudio(vqap) == VQAERR_SLEEPING) {
							vqap->Flags |= VQADATF_LSLEEP;
							return (VQAERR_SLEEPING);
						} else {
							vqap->Flags &= (~VQADATF_LSLEEP);
						}

						if (Load_SND2(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;

			case ID_SN2J:
				if (!(flags & VQALOADF_NOSND)) {
					if ((config->OptionFlags & VQAOPTF_AUDIO)
							&& !(config->OptionFlags & VQAOPTF_ALTAUDIO)) {
						if (Load_SN2J(vqap, iffsize) != VQAERR_NONE) {
							return (VQAERR_READ);
						}

						skip = false;
					}
				}
				break;
			#endif

			default:
				index = VQA_MFCIIndexFromChunkID(vqap, chunk->id);

				if (index >= 0) {
					if (VQA_MFCIReadData(vqap, iffsize, index) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					break;
				}

				#if(MSCI_CHUNKS)
				index = VQA_MSCIIndexFromChunkID(vqap, chunk->id);

				if (index >= 0) {
					if (VQA_MSCIReadData(vqap, iffsize, index) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					break;
				}
				#endif

				break;
		}

		if (skip == true) {
			if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
					(void *)SEEK_CUR, PADSIZE(iffsize))) {
				return (VQAERR_SEEK);
			}
		}
	}

	if ((loader->CurFrameNum > 0) && (loader->FrameSize > loader->MaxFrameSize)) {
		loader->MaxFrameSize = loader->FrameSize;
	}

	#if(LOOP_CODEBOOK)
	if (VQA_IsFrameStartOfLoop(vqap, loader->CurFrameNum) && !(flags & VQALOADF_NOLFR) && !looploaded) {
		loader->FullCB = loader->CurCB->Prev;
		curframe->Codebook = loader->FullCB;
	}
	#endif

	if (!(flags & VQALOADF_NOPTR)) {
		curframe->FrameNum = loader->CurFrameNum;

		loader->LastFrameNum = loader->CurFrameNum;

		loader->PrevCB = curframe->Codebook;

		curframe->Flags |= VQAFRMF_LOADED;
		loader->CurFrame = curframe->Next;
	}

	loader->CurFrameNum++;
	return (VQAERR_NONE);
}

// D2K: 0x004A8B60
// TS: 0x006AC8F0
// RA2: 0x007796A0
// YR: 0x007C0490
long PrimeBuffers(VQAHandle *vqa)
{
	VQAHandleP *vqap;
	VQAConfig  *config;
	long       rc;
	long       i;

	vqap = ((VQAHandleP *)vqa);
	config = &((VQAHandleP *)vqa)->Config;

	for (i = 0; i < config->NumFrameBufs; i++) {
		#if(!LOOP_CODEBOOK)
		if ((rc = VQA_LoadFrame(((VQAHandleP *)vqa), 0)) == VQAERR_NONE) {
			((VQAHandleP *)vqa)->LoadedFrames++;
		}
		#else
		if ((rc = VQA_LoadFrame(((VQAHandleP *)vqa), VQALOADF_NOLFR)) == VQAERR_NONE) {
			((VQAHandleP *)vqa)->LoadedFrames++;
		}
		#endif
		else if ((rc != VQAERR_NOBUFFER) && (rc != VQAERR_SLEEPING)) {
			return (rc);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A8BB0
long VQA_MFCIIndexFromChunkID(VQAHandleP *vqap, unsigned long chunkid)
{
	VQAMFCInfo::TABLE *table;
	unsigned long     count;
	unsigned long     i;

	table = vqap->MFCInfo.Table;
	count = vqap->MFCInfo.Header.Count;

	for (i = 0; i < count; i++) {
		if (chunkid == table[i].ChunkID) {
			return (i);
		}
	}

	return (-1);
}

// D2K: 0x004A8BE0
long VQA_MFCIReadData(VQAHandleP *vqap, unsigned long iffsize, long index)
{
	void              *buf;
	VQALoader         *loader;
	VQAMFCInfo::DATA2 *data2;
	VQAConfig         *config;
	unsigned long     padsize;
	unsigned long     writeindex;

	loader = &vqap->Loader;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	data2 = &vqap->MFCInfo.Data2[index];
	writeindex = data2->WriteIndex;

	#if(VQALIB_BUILD >= VQALIB_BUILD_TS)
	VQAMFCInfo::DATA2::DATA *const &data = data2->Data;
	buf = data[writeindex].Buffer;
	data[writeindex].Size = iffsize;
	data[writeindex].Frame = loader->CurFrameNum;
	#else
	buf = data2->Data[writeindex].Buffer;
	data2->Data[writeindex].Size = iffsize;
	data2->Data[writeindex].Frame = loader->CurFrameNum;
	#endif
	writeindex++;

	if (writeindex >= data2->Count) {
		writeindex = 0;
	}

	data2->WriteIndex = writeindex;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, buf, padsize)) {
		return (VQAERR_READ);
	}

	loader->CurFrame->Flags |= VQAFRMF_CHUNKS;

	return (VQAERR_NONE);
}

// D2K: 0x004A8C70
#if(MSCI_CHUNKS)
long VQA_MSCIIndexFromChunkID(VQAHandleP *vqap, unsigned long chunkid)
{
	VQAMSCInfo         *info;
	VQAMSCInfo::HEADER *infohdr;
	VQAMSCInfo::TABLE  *table;
	unsigned long      count;
	unsigned long      i;

	info = &vqap->MSCInfo;
	infohdr = &info->Header;
	table = info->Table;
	count = infohdr->Count;

	for (i = 0; i < count; i++) {
		if (chunkid == table[i].ChunkID) {
			return (i);
		}
	}

	return (-1);
}

// D2K: 0x004A8CA0
long VQA_MSCIReadData(VQAHandleP *vqap, unsigned long iffsize, long index)
{
	VQAConfig         *config;
	VQALoader         *loader;
	unsigned long     padsize;
	VQAMSCInfo::DATA2 *data2;
	unsigned long     writeindex;
	void              *buf;
	VQAMSCInfo        *info;

	info = &vqap->MSCInfo;
	loader = &vqap->Loader;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	data2 = &info->Data2[index];
	writeindex = data2->WriteIndex;

	#if(VQALIB_BUILD >= VQALIB_BUILD_TS)
	VQAMSCInfo::DATA2::DATA *const &data = data2->Data;
	buf = data[writeindex].Buffer;
	data[writeindex].Size = iffsize;
	data[writeindex].Frame = loader->CurFrameNum;
	#else
	buf = data2->Data[writeindex].Buffer;
	data2->Data[writeindex].Size = iffsize;
	data2->Data[writeindex].Frame = loader->CurFrameNum;
	#endif
	writeindex++;

	if (writeindex >= data2->Count) {
		writeindex = 0;
	}

	data2->WriteIndex = writeindex;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, buf, padsize)) {
		return (VQAERR_READ);
	}

	loader->CurFrame->Flags |= VQAFRMF_CHUNKS;

	return (VQAERR_NONE);
}
#endif

// D2K: 0x004A8D30
// TS: 0x006AC940
// RA2: 0x007796F0
// YR: 0x007C04E0
VQABool VQA_IsFrameStartOfLoop(VQAHandleP *vqap, long framenum)
{
	int               count;
	VQALoopInfo::DATA *data;
	int               i;

	if (framenum == 0) {
		return (true);
	}

	count = vqap->LoopInfo.Header.Count;

	if (count > 0) {
		unsigned long flags = vqap->LoopInfo.Header.Flags;

		if ((flags & VQALOOPF_DATAVALID) || (flags & VQALOOPF_2)) {
			data = vqap->LoopInfo.Data;

			#if(VQALIB_BUILD < VQALIB_BUILD_BR)
			for (i = 0; i < count; i++, data++) {
				if (framenum == data->StartFrame) {
			#else
			for (i = 0; i < count; i++) {
				if (framenum == data[i].StartFrame) {
			#endif
					return (true);
				}
			}
		}
	}

	return (false);
}

// D2K: 0x004A93C0
long VQA_SeekLoop(VQAHandleP *vqap, long framenum, long flags)
{
	long         rc;
	VQAConfig    *config;
	VQALoopCache *cache;
	bool         seekfile;
	long         *foff;

	rc = VQAERR_NONE;
	seekfile = false;
	cache = &vqap->LoopCache;
	foff = vqap->Foff;

	if ((vqap->AltBufferFlags & VQAABUFF_ALTLOOP) && (framenum == cache->Min) && (cache->Bytes != 0)) {
		if ((long)cache->Buffer + cache->Bytes
				<= (long)(unsigned char *)VQAFRAME_OFFSET(foff[vqap->LoopEndFrameMode2])) {
			seekfile = true;
		}

		cache->Offset = 0;
	} else if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
			0, VQAFRAME_OFFSET(foff[framenum])) != 0) {
		return (VQAERR_SEEK);
	}

	#if(!LOOP_CODEBOOK)
	if (framenum > 0) {
		flags |= VQALOADF_NOSND|VQALOADF_NOPTR|VQALOADF_NOLFR;
		rc = VQA_LoadFrame(vqap, flags);
	}
	#else
	if ((framenum > 0) && (!(flags & VQALOADF_NOFCB) || !(vqap->Header.Flags & VQAHDF_4))) {
		rc = VQA_LoadFrame(vqap, (flags | VQALOADF_NOSND|VQALOADF_NOPTR));
	}
	#endif

	if (rc == VQAERR_NONE) {
		if (seekfile && (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_SEEKPEEK, 0,
				(long)((int)cache->Buffer + cache->Bytes)) != 0)) {
			return (VQAERR_SEEK);
		}
	}

	return (rc);
}

// D2K: 0x004A8F00
// TS: 0x006ACB10
// RA2: 0x007798C0
// YR: 0x007C06B0
long VQA_GetPaletteFrameRange(VQAHandleP *vqap, long framenum, long *start, long *end)
{
	VQAPaletteInfo::DATA *data;
	int                  count;
	long                 nextframe;
	long                 frame;
	int                  index;
	bool                 found;
	int                  i;

	data = vqap->PaletteInfo.Data;
	count = vqap->PaletteInfo.Header.Count;
	index = 0;
	found = false;

	for (i = 1; i < count; i++) {
		nextframe = data[i].Frame;
		frame = data[i - 1].Frame;

		if (framenum >= frame) {
			if (framenum < nextframe) {
				found = true;
				break;
			}
		}

		index++;
	}

	if (!found) {
		index = count - 1;
	}

	if (start != NULL) {
		*start = data[index].Frame;
	}

	if (end != NULL) {
		if (index < count - 1) {
			*end = data[index + 1].Frame - 1;
		} else {
			*end = vqap->NumFrames;
		}
	}

	return (index);
}

// D2K: 0x004A8D80
// TS: 0x006AC990
// RA2: 0x00779740
// YR: 0x007C0530
long VQA_ReloadPalette(VQAHandleP *vqap, long framenum, int reset)
{
	VQALoader    *loader;
	VQAFrameNode *curframe;
	VQAConfig    *config;
	long         rc;
	long         palframe;
	long         lastpalframe;
	int          i;

	rc = -1;
	loader = &vqap->Loader;
	curframe = loader->CurFrame;
	config = &vqap->Config;

	if ((framenum > vqap->StopFrame) || (vqap->Foff == NULL)) {
		return (VQAERR_SEEK);
	}

	if (vqap->PaletteInfo.Data != NULL) {
		VQA_GetPaletteFrameRange(vqap, framenum, &palframe, NULL);

		if (!reset) {
			VQA_GetPaletteFrameRange(vqap, loader->LastFrameNum, &lastpalframe, NULL);

			if (palframe == lastpalframe) {
				palframe = -1;
			}
		}
	} else {
		palframe = -1;

		for (i = framenum; i >= 0; i--) {
			if (vqap->Foff[i] & VQAFINF_PAL) {
				palframe = i;
				break;
			}
		}

		if (!reset) {
			lastpalframe = -1;

			for (i = loader->LastFrameNum; i >= 0; i--) {
				if (vqap->Foff[i] & VQAFINF_PAL) {
					lastpalframe = i;
					break;
				}
			}

			if (palframe == lastpalframe) {
				palframe = -1;
			}
		}
	}

	if (palframe >= 0) {
		if (!config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
				(void *)SEEK_SET, VQAFRAME_OFFSET(vqap->Foff[palframe]))) {
			if (reset) {
				loader->NumPartialCB = 0;
				loader->PartialCBSize = 0;
				loader->FullCB = vqap->CBData;
				loader->CurCB = vqap->CBData;
				loader->CurFrameNum = 0;
				curframe->Flags = 0;
			}

			rc = VQA_LoadFrame(vqap, VQALOADF_NOSND|VQALOADF_NOPTR | VQALOADF_NOPCB|VQALOADF_NOFCB);
		} else {
			rc = VQAERR_SEEK;
		}
	}

	return (rc);
}

// D2K: 0x004A8F90
// TS: 0x006ACBA0
// RA2: 0x00779950
// YR: 0x007C0740
#if(LOOP_CODEBOOK)
long VQA_SeekGroup(VQAHandleP *vqap, long framenum, long groupsize, VQABool preloadaudio,
		VQABool reset, VQABool &skipcodebook)
#else
long VQA_SeekGroup(VQAHandleP *vqap, long framenum, long groupsize, int preloadaudio, int reset)
#endif
{
	VQALoader    *loader;
	VQAFrameNode *frame;
	VQAConfig    *config;
	long         group;
	long         i;
	int          audpreload;
	int          framebytes;
	int          numframes;
	int          numbytes;
	int          loadflags;
	long         start;
	long         end;
	int          groupnum;
	int          lastgroupnum;
	VQABool      skipcb;
	long         sndframe;
	bool         keepcur;
	long         f;

	#if(OLDER_TYPES)
	unsigned int rc;
	#else
	long         rc;
	#endif

	#if(VQAAUDIO_ON)
	VQAAudio *audio;
	int      bytespersec;
	int      numblocks;
	#endif

	loader = &vqap->Loader;
	config = &vqap->Config;

	#if(VQAAUDIO_ON)
	audio = &vqap->Audio;
	#endif

	#if(INIT_LOCALS)
	groupnum = 0;
	#endif

	frame = vqap->Drawer.CurFrame;

	if (vqap->Foff == NULL) {
		rc = VQAERR_SEEK;
		return (rc);
	}

	group = framenum;

	if (vqap->Config.NumCBBufs > 1) {
		skipcb = 0;

		if (groupsize > 0) {
			groupnum = framenum / groupsize;
			start = groupnum * groupsize;

			if (start >= groupsize) {
				start -= groupsize;
			}

			if (groupnum == 0) {
				end = -1;
			} else {
				end = start + groupsize - 1;
			}

			lastgroupnum = loader->LastFrameNum / groupsize;
		} else {
			groupnum = VQA_GetCodebookFrameRange(vqap, framenum, &start, &end);
			lastgroupnum = VQA_GetCodebookFrameRange(vqap, loader->LastFrameNum, 0, 0);
		}

		group = start;

		if (!reset) {
			if (lastgroupnum == groupnum) {
				skipcb = 1;
				group = end + 1;
				loader->FullCB = loader->PrevCB;
				loader->CurCB = loader->FullCB->Next;
			} else if (loader->NumPartialCB == 0) {
				keepcur = false;

				while (1) {
					if ((loader->FullCB == frame->Codebook) && ((frame->Flags & VQAFRMF_LOADED) != 0)) {
						keepcur = true;
						break;
					}

					frame = frame->Next;

					if (vqap->Drawer.CurFrame == frame) {
						break;
					}
				}

				if (!keepcur) {
					loader->CurCB = loader->FullCB;
				}
			}
		} else {
			loader->FullCB = vqap->CBData;
			loader->CurCB = vqap->CBData;
		}

		loader->NumPartialCB = 0;
		loader->PartialCBSize = 0;
	} else {
		skipcb = 1;
		start = framenum;
		end = framenum;
	}

	#if(LOOP_CODEBOOK)
	skipcodebook = skipcb;
	#endif

	#if(VQAAUDIO_ON)
	if ((config->OptionFlags & VQAOPTF_AUDIO) && (audio->Buffer != NULL)) {
		bytespersec = ((vqap->SampleRate * vqap->Channels) * (vqap->BitsPerSample >> 3));
		framebytes = bytespersec / config->FrameRate;
		audpreload = vqap->Header.AudioPreload;

		if (((vqap->Header.Flags & VQAHDF_SNDJUMP) == 0) && (audpreload == 0)) {
			audpreload = bytespersec / 2;
		}

		#if(AUDIO_PRELOAD_EXACT)
		if (preloadaudio && (audpreload > 0)) {
			numframes = audpreload / framebytes;
			numbytes = numframes * framebytes;

			if (audpreload > numbytes) {
				numframes++;
			}

			sndframe = framenum - numframes;

			if (sndframe < 0) {
				sndframe = 0;
				audio->BufferOffset = framenum * framebytes;
			} else {
				audio->BufferOffset = framebytes - (audpreload - numbytes);
			}

			if (sndframe < group) {
				group = sndframe;
			}
		} else {
			sndframe = framenum;
			audio->BufferOffset = 0;
		}
		#endif

		if (reset) {
			memset(audio->IsLoaded, 0, audio->NumAudBlocks * sizeof(*audio->IsLoaded));
			memset(audio->Buffer, 0, config->AudioBufSize);
			audio->TempBufLen = 0;

			#if(!AUDIO_PRELOAD_EXACT)
			if (framenum == 0) {
			#else
			if (sndframe == 0) {
			#endif
				audio->AudBufPos = 0;
			} else {
				audio->AudBufPos = audpreload;
				numblocks = (int)(audio->AudBufPos / config->HMIBufSize);

				for (i = 0; i < numblocks; i++) {
					audio->IsLoaded[i] = 1;
				}
			}
		}

		#if(!AUDIO_PRELOAD_EXACT)
		if (preloadaudio && (audpreload > 0)) {
			numframes = audpreload / framebytes;

			if (audpreload % framebytes) {
				numframes++;
			}

			sndframe = framenum - numframes;

			if (sndframe < 0) {
				sndframe = 0;
			}

			if (sndframe < group) {
				group = sndframe;
			}
		}
		#endif
	} else {
		preloadaudio = 0;
		sndframe = framenum;
		#if(AUDIO_PRELOAD_EXACT)
		audio->BufferOffset = 0;
		#endif
	}
	#endif

	if (VQA_IsFrameStartOfLoop(vqap, framenum)) {
		#if(!LOOP_CODEBOOK)
		loader->FullCB = loader->CurCB;
		#endif
		if (reset) {
			loader->CurFrame->Flags = 0;
		}

		if (skipcb) {
			loadflags = VQALOADF_NOFCB;
		} else {
			loadflags = 0;
			#if(LOOP_CODEBOOK)
			loader->FullCB = loader->CurCB;
			#endif
		}

		rc = VQA_SeekLoop(vqap, framenum, loadflags);

		if (reset) {
			if ((rc == VQAERR_NOBUFFER) || (rc == VQAERR_SLEEPING)) {
				rc = -1;
			}
		}

		return (rc);
	}

	if (!config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
			(void *)SEEK_SET, VQAFRAME_OFFSET(vqap->Foff[group]))) {
		rc = -1;
		loader->CurFrameNum = group;

		loadflags = (VQALOADF_NOPAL|VQALOADF_NOPTR);

		if (groupnum) {
			loadflags |= VQALOADF_NOFCB;
		}

		if (!preloadaudio) {
			loadflags |= VQALOADF_NOSND;
		}

		f = loader->CurFrameNum;

		for (i = 0; i < (framenum - group); i++) {
			if (reset) {
				loader->CurFrame->Flags &= ~VQAFRMF_LOADED;
			}

			if (preloadaudio) {
				if (reset) {
					#if(!AUDIO_PRELOAD_EXACT)
					audio->TempBufLen = 0;
					#else
					if (f == sndframe) {
						audio->TempBufLen = 0;
					}
					#endif
				}

				if (f < sndframe) {
					loadflags |= VQALOADF_NOSND;
				} else {
					loadflags &= ~VQALOADF_NOSND;
				}
			}

			if (skipcb && (f <= end)) {
				loadflags |= VQALOADF_NOPCB;
			} else {
				loadflags &= ~VQALOADF_NOPCB;
			}

			rc = VQA_LoadFrame(vqap, loadflags);

			if (rc != VQAERR_NONE) {
				if (!reset || ((rc != VQAERR_NOBUFFER) && (rc != VQAERR_SLEEPING))) {
					break;
				} else {
					rc = VQAERR_NONE;
				}
			}

			f++;
		}
	} else {
		rc = VQAERR_SEEK;
	}

	return (rc);
}

// D2K: 0x004A94A0
static long VQA_LoadLoop(VQAHandleP *vqap, long framenum)
{
	VQALoader *loader;
	VQAHeader *header;
	VQAConfig *config;
	long      rc;
	VQABool   skipcodebook;

	#if(LOOP_CODEBOOK)
	long flags;
	#endif

	rc = VQAERR_NONE;

	#if(INIT_LOCALS)
	skipcodebook = false;
	#endif

	loader = &vqap->Loader;
	header = &vqap->Header;
	config = &vqap->Config;

	if (loader->CurFrame->Flags & VQAFRMF_LOADED) {
		return (VQAERR_NOBUFFER);
	}

	if ((framenum >= vqap->StopFrame) || (vqap->Foff == NULL)) {
		return (VQAERR_SEEK);
	}

	if ((config->OptionFlags & VQAOPTF_AUDIO) && !(vqap->Header.Flags & VQAHDF_SNDJUMP)) {
		return (VQAERR_SEEK);
	}

	if ((header->ColorMode == 0) && !VQA_IsFrameStartOfLoop(vqap, framenum)) {
		#if(!LOAD_LOOP_RELOAD_PAL_ARG)
		rc = VQA_ReloadPalette(vqap, framenum, 0);
		#else
		rc = VQA_ReloadPalette(vqap, framenum, 1);
		#endif
	}

	if (rc == VQAERR_NONE) {
		#if(LOOP_CODEBOOK)
		rc = VQA_SeekGroup(vqap, framenum, header->Groupsize, false, false, skipcodebook);
		#else
		rc = VQA_SeekGroup(vqap, framenum, header->Groupsize, false, false);
		#endif
	}

	loader->CurFrameNum = framenum;

	if (rc == VQAERR_NONE) {
		#if(!LOOP_CODEBOOK)
		rc = VQA_LoadFrame(vqap, 0);
		#else
		flags = VQALOADF_NOLFR;

		if (skipcodebook) {
			flags |= VQALOADF_NOFCB;
		}

		rc = VQA_LoadFrame(vqap, flags);
		#endif
	}

	return (rc);
}

// D2K: 0x004A9570
// TS: 0x006AD0E0
// RA2: 0x00779E90
// YR: 0x007C0C80
#if(OLDER_TYPES)
long Load_VQF(VQAHandleP *vqap, unsigned long frame_iffsize, int flags)
#else
long Load_VQF(VQAHandleP *vqap, unsigned long frame_iffsize, char flags)
#endif
{
	VQAFrameNode  *curframe;
	ChunkHeader   *chunk;
	unsigned long iffsize;
	unsigned long framesize;
	unsigned long bytes_loaded;
	VQADrawer     *drawer;
	VQAConfig     *config;
	int           skip;

	bytes_loaded = 0;
	curframe = vqap->Loader.CurFrame;
	drawer = &(vqap->Drawer);
	chunk = &vqap->Loader.CurChunkHdr;
	config = &(vqap->Config);
	framesize = PADSIZE(frame_iffsize);

	while (bytes_loaded < framesize) {
		if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, chunk, sizeof(*chunk))) {
			return (VQAERR_EOF);
		}

		iffsize = REVERSE_LONG(chunk->size);
		bytes_loaded += sizeof(*chunk);
		bytes_loaded += PADSIZE(iffsize);

		skip = true;

		switch (chunk->id) {
			case ID_CBF0:
				if (!(flags & VQALOADF_NOFCB)) {
					if (Load_CBF0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBFZ:
				if (!(flags & VQALOADF_NOFCB)) {
					if (Load_CBFZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBP0:
				if (!(flags & VQALOADF_NOPCB)) {
					if (Load_CBP0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CBPZ:
				if (!(flags & VQALOADF_NOPCB)) {
					if (Load_CBPZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			case ID_CPL0:
				if (!(flags & VQALOADF_NOPAL)) {
					if (Load_CPL0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					#if 0
					if (drawer->CurPalSize == 0) {
						memcpy(drawer->Palette_24,curframe->Palette,curframe->PaletteSize);
						drawer->CurPalSize = curframe->PaletteSize;
					}
					#endif

					curframe->Flags |= VQAFRMF_PALETTE;

					skip = false;
				}
				break;

			case ID_CPLZ:
				if (!(flags & VQALOADF_NOPAL)) {
					if (Load_CPLZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					#if 0
					if (drawer->CurPalSize == 0) {
						drawer->CurPalSize = VQA_LCW_Uncompress((char *)curframe->Palette + curframe->PalOffset,
								(char *)drawer->Palette_24, vqap->Max_Pal_Size);
					}
					#endif

					curframe->Flags |= VQAFRMF_PALETTE;

					skip = false;
				}
				break;

			case ID_VPTK:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					curframe->Flags |= VQAFRMF_KEY;
				}
				break;

			case ID_VPTR:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					curframe->Flags |= VQAFRMF_RSDCOMP;
				}
				break;

			case ID_VPT0:
			case ID_VPTD:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPT0(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			#if(VQALIB_BUILD < VQALIB_BUILD_TS)
			case ID_VPKZ:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					curframe->Flags |= VQAFRMF_KEY;
				}
				break;
			#endif

			case ID_VPRZ:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					curframe->Flags |= VQAFRMF_RSDCOMP;
				}
				break;

			#if(VQALIB_BUILD >= VQALIB_BUILD_TS)
			case ID_VPKZ:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
					curframe->Flags |= VQAFRMF_KEY;
				}
				break;
			#endif

			case ID_VPTZ:
			case ID_VPDZ:
				if (!(flags & VQALOADF_NOPTR)) {
					if (Load_VPTZ(vqap, iffsize) != VQAERR_NONE) {
						return (VQAERR_READ);
					}

					skip = false;
				}
				break;

			default:
				return (VQAERR_READ);
		}

		if (skip == true) {
			if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
					(void *)SEEK_CUR, PADSIZE(iffsize))) {
				return (VQAERR_SEEK);
			}
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9840
// TS: 0x006AD590
// RA2: 0x0077A340
// YR: 0x007C1130
long Load_CLIP(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, &vqap->Clipper, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9870
// TS: 0x006AD5B0
// RA2: 0x0077A360
// YR: 0x007C1150
long Load_LINF(VQAHandleP *vqap)
{
	unsigned long iffsize;
	ChunkHeader   chunk;
	VQAConfig     *config;
	long          size;

	config = &vqap->Config;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		return (VQAERR_EOF);
	}

	if (chunk.id != ID_LINH) {
		return (VQAERR_READ);
	}

	iffsize = REVERSE_LONG(chunk.size);

	if (Load_LINH(vqap, iffsize) != VQAERR_NONE) {
		return (VQAERR_READ);
	}

	if (vqap->LoopInfo.Header.Count > 0) {
		size = (unsigned short)vqap->LoopInfo.Header.Count * sizeof(VQALoopInfo::DATA);
		vqap->LoopInfo.Data = (VQALoopInfo::DATA *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->LoopInfo.Data == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->LoopInfo.Data, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_LIND) {
			return (VQAERR_READ);
		}

		size = REVERSE_LONG(chunk.size);

		if (Load_LIND(vqap, size) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A99C0
long Load_LINH(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			&vqap->LoopInfo.Header, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A99F0
long Load_LIND(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->LoopInfo.Data, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9A20
// TS: 0x006AD710
// RA2: 0x0077A4C0
// YR: 0x007C12B0
long Load_MFCI(VQAHandleP *vqap)
{
	ChunkHeader   chunk;
	VQAConfig     *config;
	long          size;
	unsigned long count;
	unsigned long iffsize;
	unsigned long i;
	long          rc;

	config = &vqap->Config;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		return (VQAERR_EOF);
	}

	if (chunk.id != ID_MFCH) {
		return (VQAERR_READ);
	}

	iffsize = REVERSE_LONG(chunk.size);

	if (Load_MFCH(vqap, iffsize) != VQAERR_NONE) {
		return (VQAERR_READ);
	}

	count = vqap->MFCInfo.Header.StaticCount;

	if (count > 0) {
		size = count * sizeof(VQAMFCInfo::DATA);
		vqap->MFCInfo.StaticData = (VQAMFCInfo::DATA *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->MFCInfo.StaticData == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->MFCInfo.StaticData, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_MFCD) {
			return (VQAERR_READ);
		}

		size = REVERSE_LONG(chunk.size);

		if (Load_MFCD(vqap, size) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	count = vqap->MFCInfo.Header.Count;

	if (count > 0) {
		size = count * sizeof(VQAMFCInfo::TABLE);
		vqap->MFCInfo.Table = (VQAMFCInfo::TABLE *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->MFCInfo.Table == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->MFCInfo.Table, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_MFCT) {
			return (VQAERR_READ);
		}

		size = REVERSE_LONG(chunk.size);

		if (Load_MFCT(vqap, size) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	count = vqap->MFCInfo.Header.Count;

	if (count > 0) {
		size = count * sizeof(VQAMFCInfo::DATA2);
		vqap->MFCInfo.Data2 = (VQAMFCInfo::DATA2 *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->MFCInfo.Data2 == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->MFCInfo.Data2, size);
		vqap->MemUsed += size;

		for (i = 0; i < count; i++) {
			rc = VQA_MFCIPrepare(vqap, i);

			if (rc != VQAERR_NONE) {
				return (rc);
			}
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9C90
long Load_MFCH(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			&vqap->MFCInfo.Header, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9CC0
long Load_MFCD(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->MFCInfo.StaticData, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9CF0
long Load_MFCT(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->MFCInfo.Table, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9D20
// TS: 0x006ADB90
// RA2: 0x0077A940
// YR: 0x007C1730
#if(MSCI_CHUNKS)
long Load_MSCI(VQAHandleP *vqap)
{
	ChunkHeader   chunk;
	VQAConfig     *config;
	long          size;
	unsigned long count;
	unsigned long iffsize;
	unsigned long i;
	long          rc;

	config = &vqap->Config;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		return (VQAERR_EOF);
	}

	if (chunk.id != ID_MSCH) {
		return (VQAERR_READ);
	}

	iffsize = REVERSE_LONG(chunk.size);

	if (Load_MSCH(vqap, iffsize) != VQAERR_NONE) {
		return (VQAERR_READ);
	}

	count = vqap->MSCInfo.Header.Count;

	if (count > 0) {
		size = count * sizeof(VQAMSCInfo::TABLE);
		vqap->MSCInfo.Table = (VQAMSCInfo::TABLE *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->MSCInfo.Table == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->MSCInfo.Table, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_MSCT) {
			return (VQAERR_READ);
		}

		size = REVERSE_LONG(chunk.size);

		if (Load_MSCT(vqap, size) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	count = vqap->MSCInfo.Header.Count;

	if (count > 0) {
		size = count * sizeof(VQAMSCInfo::DATA2);
		vqap->MSCInfo.Data2 = (VQAMSCInfo::DATA2 *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->MSCInfo.Data2 == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->MSCInfo.Data2, size);
		vqap->MemUsed += size;

		for (i = 0; i < count; i++) {
			rc = VQA_MSCIPrepare(vqap, i);

			if (rc != VQAERR_NONE) {
				return (rc);
			}
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9ED0
long Load_MSCH(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			&vqap->MSCInfo.Header, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A9F00
long Load_MSCT(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->MSCInfo.Table, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}
#endif

// D2K: 0x004AA080
VQABool VQA_MFCISpansLoop(VQAHandleP *vqap, unsigned long chunkid, unsigned long interval)
{
	VQAMFCInfo::DATA  *sdata;
	VQALoopInfo::DATA *ldata;
	unsigned int      sindex;
	unsigned int      lindex;
	unsigned int      scount;
	int               endframes;
	unsigned int      lcount;
	int               startframes;
	unsigned int      frame;

	#if(INIT_LOCALS)
	endframes = 0;
	startframes = 0;
	#endif

	lcount = vqap->LoopInfo.Header.Count;
	ldata = vqap->LoopInfo.Data;
	scount = vqap->MFCInfo.Header.StaticCount;
	sdata = vqap->MFCInfo.StaticData;

	for (lindex = 0; lindex < lcount; lindex++) {
		startframes = -1;

		for (sindex = 0; sindex < scount; sindex++) {
			if (sdata[sindex].ChunkID == chunkid) {
				frame = sdata[sindex].KeyFrame;

				if (frame >= ldata[lindex].StartFrame) {
					if (frame > ldata[lindex].EndFrame) {
						break;
					}

					if (startframes < 0) {
						startframes = frame - ldata[lindex].StartFrame;
						endframes = ldata[lindex].EndFrame - frame;
					} else {
						endframes = ldata[lindex].EndFrame - frame;
					}
				}
			}
		}

		if ((startframes > 0) && (startframes + endframes + 1 < interval)) {
			return (true);
		}
	}

	return (false);
}

// D2K: 0x004AA040
long VQA_MFCICalcCount(VQAHandleP *vqap, unsigned long chunkid, long count, unsigned long interval)
{
	long numchunks;

	if (interval == 0) {
		return (0);
	}

	numchunks = ((count - 1) / interval) + 1;

	if (VQA_MFCISpansLoop(vqap, chunkid, interval)) {
		numchunks++;
	}

	return (numchunks);
}

// D2K: 0x004A9F30
long VQA_MFCIPrepare(VQAHandleP *vqap, unsigned long index)
{
	VQAConfig         *config;
	unsigned long     size;
	VQAMFCInfo::TABLE *table;
	VQAMFCInfo::DATA2 *data2s;
	int               chunksize;
	int               i;
	int               count;

	VQAMFCInfo::DATA2::DATA *data;

	config = &vqap->Config;

	#if(VQALIB_BUILD < VQALIB_BUILD_TS)
	count = config->NumFrameBufs;
	#endif

	table = vqap->MFCInfo.Table;
	data2s = vqap->MFCInfo.Data2;

	chunksize = table[index].Size;

	#if(VQALIB_BUILD < VQALIB_BUILD_TS)
	count = VQA_MFCICalcCount(vqap, table[index].ChunkID, count, table[index].Interval);
	#else
	count = VQA_MFCICalcCount(vqap, table[index].ChunkID, config->NumFrameBufs, table[index].Interval);
	#endif

	if (count > 0) {
		data2s[index].Count = count;
		data2s[index].WriteIndex = 0;

		size = sizeof(data2s[index]) * count;
		data = (VQAMFCInfo::DATA2::DATA *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
				NULL, size);

		if (data == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, data, size);
		vqap->MemUsed += size;

		data2s[index].Data = data;

		size = count * PADSIZE(chunksize);
		unsigned char *entries = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, NULL, size);

		if (entries == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, entries, size);
		vqap->MemUsed += size;

		for (i = 0; i < count; i++) {
			data2s[index].Data[i].Buffer = entries;
			data2s[index].Data[i].Frame = -1;
			entries += chunksize;
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA150
#if(MSCI_CHUNKS)
long VQA_MSCIPrepare(VQAHandleP *vqap, unsigned long index)
{
	VQAConfig         *config;
	unsigned long     size;
	int               count;
	VQAMSCInfo        *info;
	VQAMSCInfo::DATA2 *data2s;
	VQAMSCInfo::TABLE *table;
	int               chunksize;
	unsigned char     *entries;
	int               i;

	VQAMSCInfo::DATA2::DATA *data;

	config = &vqap->Config;
	count = config->NumFrameBufs;

	info = &vqap->MSCInfo;
	data2s = info->Data2;
	table = vqap->MSCInfo.Table;

	chunksize = table[index].Size;

	if (count > 0) {
		data2s[index].Count = count;
		data2s[index].WriteIndex = 0;

		size = sizeof(data2s[index]) * count;
		data = (VQAMSCInfo::DATA2::DATA *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
				NULL, size);

		if (data == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, data, size);
		vqap->MemUsed += size;

		data2s[index].Data = data;

		size = PADSIZE(chunksize) * count;
		entries = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL, size);

		if (entries == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, entries, size);
		vqap->MemUsed += size;

		for (i = 0; i < count; i++) {
			data2s[index].Data[i].Buffer = entries;
			data2s[index].Data[i].Frame = -1;
			entries += chunksize;
		}
	}

	return (VQAERR_NONE);
}
#endif

// D2K: 0x004AA860
long VQA_GetCodebookSize(VQAHandleP *vqap, long framenum)
{
	bool                  found;
	VQACodebookInfo::DATA *data;
	int                   count;
	int                   i;
	int                   index;

	data = vqap->CodebookInfo.Data;
	count = vqap->CodebookInfo.Header.Count;
	found = false;

	for (i = 0; i < count; i++) {
		if (data[i].Frame > framenum) {
			index = i;
			found = true;
			break;
		}
	}

	if (found == false) {
		return (0);
	}

	return (data[index].Size);
}

// D2K: 0x004AA240
// TS: 0x006ADE50
// RA2: 0x0077AC00
// YR: 0x007C19F0
long VQA_GetCodebookFrameRange(VQAHandleP *vqap, long framenum, long *start, long *end)
{
	VQACodebookInfo::DATA *data;
	int                   count;
	unsigned int          startindex;
	unsigned int          endindex;
	long                  nextframe;
	long                  frame;
	int                   index;
	bool                  found;
	int                   i;

	data = vqap->CodebookInfo.Data;
	count = vqap->CodebookInfo.Header.Count;
	index = 0;
	found = false;

	for (i = 1; i < count; i++) {
		nextframe = data[i].Frame;
		frame = data[i - 1].Frame;

		if (framenum >= frame) {
			if (framenum < nextframe) {
				found = true;
				break;
			}
		}

		index++;
	}

	if (!found) {
		index = count - 1;
	}

	if (index == 0) {
		startindex = 0;
		endindex = 0;
	} else {
		startindex = index - 1;
		endindex = index;
	}

	if (start != NULL) {
		*start = data[startindex].Frame;
	}

	if (end != NULL) {
		*end = data[endindex].Frame - 1;
	}

	return (index);
}

// D2K: 0x004AA2D0
// TS: 0x006ADED0
// RA2: 0x0077AC80
// YR: 0x007C1A70
long Load_CINF(VQAHandleP *vqap)
{
	int           groupsize;
	long          size;
	unsigned long iffsize;
	ChunkHeader   chunk;
	VQAConfig     *config;

	config = &vqap->Config;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		return (VQAERR_EOF);
	}

	if (chunk.id != ID_CINH) {
		return (VQAERR_READ);
	}

	iffsize = REVERSE_LONG(chunk.size);

	if (Load_CINH(vqap, iffsize) != VQAERR_NONE) {
		return (VQAERR_READ);
	}

	groupsize = vqap->Header.Groupsize;

	if ((groupsize == 0) && (vqap->CodebookInfo.Header.Count > 0)) {
		size = vqap->CodebookInfo.Header.Count * sizeof(VQACodebookInfo::DATA);
		vqap->CodebookInfo.Data = (VQACodebookInfo::DATA *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->CodebookInfo.Data == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->CodebookInfo.Data, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_CIND) {
			return (VQAERR_READ);
		}

		iffsize = REVERSE_LONG(chunk.size);

		if (Load_CIND(vqap, iffsize) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA430
long Load_CINH(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			&vqap->CodebookInfo.Header, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA460
long Load_CIND(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->CodebookInfo.Data, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA490
// TS: 0x006AE040
// RA2: 0x0077ADF0
// YR: 0x007C1BE0
long Load_PINF(VQAHandleP *vqap)
{
	unsigned long iffsize;
	ChunkHeader   chunk;
	VQAConfig     *config;
	long          size;

	config = &vqap->Config;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		return (VQAERR_EOF);
	}

	if (chunk.id != ID_PINH) {
		return (VQAERR_READ);
	}

	iffsize = REVERSE_LONG(chunk.size);

	if (Load_PINH(vqap, iffsize) != VQAERR_NONE) {
		return (VQAERR_READ);
	}

	if (vqap->PaletteInfo.Header.Count > 0) {
		size = vqap->PaletteInfo.Header.Count * sizeof(VQAPaletteInfo::DATA);
		vqap->PaletteInfo.Data = (VQAPaletteInfo::DATA *)config->MemoryHandler((VQAHandle *)vqap,
				VQAMEM_ALLOC, 0, size);

		if (vqap->PaletteInfo.Data == NULL) {
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->PaletteInfo.Data, size);
		vqap->MemUsed += size;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			return (VQAERR_EOF);
		}

		if (chunk.id != ID_PIND) {
			return (VQAERR_READ);
		}

		iffsize = REVERSE_LONG(chunk.size);

		if (Load_PIND(vqap, iffsize) != VQAERR_NONE) {
			return (VQAERR_READ);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA5E0
long Load_PINH(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			&vqap->PaletteInfo.Header, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA610
long Load_PIND(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			vqap->PaletteInfo.Data, PADSIZE(iffsize))) {
		return (VQAERR_READ);
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA640
// TS: 0x006AE1A0
// RA2: 0x0077AF50
// YR: 0x007C1D40
long Load_FINF(VQAHandleP *vqap, unsigned long iffsize)
{
	if (vqap->Foff != NULL) {
		if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, vqap->Foff, PADSIZE(iffsize))) {

			return (VQAERR_READ);
		}
	} else {
		if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
				(void *)SEEK_CUR, PADSIZE(iffsize))) {
			return (VQAERR_SEEK);
		}
	}

	return (VQAERR_NONE);
}

#if 0

static long Load_VQHD(VQAHandleP *vqap, unsigned long iffsize)
{

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, &vqap->Header, PADSIZE(iffsize))) {

		return (VQAERR_READ);
	}

	VQA_Configure_Drawer(vqap);

	return (0);
}
#endif

// D2K: 0x004AA690
long Load_CBF0(VQAHandleP *vqap, unsigned long iffsize)
{
	VQALoader *loader;
	VQACBNode *curcb;

	loader = &vqap->Loader;
	curcb = loader->CurCB;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, curcb->Buffer, PADSIZE(iffsize))) {

		return (VQAERR_READ);
	}

	loader->NumPartialCB = 0;

	curcb->Flags = 0;
	curcb->CBOffset = 0;
	curcb->CodebookSize = iffsize;
	curcb->Flags |= VQACBF_CBFULL;

	loader->FullCB = curcb;
	loader->CurCB = curcb->Next;

	return (VQAERR_NONE);
}

// D2K: 0x004AA6F0
// TS: 0x006AE1F0
// RA2: 0x0077AFA0
// YR: 0x007C1D90
long Load_CBFZ(VQAHandleP *vqap, unsigned long iffsize)
{
	VQALoader     *loader;
	VQACBNode     *curcb;
	void          *buffer;
	unsigned long padsize;
	unsigned long lcwoffset;

	loader = &vqap->Loader;
	curcb = loader->CurCB;
	padsize = PADSIZE(iffsize);

	lcwoffset = vqap->Max_CB_Size - padsize;
	buffer = curcb->Buffer + lcwoffset;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, buffer, padsize)) {
		return (VQAERR_READ);
	}

	loader->NumPartialCB = 0;

	curcb->Flags = 0;

	curcb->Flags |= VQACBF_CBFULL|VQACBF_CBCOMP;
	curcb->CBOffset = lcwoffset;

	loader->FullCB = curcb;
	loader->CurCB = curcb->Next;

	#if(BUFFER_SPARE_BYTES)
	if (vqap->Header.Version < VQAHD_VER3) {
		((unsigned char *)buffer)[iffsize + 1] = 0x80;
	}
	#endif

	return (VQAERR_NONE);
}

// D2K: 0x004AA770
// TS: 0x006AE270
// RA2: 0x0077B020
// YR: 0x007C1E10
long Load_CBP0(VQAHandleP *vqap, unsigned long iffsize)
{
	VQALoader *loader;
	VQACBNode *curcb;
	VQAHeader *header;
	void      *buffer;
	int       complete;

	loader = &vqap->Loader;
	curcb = loader->CurCB;
	header = &vqap->Header;

	if ((header->Groupsize == 0) && (loader->PartialCBSize == 0)) {
		loader->CBSize = VQA_GetCodebookSize(vqap, loader->CurFrameNum);
	}

	buffer = curcb->Buffer + loader->PartialCBSize;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, buffer, PADSIZE(iffsize))) {

		return (VQAERR_READ);
	}

	loader->PartialCBSize += iffsize;
	loader->NumPartialCB++;
	complete = false;

	if (header->Groupsize != 0) {
		if (loader->NumPartialCB == vqap->Header.Groupsize) {
			complete = true;
		}
	} else {
		if (loader->PartialCBSize == loader->CBSize) {
			complete = true;
		} else {
			if (loader->PartialCBSize > loader->CBSize) {
				return (VQAERR_READ);
			}
		}
	}

	if (complete) {
		curcb->CodebookSize = loader->PartialCBSize;

		loader->NumPartialCB = 0;
		loader->PartialCBSize = 0;

		curcb->Flags = 0;

		curcb->CBOffset = 0;

		curcb->Flags |= VQACBF_CBFULL;

		loader->FullCB = curcb;
		loader->CurCB = curcb->Next;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA8B0
// TS: 0x006AE390
// RA2: 0x0077B140
// YR: 0x007C1F30
long Load_CBPZ(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAConfig     *config;
	VQACBNode     *curcb;
	void          *buffer;
	long          groupsize;
	unsigned long padsize;
	VQALoader     *loader;
	VQAHeader     *header;
	int           complete;

	config = &vqap->Config;
	header = &vqap->Header;
	loader = &vqap->Loader;
	curcb = loader->CurCB;
	padsize = PADSIZE(iffsize);
	groupsize = header->Groupsize;

	if (loader->PartialCBSize == 0) {
		if (groupsize != 0) {
			loader->CBSize = padsize * groupsize;
			loader->CBSize += PADSIZE(groupsize);
		} else {
			loader->CBSize = VQA_GetCodebookSize(vqap, loader->CurFrameNum);
		}

		if (!(vqap->AltBufferFlags & VQAABUFF_ALTCB)) {
			curcb->CBOffset = vqap->Max_CB_Size - loader->CBSize;
		} else {
			curcb->CBOffset = 0;
		}
	}

	buffer = ((curcb->Buffer + curcb->CBOffset) + loader->PartialCBSize);

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, buffer, padsize)) {
		return (VQAERR_READ);
	}

	loader->PartialCBSize += iffsize;
	loader->NumPartialCB++;
	complete = false;

	if (groupsize != 0) {
		if (loader->NumPartialCB == groupsize) {
			complete = true;
		}
	} else {
		if (loader->PartialCBSize == loader->CBSize) {
			complete = true;
		} else {
			if (loader->PartialCBSize > loader->CBSize) {
				return (VQAERR_READ);
			}
		}
	}

	if (complete) {
		loader->NumPartialCB = 0;
		loader->PartialCBSize = 0;

		curcb->Flags = 0;

		curcb->Flags |= VQACBF_CBFULL|VQACBF_CBCOMP;

		loader->FullCB = curcb;
		loader->CurCB = curcb->Next;

		#if(BUFFER_SPARE_BYTES)
		if (vqap->Header.Version < VQAHD_VER3) {
			curcb->Buffer[loader->CBSize + curcb->CBOffset + 1] = 0x80;
		}
		#endif
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AA9E0
long Load_CPL0(VQAHandleP *vqap, unsigned long iffsize)
{
	VQADrawer    *drawer;
	VQAFrameNode *curframe;

	drawer = &vqap->Drawer;
	curframe = vqap->Loader.CurFrame;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			curframe->Palette, PADSIZE(iffsize))) {

		return (VQAERR_READ);
	}

	curframe->Flags &= ~VQAFRMF_PALCOMP;
	curframe->PalOffset = 0;
	curframe->PaletteSize = iffsize;

	if (vqap->PaletteInfo.Header.Count == 1) {
		memcpy(drawer->Palette_24, curframe->Palette, curframe->PaletteSize);
		drawer->CurPalSize = curframe->PaletteSize;
		drawer->Flags |= VQADRWF_SETPAL;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AAA70
// TS: 0x006AE510
// RA2: 0x0077B2C0
// YR: 0x007C20B0
long Load_CPLZ(VQAHandleP *vqap, unsigned long iffsize)
{
	VQADrawer     *drawer;
	VQAFrameNode  *curframe;
	void          *buffer;
	unsigned long padsize;
	unsigned long lcwoffset;

	curframe = vqap->Loader.CurFrame;
	padsize = PADSIZE(iffsize);
	drawer = &vqap->Drawer;

	lcwoffset = vqap->Max_Pal_Size - padsize;
	buffer = curframe->Palette + lcwoffset;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, buffer, padsize)) {
		return (VQAERR_READ);
	}

	curframe->Flags |= VQAFRMF_PALCOMP;
	curframe->PalOffset = lcwoffset;
	curframe->PaletteSize = iffsize;

	#if(BUFFER_SPARE_BYTES)
	if (vqap->Header.Version < VQAHD_VER3) {
		((unsigned char *)buffer)[iffsize + 1] = 0x80;
	}
	#endif

	if (vqap->PaletteInfo.Header.Count == 1) {
		curframe->PaletteSize = VQA_LCW_Uncompress((char *)(curframe->Palette + curframe->PalOffset),
				(char *)curframe->Palette, vqap->Max_Pal_Size);
		curframe->Flags &= ~VQAFRMF_PALCOMP;
		memcpy(drawer->Palette_24, curframe->Palette, curframe->PaletteSize);
		drawer->CurPalSize = curframe->PaletteSize;
		drawer->Flags |= VQADRWF_SETPAL;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AAB40
long Load_VPT0(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAFrameNode *curframe;

	curframe = vqap->Loader.CurFrame;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ,
			curframe->Pointers, PADSIZE(iffsize))) {

		return (VQAERR_READ);
	}

	curframe->Flags &= ~VQAFRMF_PTRCOMP;
	curframe->PtrOffset = 0;

	return (VQAERR_NONE);
}

// D2K: 0x004AAB80
long Load_VPTZ(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAFrameNode  *curframe;
	void          *buffer;
	unsigned long padsize;
	unsigned long lcwoffset;

	#if(VQALIB_BUILD < VQALIB_BUILD_TS)
	curframe = vqap->Loader.CurFrame;
	padsize = PADSIZE(iffsize);
	#else
	padsize = PADSIZE(iffsize);
	curframe = vqap->Loader.CurFrame;
	#endif
	lcwoffset = vqap->Max_Ptr_Size - padsize;

	buffer = curframe->Pointers + lcwoffset;

	if (vqap->Config.StreamHandler((VQAHandle *)vqap, VQACMD_READ, buffer, padsize)) {
		return (VQAERR_READ);
	}

	curframe->Flags |= VQAFRMF_PTRCOMP;
	curframe->PtrOffset = lcwoffset;

	#if(BUFFER_SPARE_BYTES)
	if (vqap->Header.Version < VQAHD_VER3) {
		((unsigned char *)buffer)[iffsize + 1] = 0x80;
	}
	#endif

	return (VQAERR_NONE);
}

#if(VQAAUDIO_ON)

// D2K: 0x004AABF0
// TS: 0x006AE5E0
// RA2: 0x0077B390
// YR: 0x007C2180
long Load_SND0(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAAudio      *audio;
	VQAConfig     *config;
	unsigned long padsize;
	unsigned long i;

	audio = &vqap->Audio;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	#if(VQAVOC_ON && VQAAUDIO_ON)
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (vqap->vocfh != -1) || (audio->Buffer == NULL)) {
	#else
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (audio->Buffer == NULL)) {
	#endif

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK, (void *)SEEK_CUR, padsize)) {
			return (VQAERR_SEEK);
		} else {
			return (VQAERR_NONE);
		}
	}

	if ((padsize > audio->TempBufSize) && (audio->AudBufPos == 0)) {
		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, audio->Buffer, padsize)) {

			return (VQAERR_READ);
		}

		audio->AudBufPos += iffsize;

		for (i = 0; i < (iffsize / config->HMIBufSize); i++) {
			audio->IsLoaded[i] = 1;
		}

		return (VQAERR_NONE);
	} else {

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, audio->TempBuf, padsize)) {

			return (VQAERR_READ);
		}
	}

	audio->TempBufLen = iffsize;

	return (VQAERR_NONE);
}

// D2K: 0x004AACD0
// TS: 0x006AE6B0
// RA2: 0x0077B460
// YR: 0x007C2250
long Load_SND1(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAAudio      *audio;
	VQAConfig     *config;
	unsigned char *loadbuf;
	unsigned long padsize;
	ZAPHeader     zap;
	long          i;

	audio = &vqap->Audio;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	#if(VQAVOC_ON && VQAAUDIO_ON)
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (vqap->vocfh != -1) || (audio->Buffer == NULL)) {
	#else
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (audio->Buffer == NULL)) {
	#endif

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK, (void *)SEEK_CUR, padsize)) {
			return (VQAERR_SEEK);
		} else {
			return (VQAERR_NONE);
		}
	}

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &zap, sizeof(ZAPHeader))) {

		return (VQAERR_READ);
	}

	padsize -= sizeof(ZAPHeader);

	if ((zap.UnCompSize > audio->TempBufSize) && (audio->AudBufPos == 0)) {

		if (zap.UnCompSize == zap.CompSize) {
			if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, audio->Buffer, padsize)) {

				return (VQAERR_READ);
			}
		} else {

			loadbuf = (audio->Buffer + config->AudioBufSize) - padsize;

			if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, loadbuf, padsize)) {

				return (VQAERR_READ);
			}

			AudioUnzap(loadbuf, audio->Buffer, zap.UnCompSize);
		}

		audio->AudBufPos += zap.UnCompSize;

		for (i = 0; i < (zap.UnCompSize / config->HMIBufSize); i++) {
			audio->IsLoaded[i] = 1;
		}

		return (VQAERR_NONE);
	}

	if (zap.UnCompSize == zap.CompSize) {

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, audio->TempBuf, padsize)) {

			return (VQAERR_READ);
		}
	} else {

		loadbuf = ((audio->TempBuf + audio->TempBufSize) - padsize);

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, loadbuf, padsize)) {
			return (VQAERR_READ);
		}

		AudioUnzap(loadbuf, audio->TempBuf, zap.UnCompSize);
	}

	audio->TempBufLen = zap.UnCompSize;

	return (VQAERR_NONE);
}

// D2K: 0x004AAE90
// TS: 0x006AE870
// RA2: 0x0077B620
// YR: 0x007C2410
long Load_SND2(VQAHandleP *vqap, unsigned long iffsize)
{
	VQAAudio      *audio;
	VQAConfig     *config;
	unsigned char *loadbuf;
	unsigned long padsize;
	unsigned long uncomp_size;
	long          i;

	audio = &vqap->Audio;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	#if(VQAVOC_ON && VQAAUDIO_ON)
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (vqap->vocfh != -1) || (audio->Buffer == NULL)) {
	#else
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (audio->Buffer == NULL)) {
	#endif

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK, (void *)SEEK_CUR, padsize)) {
			return (VQAERR_SEEK);
		} else {
			return (VQAERR_NONE);
		}
	}

	uncomp_size = iffsize * (vqap->BitsPerSample / 4);

	if ((uncomp_size > audio->TempBufSize) && (audio->AudBufPos == 0)) {

		loadbuf = (audio->Buffer + config->AudioBufSize) - padsize;

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, loadbuf, padsize)) {
			return (VQAERR_READ);
		}

		#if(ADPCM_STEREO)
		VQA_sosCODECDecompressData(loadbuf, (char *)audio->Buffer, vqap->BitsPerSample,
				vqap->Channels, uncomp_size, &audio->ADPCM_Info);
		#else
		audio->ADPCM_Info.lpSource = (char *)loadbuf;
		audio->ADPCM_Info.lpDest = (char *)audio->Buffer;
		VQA_sosCODECDecompressData(&audio->ADPCM_Info, uncomp_size);
		#endif

		#if(AUDIO_PRELOAD_EXACT)
		if (audio->BufferOffset) {
			uncomp_size -= audio->BufferOffset;
			memcpy(audio->Buffer, audio->Buffer + audio->BufferOffset, uncomp_size);
			audio->BufferOffset = 0;
		}
		#endif

		audio->AudBufPos += uncomp_size;

		for (i = 0; i < (uncomp_size / config->HMIBufSize); i++) {
			audio->IsLoaded[i] = true;
		}

		return (VQAERR_NONE);
	}

	loadbuf = ((audio->TempBuf + audio->TempBufSize) - padsize);

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, loadbuf, padsize)) {
		return (VQAERR_READ);
	}

	#if(ADPCM_STEREO)
	VQA_sosCODECDecompressData(loadbuf, (char *)audio->TempBuf, vqap->BitsPerSample, vqap->Channels,
			uncomp_size, &audio->ADPCM_Info);
	#else
	audio->ADPCM_Info.lpSource = (char *)loadbuf;
	audio->ADPCM_Info.lpDest = (char *)audio->TempBuf;
	VQA_sosCODECDecompressData(&audio->ADPCM_Info, uncomp_size);
	#endif

	audio->TempBufLen = uncomp_size;

	return (VQAERR_NONE);
}

// D2K: 0x004AB010
long Load_SN2J(VQAHandleP *vqap, unsigned long iffsize)
{
	unsigned long padsize;
	VQAConfig     *config;
	VQAAudio      *audio;

	#pragma pack(push,1)
	struct SNJ2Struct {
		unsigned short wIndex;
		unsigned int   dwPredicted;
		#if(ADPCM_STEREO)
		unsigned short wIndex2;
		unsigned int   dwPredicted2;
		#endif
	} data;
	#pragma pack(pop)

	audio = &vqap->Audio;
	config = &vqap->Config;
	padsize = PADSIZE(iffsize);

	#if(VQAVOC_ON && VQAAUDIO_ON)
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (vqap->vocfh != -1) || (audio->Buffer == NULL)) {
	#else
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0)
			|| (audio->Buffer == NULL)) {
	#endif

		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK, (void *)SEEK_CUR, padsize)) {
			return (VQAERR_SEEK);
		}

		return (VQAERR_NONE);
	}

	#if(ADPCM_STEREO)
	if (padsize <= sizeof(data)) {
	#else
	if (padsize == sizeof(data)) {
	#endif
		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &data, padsize)) {
			return (VQAERR_READ);
		}
	} else {
		return (VQAERR_READ);
	}

	#if(ADPCM_STEREO)
	audio->ADPCM_Info.dwPredicted = data.dwPredicted;
	audio->ADPCM_Info.wIndex = data.wIndex;

	if (vqap->Channels == 2) {
		audio->ADPCM_Info.dwPredicted2 = data.dwPredicted2;
		audio->ADPCM_Info.wIndex2 = data.wIndex2;
	}
	#else
	sosCODECInitStream_VQASNJ(&audio->ADPCM_Info, data.wIndex, data.dwPredicted);
	#endif

	return (VQAERR_NONE);
}
#endif
