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
#include "vqaplay.h"
#include "vqaplayp.h"
#include "video.h"
#include "ahandle.h"
#include "vqadebug.h"

// The date in VQA_IDString is the one of this file.
#ifdef VQA_ID_DATE
#undef VQA_DATE
#define VQA_DATE VQA_ID_DATE
#endif

long VQA_NumFramesWithPalettes(VQAHandleP *vqap);

#if(BETTER_LOOP_CACHING)
long VQA_LargestLoop(VQAHandleP *vqap, long);
#endif

#define OPEN_VQHD     (1<<0)
#define OPEN_FINF     (1<<1)
#define OPEN_CAPTIONS (1<<2)
#define OPEN_EVA      (1<<3)

// D2K: 0x004A6BC0
// TS: 0x006AE9F0
// RA2: 0x0077B7A0
// YR: 0x007C2590
long VQA_Open(char const *filename, VQAConfig *_config, VQAHandle **handle)
{
	VQAHandleP  *vqap;
	VQAHeader   *header;
	ChunkHeader chunk;
	VQAConfig   *config;
	VQABool     done;

	#if(STORE_FILENAME)
	int pos;
	#endif

	#if( VQACAPTIONS_ON )
	short size;
	#endif

	#if(VQAAUDIO_ON)
	VQAAudio *audio;
	#endif

	*handle = NULL;

	if (_config == NULL) {
		return (VQAERR_NOCONFIG);
	}

	if (_config->TimerCallback == NULL) {
		return (VQAERR_NOTIMER);
	}

	if (_config->RefreshRate == 0) {
		return (VQAERR_NORATE);
	}

	if (_config->MemoryHandler == NULL) {
		#if(OPEN_ALLOC_PASSES_HANDLE)
		vqap = (VQAHandleP *)VQA_Memory_Handler((VQAHandle *)vqap, VQAMEM_ALLOC, 0, sizeof(VQAHandleP));
		#else
		vqap = (VQAHandleP *)VQA_Memory_Handler(NULL, VQAMEM_ALLOC, 0, sizeof(VQAHandleP));
		#endif
		if (vqap != NULL) {
			VQA_Memory_Handler((VQAHandle *)vqap, VQAMEM_LOCK, vqap, sizeof(VQAHandleP));
		} else {
			return (VQAERR_NOMEM);
		}
	} else {
		#if(OPEN_ALLOC_PASSES_HANDLE)
		vqap = (VQAHandleP *)_config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
				0, sizeof(VQAHandleP));
		#else
		vqap = (VQAHandleP *)_config->MemoryHandler(NULL, VQAMEM_ALLOC, 0, sizeof(VQAHandleP));
		#endif
		if (vqap != NULL) {
			_config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap, sizeof(VQAHandleP));
		} else {
			return (VQAERR_NOMEM);
		}
	}

	memset(vqap, 0, sizeof(VQAHandleP));
	vqap->MemUsed = sizeof(VQAHandleP);

	memcpy(&vqap->Config, _config, sizeof(VQAConfig));

	config = &vqap->Config;

	if (config->MemoryHandler == NULL) {
		config->MemoryHandler = VQA_Memory_Handler;
	}

	if (config->StreamHandler == NULL) {
		config->StreamHandler = Disk_VQA_Stream_Handler;
	}

	header = &vqap->Header;

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_OPEN, (void *)filename, 0)) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap, sizeof(VQAHandleP));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap, NULL);
		return (VQAERR_OPEN);
	}

	#if(STORE_FILENAME)
	pos = strlen(filename) - 31;

	if (pos < 0) {
		pos = 0;
	}

	strcpy(vqap->Filename, filename + pos);
	#endif

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
		VQA_Close((VQAHandle *)vqap);
		return (VQAERR_READ);
	}

	if ((chunk.id != ID_FORM) || (chunk.size == 0)) {
		VQA_Close((VQAHandle *)vqap);
		return (VQAERR_NOTVQA);
	}

	if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk.id))) {
		VQA_Close((VQAHandle *)vqap);
		return (VQAERR_READ);
	}

	if (chunk.id != ID_WVQA) {
		VQA_Close((VQAHandle *)vqap);
		return (VQAERR_NOTVQA);
	}

	done = 0;

	while (!done) {
		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ, &chunk, sizeof(chunk))) {
			VQA_Close((VQAHandle *)vqap);
			return (VQAERR_READ);
		}

		chunk.size = REVERSE_LONG(chunk.size);

		switch (chunk.id) {
			case ID_VQHD:
				if (chunk.size != sizeof(VQAHeader)) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_NOTVQA);
				}

				if (config->StreamHandler((VQAHandle *)vqap, VQACMD_READ,
						header, PADSIZE(chunk.size))) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}

				#if(STORE_HEADER_VERSION)
				vqap->Version = header->Version;
				#endif
				vqap->NumFrames = header->Frames;
				vqap->ImageWidth = header->ImageWidth;
				vqap->ImageHeight = header->ImageHeight;
				vqap->ColorMode = header->ColorMode;
				vqap->FrameRate = header->FPS;

				if (config->FrameRate == -1) {
					config->FrameRate = header->FPS;
				}

				if (config->DrawRate == -1) {
					config->DrawRate = header->FPS;
				}

				if ((config->DrawRate == -1) || (config->DrawRate == 0)) {
					config->DrawRate = header->FPS;
				}

				#if(VQAAUDIO_ON)

				if ((header->Version > VQAHD_VER1)
						&& !(header->Flags & VQAHDF_ALTAUDIO)) {
					config->OptionFlags &= ~VQAOPTF_ALTAUDIO;
				}
				#endif

				break;

			#if( VQACAPTIONS_ON )

			case ID_CAP0:
				if ((config->CapFont != NULL)
						&& (config->OptionFlags & VQAOPTF_CAPTIONS)) {
					size = 0;

					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_READ, &size, sizeof(short))) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_READ);
					}

					i = size + 50;

					if ((ptr = (char *)malloc(i)) == NULL) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_NOMEM);
					}

					i -= PADSIZE(chunk.size);

					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_READ,
							(ptr + i), PADSIZE(chunk.size - sizeof(short)))) {
						free(ptr);
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_READ);
					}

					LCW_Uncompress((ptr + i), ptr, size);
					vqap->Caption = OpenCaptions(ptr, config->CapFont);

					if (vqap->Caption == NULL) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_NOMEM);
					}
				} else {
					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_SEEK,
							(void *)SEEK_CUR, PADSIZE(chunk.size))) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_SEEK);
					}
				}
				break;

			case ID_EVA0:
				if ((config->EVAFont != NULL)
						&& (config->OptionFlags & VQAOPTF_EVA)) {
					size = 0;

					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_READ, &size, sizeof(short))) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_READ);
					}

					i = size + 50;

					if ((ptr = (char *)malloc(i)) == NULL) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_NOMEM);
					}

					i -= PADSIZE(chunk.size);

					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_READ,
							(ptr + i), PADSIZE(chunk.size - sizeof(short)))) {
						free (ptr);
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_READ);
					}

					LCW_Uncompress((ptr + i), ptr, size);
					vqap->EVA = OpenCaptions(ptr, config->EVAFont);

					if (vqap->EVA == NULL) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_NOMEM);
					}
				} else {
					if (vqap->IOHandler((VQAHandle *)vqap, VQACMD_SEEK,
							(void *)SEEK_CUR, PADSIZE(chunk.size))) {
						VQA_Close((VQAHandle *)vqap);
						return (VQAERR_SEEK);
					}
				}
				break;

			#endif

			case ID_CLIP:
				if (Load_CLIP(vqap, chunk.size) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;

			case ID_LINF:
				if (Load_LINF(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;

			case ID_MFCI:
				if (Load_MFCI(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;

			case ID_CINF:
				if (Load_CINF(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;

			case ID_PINF:
				if (Load_PINF(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;

			case ID_FINF:

				if (AllocBuffers(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_NOMEM);
				}

				if (Load_FINF(vqap, chunk.size) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}

				done = true;
				break;

			#if(MSCI_CHUNKS)
			case ID_MSCI:
				if (Load_MSCI(vqap) != VQAERR_NONE) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_READ);
				}
				break;
			#endif

			default:
				if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
						(void *)SEEK_CUR, PADSIZE(chunk.size))) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_SEEK);
				}
				break;
		}
	}

	if ((header->ColorMode == 0) && (vqap->PaletteInfo.Header.Count == 0)) {
		vqap->PaletteInfo.Header.Count = (unsigned short) VQA_NumFramesWithPalettes(vqap);
	}

	#if(CONFIG_VBIBIT)
	if (config->VBIBit == -1) {
		#if(USE_VGA)
		config->VBIBit = TestVBIBit();
		#else
		config->VBIBit = 0;
		#endif
	}
	#endif

	VQA_Reset((VQAHandle *)vqap);

	if ((header->Flags & VQAHDF_AUDIO) == 0) {
		config->OptionFlags &= (~VQAOPTF_AUDIO);
	}

	#if(VQAAUDIO_ON)
	if (config->OptionFlags & VQAOPTF_AUDIO) {
		if (config->AudioHandler == NULL) {
			VQA_Close((VQAHandle *)vqap);
			return (VQAERR_NOAHANDL);
		}

		audio = &vqap->Audio;

		if (config->OptionFlags & VQAOPTF_ALTAUDIO) {
			vqap->SampleRate = header->AltSampleRate;
			vqap->Channels = header->AltChannels;
			vqap->BitsPerSample = header->AltBitsPerSample;
		} else {
			vqap->SampleRate = header->SampleRate;
			vqap->Channels = header->Channels;
			vqap->BitsPerSample = header->BitsPerSample;
		}

		if (VQA_OpenAudio(vqap) != VQAERR_NONE) {
			VQA_Close((VQAHandle *)vqap);
			return (VQAERR_AUDIO);
		}

		Lock_Audio_Handler();
		audio->Flags |= VQAAUDF_MEMLOCKED;

		VQA_sosCODECInitStream(&audio->ADPCM_Info);

		#if(!ADPCM_STEREO)
		if (header->Version == VQAHD_VER1) {
			audio->ADPCM_Info.wBitSize = 8;
			audio->ADPCM_Info.dwUnCompSize = (22050L/header->FPS) * header->Frames;
			audio->ADPCM_Info.wChannels = 1;
		} else {
			audio->ADPCM_Info.wBitSize = vqap->BitsPerSample;
			audio->ADPCM_Info.dwUnCompSize = (((vqap->SampleRate / header->FPS)
					* (vqap->BitsPerSample >> 3)) * vqap->Channels) * header->Frames;

			audio->ADPCM_Info.wChannels = vqap->Channels;
		}

		audio->ADPCM_Info.dwCompSize = audio->ADPCM_Info.dwUnCompSize
				/ (audio->ADPCM_Info.wBitSize / 4);
		#endif
	} else {
		if (config->AudioHandler != NULL) {
			vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_INIT, NULL, NULL);
		}
	}
	#endif

	if (config->OptionFlags & VQAOPTF_LOOPS) {
		#if(BETTER_LOOP_CACHING)
		if ((config->OptionFlags & VQAOPTF_LOOPCACHE) && (vqap->LoopInfo.Header.Count > 0)) {
			long freemem;
			long size;

			if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SIZE, &size, 0) != 0) {
				size = 0;
			}

			vqap->LoopCache.Size = VQA_LargestLoop(vqap, size);
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_QUERYSIZE, &freemem, 0);

			if (freemem < 0) {
				if (size > 0) {
					freemem = size;
				} else {
					freemem = 0;
				}
			}

			if (vqap->LoopCache.Size > freemem) {
				vqap->LoopCache.Size = freemem;
			}

			if (vqap->LoopCache.Size > 0) {
				vqap->LoopCache.Ptr = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap,
						VQAMEM_ALLOC, NULL, vqap->LoopCache.Size);

				if (vqap->LoopCache.Ptr == NULL) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_NOMEM);
				}

				config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK,
						vqap->LoopCache.Ptr, vqap->LoopCache.Size);
				vqap->AltBufferFlags |= VQAABUFF_ALTLOOP;
				vqap->MemUsed += vqap->LoopCache.Size;
				VQA_ResetCache(vqap);
			}
		}
		#endif

		if (config->InitialLoopID >= 0) {
			#ifndef __WATCOMC__
			#pragma inline_depth(0)
			#endif
			#if(!LOOP_JUMP_DELAYED)
			if (VQA_SetLoop((VQAHandle *)vqap, config->InitialLoopID,
					config->InitialLoopIterations, 0) != VQAERR_NONE) {
			#else
			if (VQA_SetLoop((VQAHandle *)vqap, config->InitialLoopID,
					config->InitialLoopIterations, 2) != VQAERR_NONE) {
			#endif
				VQA_Close((VQAHandle *)vqap);
				return (VQAERR_SETLOOP);
			}
			#ifndef __WATCOMC__
			#pragma inline_depth()
			#endif
		} else {
			if (VQA_SetLoop_Internal((VQAHandle *)vqap, 0, vqap->StopFrame, 0, 0) != VQAERR_NONE) {
				VQA_Close((VQAHandle *)vqap);
				return (VQAERR_SETLOOP);
			}
		}

		#if(!BETTER_LOOP_CACHING)
		if ((config->OptionFlags & VQAOPTF_LOOPCACHE) && (vqap->LoopInfo.Header.Count > 0)) {
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_QUERYSIZE, &vqap->LoopCache.Size, 0);

			if (vqap->LoopCache.Size < 0) {
				if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SIZE, &vqap->LoopCache.Size, 0)) {
					vqap->LoopCache.Size = 0;
				}
			}

			if (vqap->LoopCache.Size > 0) {
				vqap->LoopCache.Ptr = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap,
						VQAMEM_ALLOC, NULL, vqap->LoopCache.Size);

				if (vqap->LoopCache.Ptr == NULL) {
					VQA_Close((VQAHandle *)vqap);
					return (VQAERR_NOMEM);
				}

				config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK,
						vqap->LoopCache.Ptr, vqap->LoopCache.Size);
				vqap->LoopCache.ID = -1;
				vqap->LoopCache.Min = -1;
				vqap->AltBufferFlags |= VQAABUFF_ALTLOOP;
				vqap->MemUsed += vqap->LoopCache.Size;
				vqap->LoopCache.Max = -1;
			}
		}
		#endif
	} else {
		vqap->LoopEndFrameMode2 = vqap->StopFrame;
	}

	if (VQA_Configure_Drawer(vqap) != VQAERR_NONE) {
		return (VQAERR_OPEN);
	}

	#if(LOOP_JUMP_DELAYED)
	if (!(config->OptionFlags & VQAOPTF_LOOPS) || (config->InitialLoopID < 0)) {
		if (PrimeBuffers((VQAHandle *)vqap) != VQAERR_NONE) {
			VQA_Close((VQAHandle *)vqap);
			return (VQAERR_READ);
		}
	}
	#else
	if (PrimeBuffers((VQAHandle *)vqap) != VQAERR_NONE) {
		VQA_Close((VQAHandle *)vqap);
		return (VQAERR_READ);
	}
	#endif

	*handle = (VQAHandle *)vqap;

	return (VQAERR_NONE);
}

