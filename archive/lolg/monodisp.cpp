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
//#include "vq.h"
#include "vqaplay.h"
#include "vqaplayp.h"
#include "monodisp.h"
//#include <vqm32\all.h>

#if(VQAMONO_ON)

#define	MAIN_WX1   0
#define	MAIN_WX2   79
#define	MAIN_WY1   0
#define	MAIN_WY2   7
#define	MAIN_TITLE "VQA Player"

#define	LOADER_WX1   0
#define	LOADER_WX2   39
#define	LOADER_WY1   8
#define	LOADER_WY2   20
#define	LOADER_TITLE " Frame Loader "

#define	DRAWER_WX1   40
#define	DRAWER_WX2   79
#define	DRAWER_WY1   8
#define	DRAWER_WY2   20
#define	DRAWER_TITLE " Frame Drawer "

#define	AUDIO_WX1   0
#define	AUDIO_WX2   39
#define	AUDIO_WY1   21
#define	AUDIO_WY2   24
#define	AUDIO_TITLE " Audio Callback "

#define	FLIPPER_WX1   40
#define	FLIPPER_WX2   79
#define	FLIPPER_WY1   21
#define	FLIPPER_WY2   24
#define	FLIPPER_TITLE " Frame Flipper "

extern char *HMIDevName;

#pragma argsused
void VQA_InitMono(VQAHandleP *vqabuf)
{
	VQAConfig *config;
	char      txt[80];

	config = &vqabuf->Config;

	Mono_Enable();
	Mono_Clear_Screen();

	Mono_Draw_Rect(MAIN_WX1, MAIN_WY1, (MAIN_WX2 - MAIN_WX1 + 1),
			(MAIN_WY2 - MAIN_WY1 + 1), 2, 1);

	Mono_Set_Cursor((MAIN_WX2 + MAIN_WX1 - strlen(MAIN_TITLE)) / 2, MAIN_WY1);
	Mono_Print(MAIN_TITLE);
	
	Mono_Set_Cursor(MAIN_WX1 + 20,  MAIN_WY1 + 1);
	sprintf(txt,"     VQ Block Size: %dx%d", vqabuf->Header.BlockWidth, vqabuf->Header.BlockHeight);
	Mono_Print(txt);

#if 0
	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 1);
	Mono_Print("Video Mode: ");

	switch (config->Vmode) {
		#if(VQAMONO_ON)
		case MCGA:
			if (config->DrawFlags & VQACFGF_BUFFER) {
				Mono_Print("MCGA Buffered");
			} else {
				Mono_Print("MCGA Direct to screen");
			}
			break;
		#endif

		#if(VQAXMODE_ON)
		case XMODE_320X200:
			if (config->DrawFlags & VQACFGF_BUFFER) {
				Mono_Print("XMODE 320x200 Buffered");
			} else {
				if (config->DrawFlags & VQACFGF_VRAMCB) {
					Mono_Print("XMODE 320x200 VRAM Copy");
				} else {
					Mono_Print("XMODE 320x200 Linear->Banked");
				}
			}
			break;

		case XMODE_320X240:
			if (config->DrawFlags & VQACFGF_BUFFER) {
				Mono_Print("XMODE 320x240 Buffered");
			} else {
				if (config->DrawFlags & VQACFGF_VRAMCB) {
					Mono_Print("XMODE 320x240 VRAM Copy");
				} else {
					Mono_Print("XMODE 320x240 Linear->Banked");
				}
			}
			break;
		#endif

		#if(VQAVESA_ON)
		case VESA_640X480_256:
			Mono_Print("VESA 640x480");
			break;

		case VESA_320X200_32K_1:
			if (config->DrawFlags & VQACFGF_BUFFER) {
				Mono_Print("VESA 320x200 Buffered");
			} else {
				Mono_Print("VESA 320x200 Direct to screen");
			}
			break;
		#endif

		default:
			Mono_Print("UNKNOWN");
			break;
	}
