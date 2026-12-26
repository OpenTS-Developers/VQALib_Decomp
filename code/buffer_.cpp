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

#include "vqaplayp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vqamem.h"

static void VQA_BufferPrepareLoop(VQAHandleP *vqap, long *startextra, long *endextra);

// D2K: 0x004AC200
// TS: 0x006A9AF0
// RA2: 0x007768A0
// YR: 0x007BD690
long AllocBuffers(VQAHandleP *vqap)
{
	long         startextra;
	long         i;
	long         endextra;
	VQACBNode    *cbnode;
	VQACBNode    *this_cb;
	VQAFrameNode *framenode;
	VQAFrameNode *this_frame;
	VQAConfig    *config;
	VQAHeader    *header;
	long         groupsize;
	int          newcbcount;

	#if(!BUFFER_SPARE_BYTES)
	long          padded_cb_size;
	long          padded_ptr_size;
	#else
	unsigned long maxptr;
	#endif

	config = &vqap->Config;
	header = &vqap->Header;

	if (config->NumFrameBufs == 0) {
		return (VQAERR_NOMEM);
	}

	vqap->CBBufferSize = ALIGNUP(header->CBentries * header->BlockWidth * header->BlockHeight + 1, 4);

	if ((header->ColorMode == 1) || (header->ColorMode == 4)) {
		vqap->CBBufferSize *= 2;
	}

	if (header->MaxCBSize > vqap->CBBufferSize) {
		return (VQAERR_OPEN);
	}

	if (header->MaxCBSize == 0) {
		header->MaxCBSize = vqap->CBBufferSize;
	}

	if (config->NumCBBufs <= 0) {
		if (vqap->CodebookInfo.Header.Count > 0) {
			groupsize = vqap->CodebookInfo.Header.Groupsize;
		} else {
			groupsize = vqap->Header.Groupsize;
		}

		if (groupsize == vqap->NumFrames) {
			config->NumCBBufs = 1;
		} else {
			newcbcount = 0;

			if (config->NumFrameBufs > 1) {
				newcbcount = (config->NumFrameBufs - 2) / groupsize + 1;

				if (config->OptionFlags & VQAOPTF_LOOPS) {
					if (vqap->LoopInfo.Header.Count == 0) {
						newcbcount++;
						newcbcount++;
					} else {
						VQA_BufferPrepareLoop(vqap, &startextra, &endextra);

						if (startextra != 0) {
							newcbcount++;
						}

						if (endextra != 0) {
							newcbcount++;
						}
					}
				}
			}

			config->NumCBBufs = newcbcount + 2;
		}
	}

	#if(!BUFFER_SPARE_BYTES)
	padded_cb_size = config->NumCBBufs * (vqap->CBBufferSize + 1024);

	if ((long)(config->NumCBBufs * header->MaxCBSize + vqap->CBBufferSize) < padded_cb_size) {
		vqap->AltBufferFlags |= VQAABUFF_ALTCB;
		vqap->Max_CB_Size = ALIGNUP(header->MaxCBSize + 11, 4);
		vqap->AltCBBuffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
				NULL, vqap->CBBufferSize);

		if (vqap->AltCBBuffer == NULL) {
			FreeBuffers(vqap);
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->AltCBBuffer, vqap->CBBufferSize);
		vqap->MemUsed += vqap->CBBufferSize;
	} else {
		vqap->AltBufferFlags &= ~VQAABUFF_ALTCB;
		vqap->Max_CB_Size = ALIGNUP(vqap->CBBufferSize + 1025, 4);
	}
	#else
	vqap->AltBufferFlags |= VQAABUFF_ALTCB;
	/// #TODO whats 13?
	vqap->Max_CB_Size = ALIGNUP(header->MaxCBSize + 13, 4);

	vqap->AltCBBuffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
			NULL, vqap->CBBufferSize);

	if (vqap->AltCBBuffer == NULL) {
		FreeBuffers(vqap);
		return (VQAERR_NOMEM);
	}

	config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->AltCBBuffer, vqap->CBBufferSize);
	vqap->MemUsed += vqap->CBBufferSize;
	#endif

	#if(INIT_LOCALS)
	cbnode = NULL;
	this_cb = NULL;
	#endif

	for (i = 0; i < config->NumCBBufs; i++) {
		cbnode = (VQACBNode *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL,
				(sizeof(VQACBNode) + vqap->Max_CB_Size));

		if (cbnode == NULL) {
			FreeBuffers(vqap);
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, cbnode,
				(sizeof(VQACBNode) + vqap->Max_CB_Size));

		vqap->MemUsed += (long)(sizeof(VQACBNode) + vqap->Max_CB_Size);

		memset(cbnode, 0, sizeof(VQACBNode));
		cbnode->Buffer = (unsigned char *)cbnode + sizeof(VQACBNode);

		#if(INIT_LOCALS)
		if (this_cb == NULL) {
		#else
		if (i == 0) {
		#endif
			vqap->CBData = cbnode;
			this_cb = cbnode;
		} else {
			this_cb->Next = cbnode;
			#if(LOOP_CODEBOOK)
			cbnode->Prev = this_cb;
			#endif
			this_cb = cbnode;
		}
	}

	#if(INIT_LOCALS)
	if (cbnode != NULL)
	#endif
	{
		cbnode->Next = vqap->CBData;
		#if(LOOP_CODEBOOK)
		vqap->CBData->Prev = cbnode;
		#endif
	}

	vqap->Loader.CurCB = vqap->CBData;
	vqap->Loader.FullCB = vqap->CBData;

	#if(BUFFER_SPARE_BYTES)
	vqap->Max_CB_Size -= 4;

	vqap->Max_Pal_Size = ALIGNUP(1024 - 4, 4);
	#else
	vqap->Max_Pal_Size = ALIGNUP(1024 - 8, 4);
	#endif

	vqap->PtrBufferSize = ALIGNUP((header->ImageWidth / header->BlockWidth)
			* (header->ImageHeight / header->BlockHeight)
			* sizeof(short) + 1, 4);

	#if(!BUFFER_SPARE_BYTES)
	if (header->MaxFramesize == 0) {
		header->MaxFramesize = vqap->PtrBufferSize;
	}

	padded_ptr_size = (vqap->PtrBufferSize + 1024) * config->NumFrameBufs;

	if ((long)vqap->PtrBufferSize + config->NumFrameBufs * header->MaxFramesize < padded_ptr_size) {
		vqap->AltBufferFlags |= VQAABUFF_ALTPTR;
		vqap->Max_Ptr_Size = ALIGNUP(header->MaxFramesize + 1, 4);
		vqap->AltPtrBuffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
				NULL, vqap->PtrBufferSize);

		if (vqap->AltPtrBuffer == NULL) {
			FreeBuffers(vqap);
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->AltPtrBuffer, vqap->PtrBufferSize);
		vqap->MemUsed += vqap->PtrBufferSize;
	} else {
		vqap->AltBufferFlags &= ~VQAABUFF_ALTPTR;
		vqap->Max_Ptr_Size = ALIGNUP(vqap->PtrBufferSize + 1025, 4);
	}
	#else

	if (header->MaxFramesize == 0) {
		maxptr = vqap->PtrBufferSize;
	} else {
		maxptr = header->MaxFramesize;

		if (header->Version > 2) {
			maxptr <<= 8;
		}
	}

	vqap->AltBufferFlags |= VQAABUFF_ALTPTR;
	vqap->Max_Ptr_Size = ALIGNUP(maxptr + 5, 4);

	vqap->AltPtrBuffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
			NULL, vqap->PtrBufferSize);

	if (vqap->AltPtrBuffer == NULL) {
		FreeBuffers(vqap);
		return (VQAERR_NOMEM);
	}

	config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->AltPtrBuffer, vqap->PtrBufferSize);
	vqap->MemUsed += vqap->PtrBufferSize;
	#endif

	#if(INIT_LOCALS)
	framenode = NULL;
	this_frame = NULL;
	#endif

	for (i = 0; i < config->NumFrameBufs; i++) {
		framenode = (VQAFrameNode *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL,
				(sizeof(VQAFrameNode) + vqap->Max_Ptr_Size + vqap->Max_Pal_Size));

		if (framenode == NULL) {
			FreeBuffers(vqap);
			return (VQAERR_NOMEM);
		}

		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, framenode,
				sizeof(VQAFrameNode) + vqap->Max_Ptr_Size + vqap->Max_Pal_Size);

		vqap->MemUsed += (long)(sizeof(VQAFrameNode) + vqap->Max_Ptr_Size + vqap->Max_Pal_Size);

		memset(framenode, 0, sizeof(VQAFrameNode));
		framenode->Pointers = (unsigned char *)framenode + sizeof(VQAFrameNode);
		framenode->Palette = (unsigned char *)framenode + sizeof(VQAFrameNode) + vqap->Max_Ptr_Size;

		framenode->Codebook = NULL;

		#if(INIT_LOCALS)
		if (this_frame == NULL) {
		#else
		if (i == 0) {
		#endif
			vqap->FrameData = framenode;
			this_frame = framenode;
		} else {
			this_frame->Next = framenode;
			framenode->Prev = this_frame;
			this_frame = framenode;
		}
	}

	#if(INIT_LOCALS)
	if (framenode != NULL)
	#endif
	{
		framenode->Next = vqap->FrameData;
		vqap->FrameData->Prev = framenode;
	}

	vqap->Loader.CurFrame = vqap->FrameData;
	vqap->Drawer.CurFrame = vqap->FrameData;
	vqap->Flipper.CurFrame = vqap->FrameData;

	#if(BUFFER_SPARE_BYTES)
	vqap->Max_Pal_Size -= 4;
	vqap->Max_Ptr_Size -= 4;
	#endif

	#if(VQAAUDIO_ON)
	if ((header->Flags & VQAHDF_AUDIO)
			&& (config->OptionFlags & VQAOPTF_AUDIO)) {
		VQAAudio *audio = &vqap->Audio;

		if (header->Version < VQAHD_VER2) {
			vqap->SampleRate = 22050U;
			vqap->Channels = 1;
			vqap->BitsPerSample = 8;
			audio->BytesPerSec = 22050U;
		} else {
			if ((config->OptionFlags & VQAOPTF_ALTAUDIO)
					&& (header->Flags & VQAHDF_ALTAUDIO)) {
				vqap->SampleRate = header->AltSampleRate;
				vqap->Channels = header->AltChannels;
				vqap->BitsPerSample = header->AltBitsPerSample;
			} else {
				vqap->SampleRate = header->SampleRate;
				vqap->Channels = header->Channels;
				vqap->BitsPerSample = header->BitsPerSample;
			}

			audio->BytesPerSec = ((vqap->SampleRate * vqap->Channels) * (vqap->BitsPerSample >> 3));
		}

		#if(0)
		config->HMIBufSize *= (audio->SampleRate / 22050);
		config->HMIBufSize *= audio->Channels * (audio->BitsPerSample >> 3);
		#endif

		if (config->AudioBufSize == -1) {
			i = ((audio->BytesPerSec+(audio->BytesPerSec/2))/config->HMIBufSize);
			config->AudioBufSize = (config->HMIBufSize * i);
		}

		if (config->AudioBufSize > 0) {
			if (config->AudioBuf == NULL) {
				audio->Buffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap,
						VQAMEM_ALLOC, NULL, config->AudioBufSize);

				if (audio->Buffer == NULL) {
					FreeBuffers(vqap);
					return (VQAERR_NOMEM);
				}

				config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK,
						audio->Buffer, config->AudioBufSize);

				vqap->MemUsed += (unsigned)config->AudioBufSize;	// FORCED: vqap->MemUsed += config->AudioBufSize;
			} else {
				audio->Buffer = config->AudioBuf;
			}

			audio->NumAudBlocks = (config->AudioBufSize / config->HMIBufSize);
			#if(OLDER_TYPES)
			audio->IsLoaded = (short *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL,
					audio->NumAudBlocks * sizeof(*audio->IsLoaded));
			#else
			audio->IsLoaded = (bool *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL,
					audio->NumAudBlocks * sizeof(*audio->IsLoaded));
			#endif

			if (audio->IsLoaded == NULL) {
				FreeBuffers(vqap);
				return (VQAERR_NOMEM);
			}

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, audio->IsLoaded,
					audio->NumAudBlocks * sizeof(*audio->IsLoaded));

			vqap->MemUsed += (audio->NumAudBlocks * sizeof(*audio->IsLoaded));

			memset(audio->IsLoaded, 0, audio->NumAudBlocks * sizeof(*audio->IsLoaded));

			audio->BlockRepeats = (short *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
					NULL, audio->NumAudBlocks * sizeof(*audio->BlockRepeats));

			if (audio->BlockRepeats == NULL) {
				FreeBuffers(vqap);
				return (VQAERR_NOMEM);
			}

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, audio->BlockRepeats,
					audio->NumAudBlocks * sizeof(*audio->BlockRepeats));

			vqap->MemUsed += (audio->NumAudBlocks * sizeof(*audio->BlockRepeats));

			memset(audio->BlockRepeats, 0, audio->NumAudBlocks * sizeof(*audio->BlockRepeats));

			audio->TempBufSize = ((audio->BytesPerSec / header->FPS) * 2) + 100;
			audio->TempBuf = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC,
					NULL, audio->TempBufSize);

			if (audio->TempBuf == NULL) {
				FreeBuffers(vqap);
				return (VQAERR_NOMEM);
			}

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, audio->TempBuf, audio->TempBufSize);

			vqap->MemUsed += audio->TempBufSize;

			#if(WAITFILL_AUDIO)
			audio->HMIBuffer = (unsigned char *)config->MemoryHandler((VQAHandle *)vqap,
					VQAMEM_ALLOC, NULL, config->HMIBufSize);

			if (audio->HMIBuffer == NULL) {
				FreeBuffers(vqap);
				return (VQAERR_NOMEM);
			}

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, audio->HMIBuffer, config->HMIBufSize);

			memset(audio->HMIBuffer, 0, config->HMIBufSize);

			vqap->MemUsed += config->HMIBufSize;
			#endif
		} else {
			FreeBuffers(vqap);
			return (VQAERR_NOAUDSIZ);
		}
	}
	#endif

	vqap->Foff = (long *)config->MemoryHandler((VQAHandle *)vqap, VQAMEM_ALLOC, NULL,
			header->Frames * sizeof(*vqap->Foff));

	if (vqap->Foff == NULL) {
		FreeBuffers(vqap);
		return (VQAERR_NOMEM);
	}

	config->MemoryHandler((VQAHandle *)vqap, VQAMEM_LOCK, vqap->Foff,
			header->Frames * sizeof(*vqap->Foff));

	vqap->MemUsed += (header->Frames * sizeof(long));

	return (VQAERR_NONE);
}