// D2K: 0x004A7270
// TS: 0x006AF0C0
// RA2: 0x0077BE70
// YR: 0x007C2C60
void VQA_Close(VQAHandle *vqa)
{
	VQAHandleP *vqap;
	VQAConfig  *config;
	VQAAudio   *audio;

	vqap = (VQAHandleP *)vqa;
	config = &vqap->Config;
	audio = &vqap->Audio;

	#if(VQAAUDIO_ON)
	#if(!CLOSE_AUDIO_HEADER_TEST)
	if (config->OptionFlags & VQAOPTF_AUDIO) {
	#else
	if ((config->OptionFlags & VQAOPTF_AUDIO)
			&& (vqap->Header.Flags & (VQAHDF_AUDIO|VQAHDF_ALTAUDIO))) {
	#endif
		VQA_CloseAudio((VQAHandleP *)vqap);

		if (audio->Flags & VQAAUDF_MEMLOCKED) {
			Unlock_Audio_Handler();
			audio->Flags &= ~VQAAUDF_MEMLOCKED;
		}
	}
	#endif

	if ((vqap->Flags & VQADATF_ALTIMG) && (vqap->AltImageBuf != NULL)) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->AltImageBuf,
				vqap->AltImageWidth * vqap->AltImageHeight);
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->AltImageBuf, NULL);
	}

	FreeBuffers(vqap);
	config->StreamHandler((VQAHandle *)vqap, VQACMD_CLOSE, NULL, NULL);
	config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, (VQAHandleP *)vqap, sizeof(VQAHandleP));
	config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, (VQAHandleP *)vqap, NULL);
}

