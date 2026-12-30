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

#include <stdio.h>
#include <string.h>
#include "unvq.h"
#include "vqaplayp.h"
#include "cmp.h"
#include "vqapalette.h"
#include "video.h"

static long Select_Frame(VQAHandleP *vqap);
static void Prepare_Frame(VQAHandleP *vqap);

static long DrawFrame_MCGABuf(VQAHandle *vqa);
static long PageFlip_MCGABuf(VQAHandle *vqa);
static long DrawFrame_MCGA(VQAHandle *vqa);
static long PageFlip_MCGA(VQAHandle *vqa);

static long PageFlip_Nop(VQAHandle *vqa);

static long VQA_SetCurrentFrameAsLast(VQAHandleP *vqap);
static void VQA_SetPreviousFrameNode(VQAHandleP *vqap);
static long VQA_CalcFramesSinceDrawn(VQAHandleP *vqap);

#if(COMPUTE_DESIRED_OPT)
static long VQA_ComputeDesiredFrame(VQAHandleP *vqap, VQAConfig *config, VQADrawer *drawer,
		VQAFrameNode *frame, unsigned long time);
#else
static long VQA_ComputeDesiredFrame(VQAHandleP *vqap, VQAConfig *config,
		VQADrawer *drawer, VQAFrameNode *frame);
#endif

// D2K: 0x004AB0B0
// TS: 0x006AAAC0
// RA2: 0x00777870
// YR: 0x007BE660
long VQA_ResetLastFrameNum(VQAHandle *vqa)
{
	VQADrawer *drawer;

	drawer = &((VQAHandleP *)vqa)->Drawer;

	drawer->LastFrameNum = -1;

	return (VQAERR_NONE);
}