// D2K: 0x004AC9A0
// TS: 0x006AA3E0
// RA2: 0x00777190
// YR: 0x007BDF80
void FreeBuffers(VQAHandleP *vqap)
{
	VQACBNode    *cb_this,
	             *cb_next;
	VQAFrameNode *frame_this,
	             *frame_next;
	long         i;

	VQAAudio      *audio;
	VQAConfig     *config;
	VQALoader     *loader;
	VQAHeader     *header;
	unsigned long count;
	unsigned long mfccount;
	unsigned long k;
	unsigned long staticcount;
	void          *buf;

	#if(MSCI_CHUNKS)
	unsigned long           msccount;
	VQAMSCInfo::DATA2::DATA *mscdata;
	VQAMSCInfo::TABLE       *msctable;
	#endif

	config = &vqap->Config;
	header = &vqap->Header;
	loader = &vqap->Loader;
	audio = &vqap->Audio;

	if (vqap->LoopCache.Ptr != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK,
				vqap->LoopCache.Ptr, vqap->LoopCache.Size);
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->LoopCache.Ptr, NULL);
	}

	if (vqap->Foff) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->Foff,
				header->Frames * sizeof(*vqap->Foff));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->Foff, NULL);
	}

	#if(VQAAUDIO_ON)
	if ((config->AudioBuf == NULL) && (audio->Buffer != NULL)) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, audio->Buffer, config->AudioBufSize);
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, audio->Buffer, NULL);
	}

	if (audio->IsLoaded) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, audio->IsLoaded,
				audio->NumAudBlocks * sizeof(*audio->IsLoaded));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, audio->IsLoaded, NULL);
	}

	if (audio->BlockRepeats != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, audio->BlockRepeats,
				audio->NumAudBlocks * sizeof(*audio->BlockRepeats));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, audio->BlockRepeats, NULL);
	}

	if (audio->TempBuf != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, audio->TempBuf, audio->TempBufSize);
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, audio->TempBuf, NULL);
	}

	#if(WAITFILL_AUDIO)
	if (audio->HMIBuffer != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, audio->HMIBuffer, config->HMIBufSize);
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, audio->HMIBuffer, NULL);
	}
	#endif

	#endif

	frame_this = vqap->FrameData;

	for (i = 0; i < config->NumFrameBufs; i++) {
		if (frame_this) {
			frame_next = frame_this->Next;

			#if(BUFFER_SPARE_BYTES)
			vqap->Max_Pal_Size += 4;
			vqap->Max_Ptr_Size += 4;
			#endif

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, frame_this,
					sizeof(VQAFrameNode) + vqap->Max_Ptr_Size + vqap->Max_Pal_Size);
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, frame_this, NULL);
			frame_this = frame_next;
		} else {
			break;
		}
	}

	if (vqap->AltBufferFlags & VQAABUFF_ALTPTR) {
		if (vqap->AltPtrBuffer != NULL) {
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK,
					vqap->AltPtrBuffer, vqap->PtrBufferSize);
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->AltPtrBuffer, NULL);
			vqap->AltPtrBuffer = NULL;
		}
	}

	cb_this = vqap->CBData;

	for (i = 0; i < config->NumCBBufs; i++) {
		if (cb_this) {
			cb_next = cb_this->Next;

			#if(BUFFER_SPARE_BYTES)
			vqap->Max_CB_Size += 4;
			#endif

			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, cb_this,
					sizeof(VQACBNode) + vqap->Max_CB_Size);
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, cb_this, NULL);
			cb_this = cb_next;
		} else {
			break;
		}
	}

	if (vqap->AltBufferFlags & VQAABUFF_ALTCB) {
		if (vqap->AltCBBuffer != NULL) {
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK,
					vqap->AltCBBuffer, vqap->CBBufferSize);
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->AltCBBuffer, NULL);
			vqap->AltCBBuffer = NULL;
		}
	}

	if (vqap->PaletteInfo.Data != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->PaletteInfo.Data,
				vqap->PaletteInfo.Header.Count * sizeof(*vqap->PaletteInfo.Data));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->PaletteInfo.Data, NULL);
	}

	if (vqap->CodebookInfo.Data != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->CodebookInfo.Data,
				vqap->CodebookInfo.Header.Count * sizeof(*vqap->CodebookInfo.Data));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->CodebookInfo.Data, NULL);
	}

	#if(MSCI_CHUNKS)
	msccount = vqap->MSCInfo.Header.Count;

	for (k = 0; k < msccount; k++) {
		count = vqap->MSCInfo.Data2[k].Count;
		mscdata = vqap->MSCInfo.Data2[k].Data;
		buf = mscdata->Buffer;

		if (buf != NULL) {
			msctable = &vqap->MSCInfo.Table[k];
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, buf,
					count * PADSIZE(msctable->Size));
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, buf, NULL);
		}

		if (mscdata != NULL) {
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, mscdata, count * sizeof(*mscdata));
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, mscdata, NULL);
		}
	}

	if (vqap->MSCInfo.Data2 != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->MSCInfo.Data2,
				msccount * sizeof(*vqap->MSCInfo.Data2));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->MSCInfo.Data2, NULL);
	}

	if (vqap->MSCInfo.Table != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->MSCInfo.Table,
				msccount * sizeof(*vqap->MSCInfo.Table));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->MSCInfo.Table, NULL);
	}
	#endif

	mfccount = vqap->MFCInfo.Header.Count;

	for (k = 0; k < mfccount; k++) {
		count = vqap->MFCInfo.Data2[k].Count;
		VQAMFCInfo::DATA2::DATA *data = vqap->MFCInfo.Data2[k].Data;
		buf = data->Buffer;

		if (buf != NULL) {
			VQAMFCInfo::TABLE *table = &vqap->MFCInfo.Table[k];
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, buf, count * PADSIZE(table->Size));
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, buf, NULL);
		}

		if (data != NULL) {
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, data, count * sizeof(*data));
			config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, data, NULL);
		}
	}

	if (vqap->MFCInfo.Data2 != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->MFCInfo.Data2,
				mfccount * sizeof(*vqap->MFCInfo.Data2));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->MFCInfo.Data2, NULL);
	}

	if (vqap->MFCInfo.Table != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->MFCInfo.Table,
				mfccount * sizeof(*vqap->MFCInfo.Table));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->MFCInfo.Table, NULL);
	}

	staticcount = vqap->MFCInfo.Header.StaticCount;

	if (vqap->MFCInfo.StaticData != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->MFCInfo.StaticData,
				staticcount * sizeof(*vqap->MFCInfo.StaticData));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->MFCInfo.StaticData, NULL);
	}

	if (vqap->LoopInfo.Data != NULL) {
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_UNLOCK, vqap->LoopInfo.Data,
				vqap->LoopInfo.Header.Count * sizeof(*vqap->LoopInfo.Data));
		config->MemoryHandler((VQAHandle *)vqap, VQAMEM_FREE, vqap->LoopInfo.Data, NULL);
	}
}