// D2K: 0x004A7310
// TS: 0x006AF160
// RA2: 0x0077BF10
// YR: 0x007C2D00
long VQA_Play(VQAHandle *vqa, long mode, int flags)
{
	VQAHandleP *vqabuf;
	VQAConfig  *config;
	VQADrawer  *drawer;
	VQAAudio   *audio;
	long       rc;
	long       i;
	#if(VQASTANDALONE)
	long       key;
	#endif

	#if(CONFIG_PLAY_CALLBACK)
	int count;
	int delta;
	#endif

	#if(INIT_LOCALS)
	rc = VQAERR_NONE;
	#endif

	vqabuf = ((VQAHandleP *)vqa);
	drawer = &vqabuf->Drawer;
	config = &vqabuf->Config;
	audio = &vqabuf->Audio;

	if (!(vqabuf->Flags & VQADATF_PRIMED)) {
		rc = VQA_ResetLastFrameNum(vqa);

		if (rc != VQAERR_NONE) {
			return (rc);
		}

		if (!(vqabuf->Flags & VQADATF_BUFCONFIG)) {
			VQA_Configure_Buffer((VQAHandleP *)vqa);
		}

		#if(VQAAUDIO_ON)
		if ((config->OptionFlags & VQAOPTF_AUDIO) && vqabuf->Audio.IsLoaded[0]) {
			VQA_StartAudio((VQAHandleP *)vqabuf);
		}
		#endif

		i = ((drawer->CurFrame->FrameNum * VQA_TIMETICKS) / config->DrawRate);

		VQA_SetTimer((VQAHandleP *)vqabuf, i);
		((VQAHandleP *)vqa)->StartTime = VQA_GetTime((VQAHandleP *)vqabuf);

		#if(VQAMONO_ON)
		if (config->OptionFlags & VQAOPTF_MONO) {
			VQA_InitMono((VQAHandleP *)vqabuf);
		}
		#endif

		vqabuf->Flags |= VQADATF_PRIMED;
	}

	#if(CONFIG_PLAY_CALLBACK)
	if (vqabuf->Config.PlayCallback != NULL) {
		count = vqabuf->Config.PlayCallback((VQAHandle *)vqabuf);
	} else {
		count = -1;
	}

	if (((VQAHandleP *)vqa)->LastCallbackCount == -1) {
		((VQAHandleP *)vqa)->LastCallbackCount = count;
		((VQAHandleP *)vqa)->MaxCallbackDelta = 0;
	} else {
		delta = count - ((VQAHandleP *)vqa)->LastCallbackCount;
		((VQAHandleP *)vqa)->LastCallbackCount = count;

		if (delta > ((VQAHandleP *)vqa)->MaxCallbackDelta) {
			((VQAHandleP *)vqa)->MaxCallbackDelta = delta;
		}
	}
	#endif

	switch (mode) {
		case VQAMODE_PAUSE:
			if ((vqabuf->Flags & VQADATF_PAUSED) == 0) {
				vqabuf->Flags |= VQADATF_PAUSED;
				((VQAHandleP *)vqa)->EndTime = VQA_GetTime((VQAHandleP *)vqabuf);

				#if(VQAAUDIO_ON)
				if (vqabuf->Audio.Flags & VQAAUDF_ISPLAYING) {
					VQA_PauseAudio((VQAHandleP *)vqabuf);
				}
				#endif

				#ifdef _DEBUG_PRINT
				DebugString("VQA_Play() - Pausing @ %ld\n", vqabuf->EndTime);
				#endif
			}

			#if(!PAUSED_REPAINT)
			rc = VQAERR_PAUSED;
			#else
			if (flags & VQAPLAYF_REPAINT) {
				drawer->Flags |= VQADRWF_REPAINT;
				drawer->Flags |= VQADRWF_FORCEDRAW;

				if ((rc = (*(vqabuf->Draw_Frame))(vqa)) == VQAERR_NONE) {
					if ((rc = User_Update(vqa)) != VQAERR_NONE) {
						vqabuf->Flags |= (VQADATF_DDONE|VQADATF_LDONE);
					} else {
						rc = drawer->LastFrameNum;
					}
				} else {
					if ((rc == VQAERR_NOBUFFER) && (vqabuf->Flags & VQADATF_LDONE)) {
						vqabuf->Flags |= (VQADATF_DDONE);
					}
				}

				drawer->Flags &= ~VQADRWF_STEP;
				drawer->Flags &= ~VQADRWF_REPAINT;
				drawer->Flags &= ~VQADRWF_FORCEDRAW;
			} else {
				rc = VQAERR_PAUSED;
			}
			#endif

			break;

		case VQAMODE_RUN:
		case VQAMODE_WALK:
		default:
			if (vqabuf->Flags & VQADATF_PAUSED) {
				vqabuf->Flags &= ~VQADATF_PAUSED;

				#if(VQAAUDIO_ON)
				if (config->OptionFlags & VQAOPTF_AUDIO) {
					VQA_StartAudio((VQAHandleP *)vqabuf);
				}
				#endif

				VQA_SetTimer((VQAHandleP *)vqabuf, ((VQAHandleP *)vqa)->EndTime);

				#ifdef _DEBUG_PRINT
				DebugString("VQA_Play() - Restarting @ %ld\n", VQA_GetTime((VQAHandleP *)vqabuf));
				#endif
			}

			while ((vqabuf->Flags & (VQADATF_DDONE|VQADATF_LDONE))
					!= (VQADATF_DDONE|VQADATF_LDONE)) {
				if (!(vqabuf->Flags & VQADATF_LDONE)) {
					if ((rc = VQA_LoadFrame(vqabuf, 0)) == VQAERR_NONE) {
						((VQAHandleP *)vqa)->LoadedFrames++;
					}
					else {
						if ((rc != VQAERR_NOBUFFER) && (rc != VQAERR_SLEEPING)) {
							vqabuf->Flags |= VQADATF_LDONE;
						}
					}

					#if(WAITFILL_AUDIO)
					if (config->OptionFlags & VQAOPTF_WAITFILL) {
						if ((rc == VQAERR_NOBUFFER) || (vqabuf->Flags & VQADATF_LDONE)) {
							if (vqabuf->Flags & VQADATF_AUDIOSYNC) {
								#ifdef _DEBUG_PRINT
								DebugString("VQA_Play() - Drawer waitfill\n");
								#endif

								#if(NOSKIP_FRAMESTALL)
								if (!(vqabuf->Flags & VQADATF_FRAMESTALL)) {
								#else
								{
								#endif
									vqabuf->Flags |= VQADATF_REFILLED;

									if (config->OptionFlags & VQAOPTF_AUDIO) {
										#ifdef _DEBUG_PRINT
										DebugString("VQA_Play() - Waitfill StartAudio\n");
										#endif
										VQA_StartAudio(vqabuf);
									}
								}
							}
						} else if (!(vqabuf->Flags & VQADATF_LDONE)) {
							if (audio->Flags & VQAAUDF_ISSTARVED) {
								#ifdef _DEBUG_PRINT
								DebugString("VQA_Play() - Loader waitfill\n");
								#endif

								if (vqabuf->Audio.Flags & VQAAUDF_ISPLAYING) {
									#ifdef _DEBUG_PRINT
									DebugString("VQA_Play() - Waitfill PauseAudio\n");
									#endif
									VQA_PauseAudio(vqabuf);
								}

								vqabuf->Flags |= VQADATF_AUDIOSYNC;
								audio->Flags &= ~VQAAUDF_ISSTARVED;
							}
						}
					}
					#endif
				}

				if ((config->DrawFlags & VQACFGF_NODRAW) == 0) {
					#if(WAITFILL_AUDIO)
					if (config->OptionFlags & VQAOPTF_WAITFILL) {
						if (vqabuf->Flags & VQADATF_AUDIOSYNC) {
							if (vqabuf->Flags & VQADATF_REFILLED) {
								vqabuf->Flags &= ~VQADATF_AUDIOSYNC;
								vqabuf->Flags &= ~VQADATF_REFILLED;
							#if(NOSKIP_FRAMESTALL)
							} else if ((vqabuf->Flags & VQADATF_FRAMESTALL) == 0) {
							#else
							} else {
							#endif
								rc = VQAERR_NOT_TIME;
								break;
							}
						}
					}
					#endif

					if (flags & VQAPLAYF_STEP) {
						drawer->Flags |= VQADRWF_STEP;
					} else if (flags & VQAPLAYF_REPAINT) {
						drawer->Flags |= VQADRWF_REPAINT;
					}

					if ((rc = ((VQAHandleP *)vqabuf)->Draw_Frame((VQAHandle *)vqabuf)) == VQAERR_NONE) {
						if (!(drawer->Flags & VQADRWF_HOLD)) {
							((VQAHandleP *)vqa)->DrawnFrames++;
						}

						#ifdef WIN32never
						curframe = drawer->CurFrame;
						pal = curframe->Palette;
						palsize = curframe->PaletteSize;
						slowpal = (config->OptionFlags & VQAOPTF_SLOWPAL) ? 1 : 0;

						if ((curframe->Flags & VQAFRMF_PALETTE)
								|| (drawer->Flags & VQADRWF_SETPAL)) {
							setpalette = TRUE;
						}else{
							setpalette = FALSE;
						}
						#endif

						if ((rc = User_Update((VQAHandle *)vqabuf)) != VQAERR_NONE) {
							vqabuf->Flags |= (VQADATF_DDONE|VQADATF_LDONE);
						} else {
							rc = drawer->LastFrameNum;
						}
						#ifdef WIN32never

						if (setpalette) {
							SetPalette(pal, palsize, slowpal);
							curframe->Flags &= ~VQAFRMF_PALETTE;
							drawer->Flags &= ~VQADRWF_SETPAL;
 						}
						#endif

					}else {
						if ((rc == VQAERR_NOBUFFER) && (vqabuf->Flags & VQADATF_LDONE)) {
							vqabuf->Flags |= VQADATF_DDONE;
						}
					}

					drawer->Flags &= ~VQADRWF_STEP;
					drawer->Flags &= ~VQADRWF_REPAINT;
				} else {
					vqabuf->Flags |= VQADATF_DDONE;
					drawer->CurFrame->Flags = 0L;
					drawer->CurFrame = drawer->CurFrame->Next;
				}

				#if(VQAMONO_ON)
				if (config->OptionFlags & VQAOPTF_MONO) {
					VQA_UpdateMono((VQAHandleP *)vqabuf);
				}
				#endif

				if (mode == VQAMODE_WALK) {
					break;
				}
				#if(VQASTANDALONE)
				else {
					if (config->OptionFlags & VQAOPTF_STEP) {
						while ((key = Check_Key()) == 0);
						Get_Key();

						if (key == 27) {
							break;
						}
					}

					if ((key = Check_Key()) != 0) {
						mode = VQAMODE_STOP;
						break;
					}
				}
				#endif
			}
			break;
	}

	if (((vqabuf->Flags & (VQADATF_DDONE|VQADATF_LDONE))
			== (VQADATF_DDONE|VQADATF_LDONE)) || (mode == VQAMODE_STOP)) {
		((VQAHandleP *)vqa)->EndTime = VQA_GetTime((VQAHandleP *)vqabuf);

		#if(VQAAUDIO_ON)
		if (vqabuf->Audio.Flags & VQAAUDF_ISPLAYING) {
			VQA_StopAudio((VQAHandleP *)vqabuf);
		}
		#endif

		rc = VQAERR_EOF;
	}

	return (rc);
}

// D2K: 0x004A76F0
// TS: 0x006AF530
// RA2: 0x0077C2E0
// YR: 0x007C30D0
long VQA_SeekFrame(VQAHandle *vqa, long framenum, long fromwhere)
{
	VQAHandleP   *vqap;
	VQALoader    *loader;
	VQAHeader    *header;
	VQAFrameNode *frame;
	VQAConfig    *config;
	long         rc;

	#if(VQAAUDIO_ON)
	VQAAudio *audio;
	long     audio_on;
	#endif

	VQABool haspal;
	VQABool preloadaudio;

	#if(LOOP_CODEBOOK)
	VQABool skipcodebook;
	#endif

	rc = VQAERR_NONE;

	vqap = (VQAHandleP *)vqa;
	loader = &vqap->Loader;
	header = &vqap->Header;
	config = &vqap->Config;

	frame = loader->CurFrame;

	#if(VQAAUDIO_ON)
	audio = &vqap->Audio;

	audio_on = (audio->Flags & VQAAUDF_ISPLAYING);

	if (audio_on) {
		VQA_StopAudio(vqap);
	}
	#endif

	if ((framenum > vqap->StopFrame) || (vqap->Foff == NULL)) {
		rc = VQAERR_SEEK;
		return (rc);
	}

	#if(BETTER_LOOP_CACHING)
	VQA_ResetCache(vqap);
	#endif

	#if(RESYNC_TIMER)
	VQA_ResetLastFrameNum(vqa);
	#endif

	haspal = false;

	if ((header->ColorMode == 0) && !VQA_IsFrameStartOfLoop(vqap, framenum)) {
		rc = VQA_ReloadPalette(vqap, framenum, true);

		if (rc == VQAERR_NONE) {
			if (frame->Flags & VQAFRMF_PALETTE) {
				haspal = true;
			}
		}
	}

	if (rc == VQAERR_NONE) {
		#if(LOOP_CODEBOOK)
		loader->CurFrameNum = framenum;
		#endif

		if (header->Flags & VQAHDF_SNDJUMP) {
			preloadaudio = false;
		} else {
			preloadaudio = true;
		}

		#if(LOOP_CODEBOOK)
		rc = VQA_SeekGroup(vqap, framenum, header->Groupsize, preloadaudio, 1, skipcodebook);
		#else
		rc = VQA_SeekGroup(vqap, framenum, header->Groupsize, preloadaudio, 1);
		#endif
	}

	#if(!RESYNC_TIMER)
	if (rc == VQAERR_NONE) {
		if (config->StreamHandler((VQAHandle *)vqap, VQACMD_SEEK,
				(void *)SEEK_SET, VQAFRAME_OFFSET(vqap->Foff[framenum]))) {
			rc = VQAERR_SEEK;
		}

		loader->CurFrameNum = framenum;
	}
	#endif

	if (rc == VQAERR_NONE) {
		#if(RESYNC_TIMER)
		loader->CurFrameNum = framenum;
		#endif

		loader->CurFrame->Flags = 0;

		if (haspal) {
			loader->CurFrame->Flags |= VQAFRMF_PALETTE;
		}

		frame = loader->CurFrame->Next;

		while (frame != loader->CurFrame) {
			frame->Flags = 0;
			frame = frame->Next;
		}

		vqap->Drawer.CurFrame = loader->CurFrame;

		rc = PrimeBuffers((VQAHandle *)vqap);

		if ((rc == VQAERR_NONE) || (rc == VQAERR_EOF)) {
			rc = framenum;

			#if(RESYNC_TIMER)
			VQA_SetTimer(vqap, VQA_TIMETICKS * framenum / config->DrawRate);
			#endif
		}
	}

	return (rc);
}

// D2K: 0x004A7850
// TS: 0x006AF690
// RA2: 0x0077C440
// YR: 0x007C3230
long VQA_SetUnVQ(VQAHandle *vqa, UNVQ_FUNC unvq1, UNVQ_FUNC unvq2)
{
	VQAHandleP *vqap;

	vqap = (VQAHandleP *)vqa;

	if (unvq1 != NULL) {
		vqap->UnVQ1 = unvq1;
	} else {
		vqap->UnVQ1 = UnVQ_Nop;
	}

	if (unvq2 != NULL) {
		vqap->UnVQ2 = unvq2;
	} else {
		vqap->UnVQ2 = UnVQ_Nop;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A7890
// TS: 0x006AF6D0
// RA2: 0x0077C480
// YR: 0x007C3270
long VQA_Set_DrawBuffer(VQAHandle *vqa, unsigned char *buffer, unsigned long width,
		unsigned long height, long xpos, long ypos)
{
	long      origin;
	VQAHeader *header;
	VQADrawer *drawer;
	VQAConfig *config;

	#if(SET_DRAWBUFFER_HICOLOR)
	long x;
	long y;
	#endif

	header = &((VQAHandleP *)vqa)->Header;
	drawer = &((VQAHandleP *)vqa)->Drawer;
	config = &((VQAHandleP *)vqa)->Config;
	origin = (config->DrawFlags & VQACFGF_ORIGIN);

	if (width == 0) {
		width = header->ImageWidth;
	}

	if (height == 0) {
		height = header->ImageHeight;
	}

	if ((xpos < 0) && (ypos < 0)) {
		if (config->DrawFlags & VQACFGF_OFFSET) {
			if (config->DrawFlags & VQACFGF_HALFSIZE) {
				drawer->X1 = (header->Xpos / 2);
				drawer->Y1 = (header->Ypos / 2);
			} else {
				drawer->X1 = header->Xpos;
				drawer->Y1 = header->Ypos;
			}
		} else {
			if (config->DrawFlags & VQACFGF_HALFSIZE) {
				drawer->X1 = (width - (header->ImageWidth / 2)) / 2;
				drawer->Y1 = (height - (header->ImageHeight / 2)) / 2;
			} else {
				drawer->X1 = (width - header->ImageWidth) / 2;
				drawer->Y1 = (height - header->ImageHeight) / 2;
			}
		}
	} else {
		if (config->DrawFlags & VQACFGF_HALFSIZE) {
			xpos /= 2;
			ypos /= 2;
		}

		switch (origin) {
			default:
			case VQACFGF_TOPLEFT:
				drawer->X1 = xpos;
				drawer->Y1 = ypos;
				break;

			case VQACFGF_BOTLEFT:
				drawer->X1 = xpos;
				drawer->Y1 = (height - ypos);
				break;

			case VQACFGF_BOTRIGHT:
				drawer->X1 = (width - xpos);
				drawer->Y1 = (height - ypos);
				break;

		}
	}

	if ((drawer->X1 < 0) || (drawer->Y1 < 0) || ((unsigned)drawer->X1 >= width)
			|| ((unsigned)drawer->Y1 >= height)) {
		return (VQAERR_SETBUFFR);
	}

	#if(!SET_DRAWBUFFER_HICOLOR)
	drawer->ImageWidth = width;
	drawer->ImageBuf = buffer;
	drawer->ImageHeight = height;
	drawer->ScreenOffset = ((width * drawer->Y1) + drawer->X1);
	#else
	x = drawer->X1;
	y = drawer->Y1;

	if ((header->ColorMode == 1) || (header->ColorMode == 4)) {
		x *= 2;
		y *= 2;
	}

	#if(!SET_DRAWBUFFER_NULL_TEST)
	drawer->ImageBuf = buffer;
	#endif
	drawer->ImageWidth = width;
	drawer->ImageHeight = height;
	drawer->ScreenOffset = ((width * y) + x);
	#endif

	#if(!SET_DRAWBUFFER_NULL_TEST)
	((VQAHandleP *)vqa)->ImageBuf = buffer;
	#else
	if (buffer != NULL) {
		drawer->ImageBuf = buffer;
		((VQAHandleP *)vqa)->ImageBuf = buffer;
	}
	#endif

	((VQAHandleP *)vqa)->Flags |= VQADATF_BUFCONFIG;
	return (VQAERR_NONE);
}

// D2K: 0x004A7A50
// TS: 0x006AF890
// RA2: 0x0077C640
// YR: 0x007C3430
long VQA_SetLoop(VQAHandle *vqa, int id, int iterations, int mode)
{
	VQAHandleP        *vqap;
	VQALoopInfo       *info;
	VQALoopInfo::DATA *data;
	int               start;
	int               end;
	long              rc;

	vqap = (VQAHandleP *)vqa;
	info = &vqap->LoopInfo;

	if ((id >= vqap->LoopInfo.Header.Count) || (id < 0)) {
		return (VQAERR_SETLOOP);
	}

	if ((vqap->Config.OptionFlags & VQAOPTF_AUDIO) && (vqap->LoopInfo.Header.Count == 0)) {
		return (VQAERR_SETLOOP);
	}

	data = &vqap->LoopInfo.Data[id];
	start = data->StartFrame;
	end = data->EndFrame;
	vqap->LoopID = id;
	rc = VQA_SetLoop_Internal(vqa, start, end, iterations, mode);

	if (rc == VQAERR_NONE) {
		vqap->LoopID = id;
	}

	return (rc);
}

// D2K: 0x004A7AD0
// TS: 0x006AF910
// RA2: 0x0077C6C0
// YR: 0x007C34B0
long VQA_SetLoop_Internal(VQAHandle *vqa, int start, int end, int iterations, int mode)
{
	VQAHandleP *vqap;
	long       rc;

	vqap = (VQAHandleP *)vqa;
	rc = VQAERR_NONE;

	#if(!LOOP_JUMP_DELAYED)
	if ((start < vqap->NumFrames) && (end < vqap->NumFrames) && (start < end) && (mode >= VQALOOP_NORMAL)
			&& (mode < VQALOOP_3)) {
		vqap->StopFrame = end;

		if (iterations < 0) {
			iterations = INFINITE_LOOP;
		}

		if ((vqap->LoopIterations == 0) && (mode == VQALOOP_JUMP)) {
			mode = VQALOOP_2;
		}

		if (mode != VQALOOP_2) {
			if (vqap->Flags & VQADATF_LOOPED) {
				vqap->LoopStartFrame1 = start;
				start = vqap->LoopStartFrame0;

				if (mode == VQALOOP_NORMAL) {
					vqap->LoopEndFrameNormal = end;
					end = vqap->LoopEndFrameMode2;
				} else {
					vqap->LoopEndFrameNormal = vqap->LoopEndFrameMode2;
				}
			} else {
				vqap->LoopStartFrame2 = start;
				vqap->LoopEndFrame2 = end;
			}
		}

		vqap->LoopStartFrame0 = start;
		vqap->LoopIterations = iterations;

		if (mode == VQALOOP_JUMP) {
			vqap->LoopEndFrameJump = end;
		} else {
			vqap->LoopEndFrameMode2 = end;

			if (mode == VQALOOP_2) {
				if (VQA_SeekFrame((VQAHandle *)vqa, start, 0) >= VQAERR_OK) {
					rc = VQAERR_NONE;
				} else {
					rc = VQAERR_SETLOOP;
				}
			}
		}
	} else {
		rc = VQAERR_SETLOOP;
	}

	return (rc);
	#else
	if ((start < vqap->NumFrames) && (end < vqap->NumFrames) && (start < end) && (mode >= VQALOOP_NORMAL)
			&& (mode < VQALOOP_3)) {
		if (iterations < 0) {
			iterations = INFINITE_LOOP;
		}

		if ((vqap->LoopIterations == 0) && (mode == VQALOOP_JUMP)) {
			mode = VQALOOP_2;
		}

		if (mode != VQALOOP_2) {
			if (vqap->Flags & VQADATF_LOOPED) {
				if (mode == VQALOOP_NORMAL) {
					vqap->LoopStartFrame1 = start;
					vqap->LoopEndFrameNormal = end;
					end = vqap->LoopEndFrameMode2;
				} else {
					vqap->LoopStartFrame1 = start;
					start = vqap->LoopStartFrame0;
					vqap->LoopEndFrameNormal = vqap->LoopEndFrameMode2;
				}
			} else {
				vqap->LoopStartFrame2 = start;
				vqap->LoopEndFrame2 = end;
			}
		}

		vqap->LoopStartFrame0 = start;

		if (mode == VQALOOP_JUMP) {
			vqap->LoopIterationsJump = iterations;
			vqap->LoopEndFrameJump = end;
		} else {
			vqap->LoopIterations = iterations;

			if (mode == VQALOOP_2) {
				vqap->LoopEndFrameMode2 = end;
				vqap->StopFrame = end;
				if (VQA_SeekFrame((VQAHandle *)vqa, start, 0) >= VQAERR_OK) {
					rc = VQAERR_NONE;
				} else {
					rc = VQAERR_SETLOOP;
				}
			}
		}
	} else {
		rc = VQAERR_SETLOOP;
	}

	return (rc);
	#endif
}

// D2K: 0x004A7BE0
// TS: 0x006AFA10
// RA2: 0x0077C7C0
// YR: 0x007C35B0
int VQA_GetLoopCount(VQAHandleP *vqap)
{
	return (vqap->LoopInfo.Header.Count);
}

// D2K: 0x004A7BF0
// TS: 0x006AFA20
// RA2: 0x0077C7D0
// YR: 0x007C35C0
void VQA_Reset(VQAHandle *vqa)
{
	VQAHandleP *vqap;

	vqap = (VQAHandleP *)vqa;

	vqap->LoadedFrames = 0;
	vqap->DrawnFrames = 0;
	vqap->StartTime = 0;
	vqap->EndTime = 0;
	vqap->Flags = 0;
	vqap->StopFrame = vqap->Header.Frames - 1;
	vqap->LoopIterations = 0;
	vqap->LoopID = -1;
	vqap->LoopStartFrame0 = -1;
	vqap->LoopEndFrameMode2 = vqap->StopFrame;
	vqap->LoopEndFrameJump = -1;
	#if(LOOP_JUMP_DELAYED)
	vqap->LoopIterationsJump = -1;
	#endif
	vqap->LoopStartFrame1 = -1;
	vqap->LoopEndFrameNormal = -1;
	vqap->LoopStartFrame2 = -1;
	vqap->LoopEndFrame2 = vqap->LoopEndFrameMode2;

	#if(CONFIG_PLAY_CALLBACK)
	vqap->LastCallbackCount = -1;
	vqap->MaxCallbackDelta = 0;
	#endif

	#if(!BETTER_LOOP_CACHING)
	vqap->LoopCache.ID = -1;
	vqap->LoopCache.Min = -1;
	vqap->LoopCache.Max = -1;
	#endif

	#if(WAITFILL_AUDIO && VQAAUDIO_ON)
	vqap->Audio.Flags &= ~(VQAAUDF_ISREPEATING|VQAAUDF_ISENDOFFILE|VQAAUDF_ISDONE|VQAAUDF_ISSTARVED);
	vqap->Audio.NextBlock = 0;
	vqap->Audio.CurBlock = -1;
	vqap->Audio.BufferPosition = 0;
	vqap->RepeatedBuffers = 0;
	#endif

	#if(BETTER_LOOP_CACHING)
	VQA_ResetCache(vqap);
	#endif
}

#if(BETTER_LOOP_CACHING)
// D2K: 0x004A7CA0
// TS: 0x006AFAD0
// RA2: 0x0077C880
// YR: 0x007C3670
void VQA_ResetCache(VQAHandleP *vqap)
{
	vqap->LoopCache.ID = -1;
	vqap->LoopCache.Min = -1;
	vqap->LoopCache.Max = -1;
}
#endif

// D2K: 0x004A7CC0
// TS: 0x006AFAF0
// RA2: 0x0077C8A0
// YR: 0x007C3690
long VQA_SetStop(VQAHandle *vqa, long stop)
{
	VQAHandleP *vqap;
	long       oldstop;
	VQAHeader  *header;

	vqap = (VQAHandleP *)vqa;
	oldstop = -1;

	header = &vqap->Header;

	if ((stop > 0) && (header->Frames >= stop)) {
		oldstop = vqap->StopFrame;
		vqap->StopFrame = (unsigned short)stop;
	}

	return (oldstop);
}

// D2K: 0x004A7D00
// TS: 0x006AFB20
// RA2: 0x0077C8D0
// YR: 0x007C36C0
char *VQA_Version(void)
{
	return (VQA_VERSION);
}

// D2K: 0x004A7D10
// TS: 0x006AFB30
// RA2: 0x0077C8E0
// YR: 0x007C36D0
long VQA_GetClipping(VQAHandleP *vqap, int &clipw, long &cliph)
{
	if (vqap->Clipper.Width > 0) {
		clipw = vqap->Clipper.Width;
		cliph = vqap->Clipper.Height;
	} else {
		clipw = vqap->ImageWidth;
		cliph = vqap->ImageHeight;
	}

	return (VQAERR_NONE);
}

// D2K: 0x004A7D50
// TS: 0x006AFB70
// RA2: 0x0077C920
// YR: 0x007C3710
long VQA_GetBlockInfo(VQAHandle *vqa, long &blockw, long &blockh, long &clrmode)
{
	VQAHandleP *vqap;
	VQAHeader  *header;

	vqap = (VQAHandleP *)vqa;

	header = &vqap->Header;

	blockw = header->BlockWidth;
	blockh = header->BlockHeight;
	clrmode = header->ColorMode;

	return (VQAERR_NONE);
}

// D2K: 0x004A7D90
// TS: 0x006AFBA0
// RA2: 0x0077C950
// YR: 0x007C3740
char *VQA_IDString(void)
{
	return (VQA_IDSTRING);
}

// D2K: 0x004A7DA0
// TS: 0x006AFBB0
// RA2: 0x0077C960
// YR: 0x007C3750
long User_Update(VQAHandle *vqa)
{
	VQAFrameNode *curframe;
	VQADrawer    *drawer;
	VQAConfig    *config;
	long         rc;

	rc = 0;

	drawer = &((VQAHandleP *)vqa)->Drawer;
	config = &((VQAHandleP *)vqa)->Config;
	curframe = ((VQAHandleP *)vqa)->Flipper.CurFrame;

	if (config->EventHandler != NULL) {
		if (curframe->Flags & VQAFRMF_LOOPED) {
			config->EventHandler(vqa, VQAEVENT_LOOPED,
					(void *)curframe->FrameNum, ((VQAHandleP *)vqa)->LoopID);
			curframe->Flags &= ~VQAFRMF_LOOPED;
		}

		if (curframe->Flags & VQAFRMF_LOOPJMP) {
			config->EventHandler(vqa, VQAEVENT_LOOPJUMP,
					(void *)curframe->FrameNum, ((VQAHandleP *)vqa)->LoopID);
			curframe->Flags &= ~VQAFRMF_LOOPJMP;
		}

		if (curframe->Flags & VQAFRMF_CHUNKS) {
			VQA_DispatchFrameChunks((VQAHandleP *)vqa, curframe->FrameNum);
			curframe->Flags &= ~VQAFRMF_CHUNKS;
		}
	}

	rc = ((VQAHandleP *)vqa)->Page_Flip(vqa);

	((VQAHandleP *)vqa)->Flipper.LastFrameNum = curframe->FrameNum;

	if (!(drawer->Flags & VQADRWF_HOLD)) {
		curframe->PrevFlags = curframe->Flags;
		curframe->Flags = 0;
	} else {
		#if(PAUSED_REPAINT)
		if (drawer->Flags & VQADRWF_FORCEDRAW) {
			curframe->Flags |= VQAFRMF_11;
			drawer->Flags &= ~VQADRWF_FORCEDRAW;
		}
		#endif
		drawer->Flags &= ~VQADRWF_HOLD;
	}

	return (rc);
}

// D2K: 0x004A7E80
// TS: 0x006AFC80
// RA2: 0x0077CA30
// YR: 0x007C3820
long VQA_NumFramesWithPalettes(VQAHandleP *vqap)
{
	long num;
	int  i;

	num = 0;

	for (i = 0; i < vqap->NumFrames; i++) {
		if (vqap->Foff[i] & VQAFINF_PAL) {
			num++;
		}
	}

	return (num);
}

// D2K: 0x004A7EB0
// TS: 0x006AFCA0
// RA2: 0x0077CA50
// YR: 0x007C3840
long VQA_GetXYPos(VQAHandleP *vqap, int &x, long &y)
{
	VQAHeader *header;

	header = &vqap->Header;

	x = header->Xpos;
	y = header->Ypos;

	return (VQAERR_NONE);
}

// D2K: 0x004A7EE0
// TS: 0x006AFCC0
// RA2: 0x0077CA70
// YR: 0x007C3860
#if(BETTER_LOOP_CACHING)
long VQA_LargestLoop(VQAHandleP *vqap, long filesize)
{
	VQALoopInfo::HEADER *infohdr;
	long                largest;
	int                 count;
	int                 i;

	infohdr = &vqap->LoopInfo.Header;
	largest = 0;

	count = infohdr->Count;

	for (i = 0; i < count; i++) {
		VQALoopInfo::DATA *data = &vqap->LoopInfo.Data[i];
		int               start = data->StartFrame;
		int               stop = data->EndFrame;
		long              startoffset;
		long              endoffset;
		long              size = 0;

		if (stop != vqap->NumFrames - 1) {
			endoffset = VQAFRAME_OFFSET(vqap->Foff[stop + 1]);
			startoffset = VQAFRAME_OFFSET(vqap->Foff[start]);
			size = endoffset - startoffset;
		} else if (filesize > 0) {
			endoffset = filesize;
			startoffset = VQAFRAME_OFFSET(vqap->Foff[start]);
			size = endoffset - startoffset;
		} else {
			endoffset = VQAFRAME_OFFSET(vqap->Foff[stop]);
			startoffset = VQAFRAME_OFFSET(vqap->Foff[start]);
			size = endoffset - startoffset;
		}

		if (size > largest) {
			largest = size;
		}
	}

	return (largest);
}
#endif