#endif

	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 2);
	Mono_Print("               Sound: ");

	if (config->OptionFlags & VQAOPTF_AUDIO) {
		Mono_Print("ON");
	}	else {
		Mono_Print("OFF");
	}

#if 0
	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 3);
	Mono_Print("         Driver Name: ");
	Mono_Print(HMIDevName);

	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 4);
	sprintf(txt,"     Load Frame Rate: %d", config->FrameRate);
	Mono_Print(txt);

	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 5);
	sprintf(txt,"     Draw Frame Rate: %d", config->DrawRate);
	Mono_Print(txt);
#endif

	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 3);
	Mono_Print("        Slow palette: ");

	if (config->OptionFlags & VQAOPTF_SLOWPAL) {
		Mono_Print("ON");
	} else {
		Mono_Print("OFF");
	}

	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 4);
	sprintf(txt,"         Memory Used: %ld", vqabuf->MemUsed);
	Mono_Print(txt);

	if (vqabuf->LoopCache.Size > 0) {
		Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 5);
		sprintf(txt, "     Loop cache size: %ld", vqabuf->LoopCache.Size);
	} else {
		Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 5);
		sprintf(txt, "        Max Ptr Size: %5u", vqabuf->Loader.MaxFrameSize);
	}

	Mono_Print(txt);
	Mono_Set_Cursor(MAIN_WX1 + 18, MAIN_WY1 + 6);
	Mono_Print("               Timer:");

#if 0
	if (VQA_TimerMethod() == VQA_TMETHOD_DOS) {
		Mono_Print("           DOS Timer:");
	} else if (VQA_TimerMethod() == VQA_TMETHOD_INT) {
		Mono_Print("     Interrupt Timer:");
	} else if (VQA_TimerMethod() == VQA_TMETHOD_AUDIO) {
		Mono_Print("     Audio DMA Timer:");
	} else {
		Mono_Print("             Defualt:");
	}
#endif

	Mono_Draw_Rect(LOADER_WX1, LOADER_WY1, (LOADER_WX2 - LOADER_WX1 + 1),
			(LOADER_WY2 - LOADER_WY1 + 1), 2, 1);

	Mono_Set_Cursor((LOADER_WX2 + LOADER_WX1 - strlen(LOADER_TITLE)) / 2,
			LOADER_WY1);

	Mono_Print(LOADER_TITLE);
	
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 1);
	sprintf(txt, "  Load Frame Rate: %4d", config->FrameRate);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 2);
	Mono_Print("  Current Frame #:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 3);
	Mono_Print("# Waits on Drawer:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 4);
	Mono_Print(" # Waits on Audio:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 5);
	Mono_Print("       Frame Size:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 6);
	Mono_Print("Loop Bytes Cached:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY1 + 7);
	Mono_Print("Loop Cache Offset:");
	Mono_Set_Cursor(LOADER_WX1 + 2, LOADER_WY2 - 2);
	Mono_Print("Audio:");

	Mono_Draw_Rect(DRAWER_WX1, DRAWER_WY1, (DRAWER_WX2 - DRAWER_WX1 + 1),
			(DRAWER_WY2 - DRAWER_WY1 + 1), 2, 1);

	Mono_Set_Cursor((DRAWER_WX2 + DRAWER_WX1 - strlen(DRAWER_TITLE)) / 2,
			DRAWER_WY1);

	Mono_Print(DRAWER_TITLE);
	
	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 1);
	sprintf(txt, "   Draw Frame Rate: %4d", config->DrawRate);
	Mono_Print(txt);

	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 2);
	Mono_Print("      Last Frame #:");
	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 3);
	Mono_Print("   Desired Frame #:");
	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 4);
	Mono_Print("# Waits on Flipper:");
	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 5);
	Mono_Print(" # Waits on Loader:");
	Mono_Set_Cursor(DRAWER_WX1 + 2, DRAWER_WY1 + 10);
	Mono_Print("  # Frames Skipped:");

	Mono_Draw_Rect(AUDIO_WX1, AUDIO_WY1, (AUDIO_WX2 - AUDIO_WX1 + 1),
			(AUDIO_WY2 - AUDIO_WY1 + 1), 2, 1);

	Mono_Set_Cursor((AUDIO_WX2 + AUDIO_WX1 - strlen(AUDIO_TITLE)) / 2,
			AUDIO_WY1);

	Mono_Print(AUDIO_TITLE);

	Mono_Set_Cursor(AUDIO_WX1 + 2, AUDIO_WY1 + 1);
	Mono_Print("# Repeated Buffers:");

	Mono_Draw_Rect(FLIPPER_WX1, FLIPPER_WY1, (FLIPPER_WX2 - FLIPPER_WX1 + 1),
			(FLIPPER_WY2 - FLIPPER_WY1 + 1), 2, 1);

	Mono_Set_Cursor((FLIPPER_WX2 + FLIPPER_WX1 - strlen(FLIPPER_TITLE)) / 2,
			FLIPPER_WY1);

	Mono_Print(FLIPPER_TITLE);

	Mono_Set_Cursor(FLIPPER_WX1 + 2, FLIPPER_WY1 + 1);
	Mono_Print("Current Frame #:");
}