// D2K: 0x004ACEC0
// TS: 0x006AA900
// RA2: 0x007776B0
// YR: 0x007BE4A0
long VQA_Configure_Buffer(VQAHandleP *vqap)
{
	unsigned char *buf;
	int           w;
	int           h;
	VQAConfig     *config;
	VQAHeader     *header;

	header = &vqap->Header;
	config = &vqap->Config;

	#if(VQALIB_BUILD == VQALIB_BUILD_BR)
	if ((vqap->Config.ImageWidth == -1) || (vqap->Config.ImageHeight == -1)) {
	#else
	if ((config->ImageWidth == -1) || (config->ImageHeight == -1)) {
	#endif
		w = header->ImageWidth;
		h = header->ImageHeight;

		if (config->DrawFlags & VQACFGF_OFFSET) {
			w += header->Xpos;
			h += header->Ypos;
		}
	} else {
		w = config->ImageWidth;
		h = config->ImageHeight;
	}

	if (config->DrawFlags & VQACFGF_BUFFER) {
		if (config->ImageBuf == NULL) {
			int size = w * h;

			if ((header->ColorMode == 1) || (header->ColorMode == 4)) {
				size *= 2;
			}

			buf = (unsigned char *)config->MemoryHandler(((VQAHandle *)vqap), VQAMEM_ALLOC, NULL, size);

			if (buf == NULL) {
				return (VQAERR_NOMEM);
			}

			vqap->MemUsed += size;

			config->MemoryHandler(((VQAHandle *)vqap), VQAMEM_LOCK, buf, size);
			memset(buf, 0, size);

			vqap->AltImageBuf = buf;
			vqap->AltImageWidth = w;
			vqap->AltImageHeight = h;
			vqap->Flags |= VQADATF_ALTIMG;
		} else {
			buf = config->ImageBuf;
		}
	} else {
		if (config->ImageBuf != NULL) {
			buf = config->ImageBuf;
		} else {
			return (VQAERR_NOBUFFER);
		}
	}

	VQA_Set_DrawBuffer((VQAHandle *)vqap, buf, w, h, config->X1, config->Y1);
	vqap->Flags |= VQADATF_BUFCONFIG;
	return (VQAERR_NONE);
}

// D2K: 0x004ACFF0
// TS: 0x006AAA30
// RA2: 0x007777E0
// YR: 0x007BE5D0
long __cdecl VQA_Memory_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	long error;

	error = 0;

	switch (action) {
		default:
			break;

		case VQAMEM_1:
			break;

		case VQAMEM_ALLOC:
			error = (long)malloc(nbytes);
			break;

		case VQAMEM_FREE:
			free(buffer);
			break;

		case VQAMEM_LOCK:
			#if(USE_DPMI_LOCKS)
			DPMI_Lock(buffer, nbytes);
			#endif
			error = (long)buffer;
			break;

		case VQAMEM_UNLOCK:
			#if(USE_DPMI_LOCKS)
			DPMI_Unlock(buffer, nbytes);
			#endif
			error = (long)buffer;
			break;

		case VQAMEM_QUERYSIZE:
			*((long *)buffer) = -1;
			break;
	}

	return (error);
}