// D2K: 0x004AB0C0
// TS: 0x006AAAD0
// RA2: 0x00777880
// YR: 0x007BE670
long VQA_Configure_Drawer(VQAHandleP *vqap)
{
	VQAConfig *config;
	VQAHeader *header;
	VQADrawer *drawer;
	long      origin;
	long      blkdim;

	drawer = &vqap->Drawer;
	header = &vqap->Header;

	drawer->BlocksPerRow = header->ImageWidth / header->BlockWidth;
	drawer->NumRows = header->ImageHeight / header->BlockHeight;
	drawer->NumBlocks = drawer->BlocksPerRow * drawer->NumRows;
	blkdim = BLOCK_DIM(header->BlockWidth, header->BlockHeight);

	vqap->UnVQ1 = UnVQ_Nop;
	vqap->UnVQ2 = UnVQ_Nop;
	vqap->Page_Flip = PageFlip_Nop;

	origin = (vqap->Config.DrawFlags & VQACFGF_ORIGIN);

	if (!(vqap->Config.DrawFlags & VQACFGF_BUFFER)) {
		vqap->Draw_Frame = DrawFrame_MCGA;
		vqap->Page_Flip = PageFlip_MCGA;
	} else {
		vqap->Draw_Frame = DrawFrame_MCGABuf;
		vqap->Page_Flip = PageFlip_MCGABuf;
	}

	switch (blkdim) {
		case BLOCK_4X2:
			#if(BLOCK_4X2_HICOLOR)
			switch (header->ColorMode) {
				case 0:
			#endif
					vqap->UnVQ1 = UnVQ_4x2;

					if (header->Flags & VQAHDF_TRANS) {
						if (vqap->Config.DrawFlags & VQACFGF_NOTRANS) {
							vqap->UnVQ2 = UnVQ2_C0_4x2_KEY;
						} else {
							vqap->UnVQ2 = UnVQ2_C0_4x2_TRANS;
						}
					}
					break;

				#if(BLOCK_4X2_HICOLOR)
				case 4:
					vqap->UnVQ1 = UnVQ1_C4_4x2;
					vqap->UnVQ2 = UnVQ2_C4_4x2;
					break;
			}
			break;
				#endif

		case BLOCK_4X4:
			switch (header->ColorMode) {
				case 4:
					vqap->UnVQ1 = UnVQ1_C4_4x4;
					vqap->UnVQ2 = UnVQ2_C4_4x4;
					break;

				case 1:
					vqap->UnVQ1 = UnVQ1_C1_4x4;
					vqap->UnVQ2 = UnVQ2_C1_4x4;
					break;

				case 0:
					vqap->UnVQ1 = UnVQ_4x4;

					if (header->Flags & VQAHDF_TRANS) {
						if (vqap->Config.DrawFlags & VQACFGF_NOTRANS) {
							vqap->UnVQ2 = UnVQ2_C0_4x4_KEY;
						} else if (vqap->Config.DrawFlags & VQACFGF_HALFSIZE) {
							vqap->UnVQ2 = UnVQ2_C0_4x4_TRANS_HALF;
						} else {
							vqap->UnVQ2 = UnVQ2_C0_4x4_TRANS;
						}
					} else {
						if (vqap->Config.DrawFlags & VQACFGF_HALFSIZE) {
							vqap->UnVQ1 = UnVQ_4x4_HALF;
						}
					}
					break;
			}
			break;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AB4F0
// TS: 0x006AAEE0
// RA2: 0x00777C90
// YR: 0x007BEA80
static long Select_Frame(VQAHandleP *vqap)
{
	VQAFrameNode *curframe;
	VQADrawer    *drawer;
	long         maxskip;
	VQAConfig    *config;
	long         endtime;
	long         desiredframe;

	unsigned long curtime;

	config = &vqap->Config;
	drawer = &vqap->Drawer;
	curframe = drawer->CurFrame;

	if ((curframe->Flags & VQAFRMF_LOADED) == 0) {
		drawer->WaitsOnLoader++;

		if ((drawer->Flags & VQADRWF_REPAINT) && !(vqap->Flags & VQADATF_LDONE)) {

			VQA_SetPreviousFrameNode(vqap);
			#if(PAUSED_REPAINT)
			if (drawer->Flags & VQADRWF_FORCEDRAW) {
				drawer->Flags |= VQADRWF_HOLD;
				curframe->Flags |= VQAFRMF_HOLD;
			}
			#endif
			return (VQAERR_NONE);
		} else {
			return (VQAERR_NOBUFFER);
		}
	}

	#if(PAUSED_REPAINT)
	if (drawer->Flags & VQADRWF_FORCEDRAW) {
		VQA_SetCurrentFrameAsLast(vqap);
		drawer->Flags |= VQADRWF_HOLD;
		curframe->Flags |= VQAFRMF_HOLD;
		return (VQAERR_NONE);
	}
	#endif

	if (config->OptionFlags & VQAOPTF_STEP) {
		drawer->LastFrameNum = curframe->FrameNum;
		#if(RESYNC_TIMER)
		curtime = ((curframe->FrameNum * VQA_TIMETICKS) / config->DrawRate);
		VQA_SetTimer(vqap, curtime);
		#endif
		return (VQAERR_NONE);
	}

	curtime = VQA_GetTime(vqap);

//	desiredframe = ((curtime * config->FrameRate) / VQA_TIMETICKS);

	endtime = 0;

	if (!(drawer->Flags & VQADRWF_STEP)) {
		endtime = ((drawer->LastFrameNum + 1) * VQA_TIMETICKS) / config->DrawRate;
	} else {
		endtime = ((drawer->LastFrameNum + 2) * VQA_TIMETICKS) / config->DrawRate;
	}

	if ((long)curtime < endtime) {
		if (drawer->Flags & VQADRWF_REPAINT) {

			#if(COMPUTE_DESIRED_OPT)
			if ((VQA_ComputeDesiredFrame(vqap, config, drawer, curframe, curtime) == drawer->LastFrameNum)
					&& (curframe->Flags & VQAFRMF_HOLD)) {
			#else
			if ((VQA_ComputeDesiredFrame(vqap, config, drawer, curframe) == drawer->LastFrameNum)
					&& (curframe->Flags & VQAFRMF_HOLD)) {
			#endif

				drawer->LastFrameNum = curframe->FrameNum;
				return (VQAERR_NONE);
			} else {
				drawer->LastFrameNum = curframe->FrameNum;
				drawer->Flags |= VQADRWF_HOLD;
				curframe->Flags |= VQAFRMF_HOLD;
				return (VQAERR_NONE);
			}
		} else {
			return (VQAERR_NOT_TIME);
		}
	}

	#if(COMPUTE_DESIRED_OPT)
	desiredframe = VQA_ComputeDesiredFrame(vqap, config, drawer, curframe, curtime);
	#else
	desiredframe = VQA_ComputeDesiredFrame(vqap, config, drawer, curframe);
	#endif

	#if(VQAMONO_ON)
	drawer->DesiredFrame = desiredframe;
	#endif

	if (config->DrawFlags & VQACFGF_NOSKIP) {
		return (VQA_SetCurrentFrameAsLast(vqap));
	}

	maxskip = (config->FrameRate / 3) - 1;

	if (maxskip < 0) {
		maxskip = 0;
	}

	while (curframe->FrameNum != desiredframe) {

		if (curframe->Flags & VQAFRMF_KEY) {
			break;
		}

		if (VQA_CalcFramesSinceDrawn(vqap) > maxskip) {
			break;
		}

		if (curframe->Flags & VQAFRMF_PALETTE) {

			if (curframe->Flags & VQAFRMF_PALCOMP) {
				curframe->PaletteSize = VQA_LCW_Uncompress((char *)curframe->Palette
						+ curframe->PalOffset, (char *)curframe->Palette,
						vqap->Max_Pal_Size);

				curframe->Flags &= ~VQAFRMF_PALCOMP;
			}

			memcpy(drawer->Palette_24, curframe->Palette, curframe->PaletteSize);
			drawer->CurPalSize = curframe->PaletteSize;
			drawer->Flags |= VQADRWF_SETPAL;
		}

		if (config->EventHandler != NULL) {
			if (curframe->Flags & VQAFRMF_LOOPED) {
				config->EventHandler((VQAHandle *)vqap, VQAEVENT_LOOPED,
						(void *)curframe->FrameNum, vqap->LoopID);

				curframe->Flags &= ~VQAFRMF_LOOPED;
			}

			if (curframe->Flags & VQAFRMF_LOOPJMP) {
				config->EventHandler((VQAHandle *)vqap, VQAEVENT_LOOPJUMP,
						(void *)curframe->FrameNum, vqap->LoopID);

				curframe->Flags &= ~VQAFRMF_LOOPJMP;
			}

			if (curframe->Flags & VQAFRMF_CHUNKS) {
				VQA_DispatchFrameChunks(vqap, curframe->FrameNum);

				curframe->Flags &= ~VQAFRMF_CHUNKS;
			}
		}

		if (config->DrawerCallback != NULL) {
			if ((config->DrawerCallback(NULL, curframe->FrameNum)) != 0) {
				return (VQAERR_EOF);
			}
		}

		curframe->PrevFlags = curframe->Flags;
		curframe->Flags = 0L;
		curframe = curframe->Next;
		drawer->CurFrame = curframe;
		vqap->SkippedFrames++;

		if (!(curframe->Flags & VQAFRMF_LOADED)) {
			drawer->WaitsOnLoader++;

			if ((drawer->Flags & VQADRWF_REPAINT) && !(vqap->Flags & VQADATF_LDONE)) {

				VQA_SetPreviousFrameNode(vqap);
				return (VQAERR_NONE);
			}

			return (VQAERR_NOBUFFER);
		}
	}

	return (VQA_SetCurrentFrameAsLast(vqap));
}

// D2K: 0x004AB290
// TS: 0x006AAC90
// RA2: 0x00777A40
// YR: 0x007BE830
void VQA_DispatchFrameChunks(VQAHandleP *vqap, long frame)
{
	VQAConfig               *config;
	unsigned long           count1;
	unsigned long           i;
	VQAMFCInfo::DATA2::DATA *data;
	unsigned long           count2;
	unsigned long           chunkid;
	unsigned long           j;

	#if(MSCI_CHUNKS)
	VQAMSCInfo::DATA2::DATA *mscdata;
	#endif

	config = &vqap->Config;
	count1 = vqap->MFCInfo.Header.Count;

	for (i = 0; i < count1; i++) {
		chunkid = vqap->MFCInfo.Table[i].ChunkID;
		data = vqap->MFCInfo.Data2[i].Data;
		count2 = vqap->MFCInfo.Data2[i].Count;

		for (j = 0; j < count2; j++) {
			if (data[j].Frame == frame) {
				config->EventHandler((VQAHandle *)vqap, chunkid, data[j].Buffer, data[j].Size);
			}
		}
	}

	#if(MSCI_CHUNKS)
	count1 = vqap->MSCInfo.Header.Count;

	for (i = 0; i < count1; i++) {
		chunkid = vqap->MSCInfo.Table[i].ChunkID;
		mscdata = vqap->MSCInfo.Data2[i].Data;
		count2 = vqap->MSCInfo.Data2[i].Count;

		for (j = 0; j < count2; j++) {
			if (mscdata[j].Frame == frame) {
				config->EventHandler((VQAHandle *)vqap, chunkid, mscdata[j].Buffer, mscdata[j].Size);
			}
		}
	}
	#endif
}

// D2K: 0x004AB820
// TS: 0x006AB280
// RA2: 0x00778030
// YR: 0x007BEE20
#if(COMPUTE_DESIRED_OPT)
static long VQA_ComputeDesiredFrame(VQAHandleP *vqap, VQAConfig *config, VQADrawer *drawer,
		VQAFrameNode *frame, unsigned long time)
#else
static long VQA_ComputeDesiredFrame(VQAHandleP *vqap, VQAConfig *config,
		VQADrawer *drawer, VQAFrameNode *frame)
#endif
{
	VQAHeader *header;
	long      frame_rate;
	long      frame_num;
	long      result;
	long      loop_end;
	int       t;
	VQABool   crossed_loop;

	header = &vqap->Header;

	frame_rate = config->FrameRate;
	frame_num = frame->FrameNum;

	#if(COMPUTE_DESIRED_OPT)
	result = (time * frame_rate) / (int)VQA_TIMETICKS;
	#else
	result = ((int)VQA_GetTime(vqap) * frame_rate) / (int)VQA_TIMETICKS;
	#endif

	if (drawer->Flags & VQADRWF_STEP) {
		result--;
	}

	crossed_loop = false;

	#if(!INIT_LOCALS)
	if (vqap->Flags & VQADATF_LOOPED) {
		if (!(vqap->Flags & VQADATF_LOOPJMP)) {
			loop_end = vqap->LoopEndFrameMode2;
		} else {
			loop_end = vqap->LoopEndFrame2;
		}
	#else
	loop_end = vqap->LoopEndFrameMode2;

	if (vqap->Flags & VQADATF_LOOPED) {
		if (vqap->Flags & VQADATF_LOOPJMP) {
			loop_end = vqap->LoopEndFrame2;
		}
	#endif

		#if(!NOSKIP_FRAMESTALL)
		while (1) {
			if (result <= loop_end) {
				break;
			}

			#if(LOOP_WRAP_ZERO_STEP_STOPS)
			t = vqap->LoopStartFrame0 - loop_end;
			t--;
			#else
			t = vqap->LoopStartFrame0 - loop_end - 1;
			#endif

			crossed_loop = t == 0;
			VQA_StepTimer(vqap, VQA_TIMETICKS * t / frame_rate);
			result = ((int)VQA_GetTime(vqap) * frame_rate) / (int)VQA_TIMETICKS;
			crossed_loop = true;

			#if(LOOP_WRAP_ZERO_STEP_STOPS)
			if (t == 0) {
				break;
			}
			#endif
		}
		#else
		while (1) {
			if (!(config->DrawFlags & VQACFGF_NOSKIP) && (result > loop_end)) {
			} else if (!(config->DrawFlags & VQACFGF_NOSKIP) || (frame_num != vqap->LoopStartFrame0)
					|| crossed_loop) {
				break;
			}

			t = vqap->LoopStartFrame0 - loop_end;
			t--;
			crossed_loop = t == 0;
			VQA_StepTimer(vqap, VQA_TIMETICKS * t / frame_rate);
			result = ((int)VQA_GetTime(vqap) * frame_rate) / (int)VQA_TIMETICKS;
			crossed_loop = true;

			if (t == 0) {
				break;
			}
		}
		#endif
	}

	#if(!NOSKIP_FRAMESTALL)
	if (config->DrawFlags & VQACFGF_NOSKIP) {
		if (result > frame_num) {
			t = (frame_num - result);
			VQA_StepTimer(vqap, VQA_TIMETICKS * t / frame_rate);
			result = frame_num;
		}
	}
	#else
	if (config->DrawFlags & VQACFGF_NOSKIP) {
		if (result > frame_num) {
			t = (frame_num - result);

			if (!(header->Flags & VQAHDF_AUDIO) || !(config->OptionFlags & VQAOPTF_AUDIO)) {
				VQA_StepTimer(vqap, VQA_TIMETICKS * t / frame_rate);
			}

			result = frame_num;
			vqap->Flags |= VQADATF_FRAMESTALL;
		} else {
			vqap->Flags &= ~VQADATF_FRAMESTALL;
		}
	}
	#endif

	if (crossed_loop) {
		if ((drawer->Flags & VQADRWF_STEP) && !(config->DrawFlags & VQACFGF_NOSKIP)) {

			result--;

			if (result < vqap->LoopStartFrame0) {
				result = loop_end;
			}
		}

		if (vqap->LoopEndFrameNormal != -1) {
			vqap->LoopStartFrame0 = vqap->LoopStartFrame1;
			vqap->LoopStartFrame1 = -1;
			vqap->LoopEndFrameMode2 = vqap->LoopEndFrameNormal;
			vqap->LoopEndFrameNormal = -1;
		}

		if (!(vqap->Flags & VQADATF_LOOPJMP)) {
			vqap->LoopStartFrame2 = vqap->LoopStartFrame0;
			vqap->LoopEndFrame2 = vqap->LoopEndFrameMode2;
		}

		vqap->Flags &= (~VQADATF_LOOPED);
		vqap->Flags &= (~VQADATF_LOOPJMP);
	}

	return (result);
}

// D2K: 0x004AB9D0
static long VQA_CalcFramesSinceDrawn(VQAHandleP *vqap)
{
	VQAConfig    *config;
	VQAFrameNode *curframe;
	long         cur;
	long         frame;
	int          d2;
	VQADrawer    *drawer;
	int          d1;
	int          res;

	drawer = &vqap->Drawer;
	curframe = drawer->CurFrame;
	config = &vqap->Config;

	cur = curframe->FrameNum;
	frame = vqap->LoopEndFrame2;

	#if(VQALIB_BUILD < VQALIB_BUILD_BR)
	if ((cur >= drawer->LastFrameNum) && (frame >= cur)) {
	#else
	if ((cur >= drawer->LastFrameNum) && (cur <= frame)) {
	#endif
		return (cur - drawer->LastFrameNum);
	}

	res = config->FrameRate / 3;

	d1 = frame - drawer->LastFrameNum;

	#if(VQALIB_BUILD < VQALIB_BUILD_BR)
	if (d1 >= 0) {
		d2 = curframe->FrameNum - vqap->LoopStartFrame0;

		if (d2 >= 0) {
			res = d1 + d2 + 1;
		}
	}

	return (res);
	#else
	if (d1 < 0) {
		return (res);
	}

	d2 = curframe->FrameNum - vqap->LoopStartFrame0;

	if (d2 < 0) {
		return (res);
	}

	return (d1 + d2 + 1);
	#endif
}

// D2K: 0x004ABA30
static long VQA_SetCurrentFrameAsLast(VQAHandleP *vqap)
{
	VQADrawer *drawer;

	drawer = &vqap->Drawer;

	drawer->LastFrameNum = drawer->CurFrame->FrameNum;

	return (VQAERR_NONE);
}

// D2K: 0x004ABA50
static void VQA_SetPreviousFrameNode(VQAHandleP *vqap)
{
	VQADrawer *drawer;

	drawer = &vqap->Drawer;

	drawer->CurFrame = drawer->CurFrame->Prev;
	drawer->CurFrame->Flags = drawer->CurFrame->PrevFlags;
}

// D2K: 0x004ABA70
// TS: 0x006AB440
// RA2: 0x007781F0
// YR: 0x007BEFE0
static void Prepare_Frame(VQAHandleP *vqap)
{
	VQADrawer    *drawer;
	VQAFrameNode *curframe;
	VQACBNode    *codebook;
	void         *buffer;

	drawer = &vqap->Drawer;
	curframe = drawer->CurFrame;
	codebook = curframe->Codebook;

	if (drawer->Flags & VQADRWF_STEP) {
		return;
	}

	if (codebook->Flags & VQACBF_CBCOMP) {

		if (vqap->AltBufferFlags & VQAABUFF_ALTCB) {
			buffer = vqap->AltCBBuffer;
			codebook->Flags |= VQACBF_ALTPTR;
		} else {
			buffer = codebook->Buffer;
		}

		codebook->CodebookSize = VQA_LCW_Uncompress((char *)codebook->Buffer + codebook->CBOffset,
				(char *)buffer, vqap->CBBufferSize);

		codebook->Flags &= (~VQACBF_CBCOMP);
	}

	if (curframe->Flags & VQAFRMF_PALCOMP) {
		curframe->PaletteSize = VQA_LCW_Uncompress((char *)curframe->Palette +
				curframe->PalOffset,(char *)curframe->Palette,vqap->Max_Pal_Size);

		curframe->Flags &= ~VQAFRMF_PALCOMP;
	}

	if (curframe->Flags & VQAFRMF_PTRCOMP) {

		if (vqap->AltBufferFlags & VQAABUFF_ALTPTR) {
			buffer = vqap->AltPtrBuffer;
			curframe->Flags |= VQAFRMF_ALTPTR;
		} else {
			buffer = curframe->Pointers;
		}

		VQA_LCW_Uncompress((char *)curframe->Pointers + curframe->PtrOffset,
				(char *)buffer, vqap->PtrBufferSize);

		curframe->Flags &= ~VQAFRMF_PTRCOMP;
	}

	#if(0)
	Mask_Pointers(vqap);
	#endif
}

// D2K: 0x004AB3A0
// TS: 0x006AADA0
// RA2: 0x00777B50
// YR: 0x007BE940
void VQA_UnVQFrame(VQAHandleP *vqap, VQAFrameNode *frame)
{
	VQACBNode     *codebook;
	VQAConfig     *config;
	VQADrawer     *drawer;
	unsigned char *buf;
	unsigned char *scrn;
	long          blocksperrow;
	long          numrows;
	unsigned char *cb;
	unsigned char *ptrs;

	config = &vqap->Config;
	drawer = &vqap->Drawer;
	codebook = frame->Codebook;

	if (!(drawer->Flags & VQADRWF_STEP)) {
		buf = NULL;

		#if(LOCK_EVENTS)
		if (config->EventHandler != NULL) {
			buf = (unsigned char *)config->EventHandler((VQAHandle *)vqap, VQAEVENT_LOCK, NULL, 0);
		}
		#endif

		if (buf == NULL) {
			buf = drawer->ImageBuf;
		}

		#if(LOCK_EVENTS)
		if (buf == NULL) {
			return;
		}
		#endif

		scrn = buf + drawer->ScreenOffset;
		blocksperrow = drawer->BlocksPerRow;
		numrows = drawer->NumRows;

		if (frame->Flags & VQAFRMF_ALTPTR) {
			ptrs = vqap->AltPtrBuffer;
		} else {
			ptrs = frame->Pointers;
		}

		if (codebook->Flags & VQACBF_ALTPTR) {
			cb = vqap->AltCBBuffer;
		} else {
			cb = codebook->Buffer;
		}

		if (config->EventHandler != NULL) {
			if (codebook->Flags & VQACBF_CBFULL) {
				codebook->Flags &= (~VQACBF_CBFULL);

				config->EventHandler((VQAHandle *)vqap, VQAEVENT_CODEBOOK, cb, codebook->CodebookSize);
			}
		}

		if (!(frame->Flags & VQAFRMF_RSDCOMP)) {
			vqap->UnVQ1(cb, ptrs, scrn, blocksperrow, numrows, drawer->ImageWidth);
		} else {
			vqap->UnVQ2(cb, ptrs, scrn, blocksperrow, numrows, drawer->ImageWidth);
		}

		#if(LOCK_EVENTS)
		if (config->EventHandler != NULL) {
			config->EventHandler((VQAHandle *)vqap, VQAEVENT_UNLOCK, NULL, 0);
		}
		#endif
	}
}

// D2K: 0x004AB4A0
// TS: 0x006AAEA0
// RA2: 0x00777C50
// YR: 0x007BEA40
static long DrawFrame_MCGA(VQAHandle *vqa)
{
	VQAHandleP   *vqap;
	VQADrawer    *drawer;
	VQAFrameNode *curframe;
	long         rc;

	vqap = (VQAHandleP *)vqa;
	drawer = &vqap->Drawer;

	if ((rc = Select_Frame(vqap)) != VQAERR_NONE) {
		return (rc);
	}

	Prepare_Frame(vqap);

	curframe = drawer->CurFrame;

	vqap->Flipper.CurFrame = curframe;

	if (!(drawer->Flags & VQADRWF_HOLD)) {
		drawer->CurFrame = curframe->Next;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004ABB40
// TS: 0x006AB510
// RA2: 0x007782C0
// YR: 0x007BF0B0
static long PageFlip_MCGA(VQAHandle *vqa)
{
	VQAHandleP    *vqap;
	VQADrawer     *drawer;
	VQAFrameNode  *curframe;
	VQAConfig     *config;
	unsigned char *pal;
	long          palsize;
	long          slowpal;

	vqap = (VQAHandleP *)vqa;
	config = &vqap->Config;
	drawer = &vqap->Drawer;
	curframe = vqap->Flipper.CurFrame;

	if ((curframe->Flags & VQAFRMF_PALETTE)
			|| (drawer->Flags & VQADRWF_SETPAL)) {

		pal = curframe->Palette;
		palsize = curframe->PaletteSize;
		slowpal = (config->OptionFlags & VQAOPTF_SLOWPAL) ? 1 : 0;

		#if(WAIT_VBLANK)
		WaitNoVB(config->VBIBit);
		WaitVB(config->VBIBit);
		#endif

		if (curframe->Flags & VQAFRMF_PALETTE) {
			#if(USE_VGA)
			if (!(config->OptionFlags & VQAOPTF_PALOFF)) {
				SetPalette(pal, palsize, slowpal);
			}
			#endif

			if (config->EventHandler != NULL) {
				config->EventHandler(vqa, VQAEVENT_PALETTE, (void *)pal, (long)palsize);
			}
		}
		else if (drawer->Flags & VQADRWF_SETPAL) {
			drawer->Flags &= (~VQADRWF_SETPAL);

			#if(USE_VGA)
			if (!(config->OptionFlags & VQAOPTF_PALOFF)) {
				SetPalette(drawer->Palette_24, drawer->CurPalSize, slowpal);
			}
			#endif

			if (config->EventHandler != NULL) {
				config->EventHandler(vqa, VQAEVENT_PALETTE,
						(void *)drawer->Palette_24, (long)drawer->CurPalSize);
			}
		}
	}

	VQA_UnVQFrame((VQAHandleP *)vqa, curframe);

	if (config->DrawerCallback != NULL) {
		if ((config->DrawerCallback(vqa, curframe->FrameNum)) != 0) {
			return (VQAERR_EOF);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004ABBD0
// TS: 0x006AB5A0
// RA2: 0x00778350
// YR: 0x007BF140
static long DrawFrame_MCGABuf(VQAHandle *vqa)
{
	VQAHandleP   *vqap;
	VQADrawer    *drawer;
	VQAFrameNode *curframe;
	long         rc;

	vqap = (VQAHandleP *)vqa;
	drawer = &vqap->Drawer;

	if ((rc = Select_Frame(vqap)) != VQAERR_NONE) {
		return (rc);
	}

	Prepare_Frame(vqap);

	curframe = drawer->CurFrame;

	VQA_UnVQFrame(vqap, curframe);

	vqap->Flipper.CurFrame = curframe;

	if (!(drawer->Flags & VQADRWF_HOLD)) {
		drawer->CurFrame = curframe->Next;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004ABC20
// TS: 0x006AB5F0
// RA2: 0x007783A0
// YR: 0x007BF190
static long PageFlip_MCGABuf(VQAHandle *vqa)
{
	VQAHandleP    *vqap;
	VQADrawer     *drawer;
	VQAFrameNode  *curframe;
	VQAConfig     *config;
	unsigned char *pal;
	long          palsize;
	long          slowpal;

	vqap = (VQAHandleP *)vqa;
	config = &vqap->Config;
	drawer = &vqap->Drawer;
	curframe = vqap->Flipper.CurFrame;

	if ((curframe->Flags & VQAFRMF_PALETTE)
			|| (drawer->Flags & VQADRWF_SETPAL)) {

		pal = curframe->Palette;
		palsize = curframe->PaletteSize;
		slowpal = (config->OptionFlags & VQAOPTF_SLOWPAL) ? 1 : 0;

		#if(WAIT_VBLANK)
		WaitNoVB(config->VBIBit);
		WaitVB(config->VBIBit);
		#endif

		if (curframe->Flags & VQAFRMF_PALETTE) {
			#if(USE_VGA)
			if (!(config->OptionFlags & VQAOPTF_PALOFF)) {
				SetPalette(pal, palsize, slowpal);
			}
			#endif

			if (config->EventHandler != NULL) {
				config->EventHandler(vqa, VQAEVENT_PALETTE, (void *)pal, (long)palsize);
			}
		}
		else if (drawer->Flags & VQADRWF_SETPAL) {
			drawer->Flags &= (~VQADRWF_SETPAL);

			#if(USE_VGA)
			if (!(config->OptionFlags & VQAOPTF_PALOFF)) {
				SetPalette(drawer->Palette_24, drawer->CurPalSize, slowpal);
			}
			#endif

			if (config->EventHandler != NULL) {
				config->EventHandler(vqa, VQAEVENT_PALETTE,
						(void *)drawer->Palette_24, (long)drawer->CurPalSize);
			}
		}
	}

	if (config->DrawerCallback != NULL) {
		if ((config->DrawerCallback(vqa, curframe->FrameNum)) != 0) {
			return (VQAERR_EOF);
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004ABCB0
// TS: 0x006AB680
// RA2: 0x00778430
// YR: 0x007BF220
void __cdecl UnVQ_Nop(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
		unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	codebook = codebook;
	pointers = pointers;
	buffer = buffer;
	blocksperrow = blocksperrow;
	numrows = numrows;
	bufwidth = bufwidth;
}

// D2K: 0x004ABCC0
// TS: 0x006AB690
// RA2: 0x00778440
// YR: 0x007BF230
static long PageFlip_Nop(VQAHandle *vqa)
{
	vqa = vqa;

	return (VQAERR_NONE);
}