#pragma argsused
void VQA_UpdateMono(VQAHandleP *vqabuf)
{
	//VQAHandleP       *vqabuf;
	VQAConfig     *config;
	VQAFrameNode  *frame;
	VQACBNode     *cbook;
	long          frameindex = -1;
	long          loadcb = -1;
	long          drawcb = -1;
	long          i;
	long          x;
	unsigned long curtime;
	char          txt[80];

	//vqabuf = vqap;//->VQABuf;
	config = &vqabuf->Config;

	curtime = VQA_GetTime(vqabuf);
	Mono_Set_Cursor(MAIN_WX1 + 40, MAIN_WY1 + 6);
	sprintf(txt,"%02ld:%02ld.%02ld",curtime / (VQA_TIMETICKS * VQA_TIMETICKS),
			curtime / VQA_TIMETICKS,((curtime * 100L) / VQA_TIMETICKS)
			-((curtime / VQA_TIMETICKS) * 100L));

	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 2);
	sprintf(txt,"%4d",vqabuf->Loader.LastFrameNum);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 3);
	sprintf(txt,"%4ld",vqabuf->Loader.WaitsOnDrawer);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 4);
	sprintf(txt,"%4ld",vqabuf->Loader.WaitsOnAudio);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 5);
	sprintf(txt,"%5u",vqabuf->Loader.FrameSize);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 6);
	sprintf(txt,"%7u",vqabuf->LoopCache.Bytes);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 22, LOADER_WY1 + 7);
	sprintf(txt,"%7u",vqabuf->LoopCache.Offset);
	Mono_Print(txt);

	#if(VQAAUDIO_ON)
	Mono_Set_Cursor(LOADER_WX1 + 8, LOADER_WY2 - 3);
	Mono_Print("                         ");

	Mono_Set_Cursor(LOADER_WX1 + 9 + vqabuf->Audio.BufferPosition
			/ config->HMIBufSize, LOADER_WY2 - 3);
	Mono_Print("S");

	Mono_Set_Cursor(LOADER_WX1 + 9 + vqabuf->Audio.CurBlock, LOADER_WY2 - 3);
	Mono_Print("B");

	for (i = 0; i < vqabuf->Audio.NumAudBlocks; i++) {
		if (vqabuf->Audio.IsLoaded[i] == 0) {
			txt[i] = '_';
		} else {
			txt[i] = 'X';
		}
	}

	txt[i] = 0;
	Mono_Set_Cursor(LOADER_WX1 + 9,LOADER_WY2 - 2);
	Mono_Print(txt);

	Mono_Set_Cursor(LOADER_WX1 + 9,LOADER_WY2-1); 
	Mono_Print("                        ");

	Mono_Set_Cursor(LOADER_WX1 + 9 + vqabuf->Audio.PlayPosition
			/ config->HMIBufSize,LOADER_WY2 - 1);

	Mono_Print("P");

	Mono_Set_Cursor(LOADER_WX1 + 9 + vqabuf->Audio.AudBufPos
			/ config->HMIBufSize,LOADER_WY2 - 1);

	Mono_Print("L");
	#endif

	Mono_Set_Cursor(DRAWER_WX1 + 22,DRAWER_WY1 + 2);
	sprintf(txt,"%4d", vqabuf->Drawer.LastFrameNum);
	Mono_Print(txt);

	Mono_Set_Cursor(DRAWER_WX1 + 22,DRAWER_WY1 + 3);
	sprintf(txt,"%4d", vqabuf->Drawer.DesiredFrame);
	Mono_Print(txt);

	Mono_Set_Cursor(DRAWER_WX1 + 22,DRAWER_WY1 + 4);
	sprintf(txt,"%4ld", vqabuf->Drawer.WaitsOnLoader);
	Mono_Print(txt);

	Mono_Set_Cursor(DRAWER_WX1 + 22,DRAWER_WY1 + 5);
	sprintf(txt,"%4d", vqabuf->SkippedFrames);
	Mono_Print(txt);

	frame = vqabuf->FrameData;

	for (i = 0; i < config->NumFrameBufs; i++) {
		if (frame->Flags & VQAFRMF_LOADED) {
			txt[i] = 'X';
		} else {
			txt[i] = '_';
		}

		if (vqabuf->Flipper.CurFrame == frame) {
			frameindex = i;
		}

		frame = frame->Next;
	}

	txt[i] = 0;
	Mono_Set_Cursor(DRAWER_WX1 + 10,DRAWER_WY2 - 2);
	Mono_Print(txt);

	Mono_Set_Cursor(DRAWER_WX1 + 10,DRAWER_WY2 - 1);
	Mono_Print("              ");

	Mono_Set_Cursor(DRAWER_WX1 + 10 + frameindex,DRAWER_WY2 - 1);
	Mono_Print("^");

	cbook = vqabuf->CBData;

	for (i = 0; i < config->NumCBBufs; i++) {
		if (vqabuf->Loader.CurCB == cbook) {
			loadcb = i;
		}

		if (vqabuf->Flipper.CurFrame->Codebook == cbook) {
			drawcb = i;
		}

		cbook = cbook->Next;
	}

	for (i = 0; i < config->NumCBBufs; i++) {
		Mono_Set_Cursor(DRAWER_WX1 + 34 + i,DRAWER_WY2 - 2);
		Mono_Print("_");
	}
	
	for (i = 0; i < config->NumCBBufs; i++) {
		Mono_Set_Cursor(DRAWER_WX1 + 34 + i,DRAWER_WY2 - 1);
		Mono_Print(" ");
	}

	Mono_Set_Cursor(DRAWER_WX1 + 34 + loadcb,DRAWER_WY2 - 1);
	Mono_Print("L");

	Mono_Set_Cursor(DRAWER_WX1 + 34 + drawcb,DRAWER_WY2 - 1);
	Mono_Print("D");

	#if(VQAAUDIO_ON)
	Mono_Set_Cursor(AUDIO_WX1 + 22, AUDIO_WY1 + 1);
	sprintf(txt,"%4ld", vqabuf->RepeatedBuffers);
	Mono_Print(txt);
	#endif

	Mono_Set_Cursor(FLIPPER_WX1 + 22,FLIPPER_WY1 + 1);
	sprintf(txt,"%4d", vqabuf->Flipper.LastFrameNum);
	Mono_Print(txt);
	Mono_Set_Cursor(0,0);
}

#endif