// D2K: 0x004AD060
void VQA_BufferPrepareLoop(VQAHandleP *vqap, long *startextra, long *endextra)
{
	VQALoopInfo::DATA     *ldata;
	VQACodebookInfo::DATA *cdata;
	int                   groupsize;
	int                   lcount;
	int                   ccount;
	int                   lindex;
	int                   cindex;

	lcount = vqap->LoopInfo.Header.Count;
	ldata = vqap->LoopInfo.Data;

	groupsize = vqap->Header.Groupsize;

	if (groupsize > 0) {
		*startextra = 0;
		*endextra = 0;

		for (lindex = 0; lindex < lcount; lindex++) {
			if (ldata[lindex].StartFrame % groupsize) {
				*startextra = 1;
				break;
			}
		}

		for (lindex = 0; lindex < lcount; lindex++) {
			if (ldata[lindex].EndFrame % groupsize) {
				*endextra = 1;
				break;
			}
		}
	} else {
		*startextra = 1;
		*endextra = 1;
		ccount = vqap->CodebookInfo.Header.Count;
		cdata = vqap->CodebookInfo.Data;

		for (lindex = 0; lindex < lcount; lindex++) {
			if (*startextra) {
				for (cindex = 0; cindex < ccount; cindex++) {
					if (ldata[lindex].StartFrame == cdata[cindex].Frame) {
						*startextra = 0;
						break;
					}
				}
			}

			if (*endextra) {
				for (cindex = 0; cindex < ccount; cindex++) {
					if (ldata[lindex].EndFrame == cdata[cindex].Frame) {
						*endextra = 0;
						break;
					}
				}
			}

			if (!*startextra && !*endextra) {
				break;
			}
		}
	}
}
