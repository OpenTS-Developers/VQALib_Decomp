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
#include <memory.h>
#include "ahandle.h"
#include "vqamem.h"

static void StartAddr(void);
static void EndAddr(void);

static void StartAddr(void)
{
}

// D2K: 0x004ABCD0
// TS: 0x006A95D0
// RA2: 0x00776380
// YR: 0x007BD170
long VQA_OpenAudio(VQAHandleP *vqap)
{
	VQAAudio          *audio;
	long              rc;
	AhandleInitParams params;

	audio = &vqap->Audio;

	if (audio->Buffer == NULL) {
		return (VQAERR_AUDIO);
	}

	audio->NextBlock = 0;
	audio->CurBlock = -1;
	audio->BufferPosition = 0;
	vqap->RepeatedBuffers = 0;

	params.SampleRate = vqap->SampleRate;
	params.Channels = vqap->Channels;
	params.BitsPerSample = vqap->BitsPerSample;
	params.FillCallback = VQA_AudioFillCallback;
	params.DoneCallback = VQA_AudioDoneCallback;

	rc = vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_OPEN, &params, sizeof(params));

	if ((rc >= VQAERR_OK) || (rc == VQAERR_NONE)) {
		if ((audio->Flags & VQAAUDF_MODLOCKED) == 0) {
			#if(USE_DPMI_LOCKS)
			DPMI_Lock((void *)&StartAddr, (long)&EndAddr - (long)&StartAddr);
			#endif
			audio->Flags |= VQAAUDF_MODLOCKED;
		}

		return (VQAERR_NONE);
	}

	return (rc);
}

// D2K: 0x004ABD80
// TS: 0x006A9670
// RA2: 0x00776420
// YR: 0x007BD210
void VQA_CloseAudio(VQAHandleP *vqap)
{
	VQAAudio *audio;

	audio = &vqap->Audio;

	if (audio->Flags & VQAAUDF_ISPLAYING) {
		VQA_StopAudio(vqap);
	}

	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_CLOSE, NULL, NULL);

	if ((audio->Flags & VQAAUDF_MODLOCKED) == 1) {
		#if(USE_DPMI_LOCKS)
		DPMI_Unlock(&StartAddr, (long)&EndAddr - (long)&StartAddr);
		#endif
		audio->Flags &= ~VQAAUDF_MODLOCKED;
	}
}

// D2K: 0x004ABDD0
// TS: 0x006A96D0
// RA2: 0x00776480
// YR: 0x007BD270
void VQA_StartAudio(VQAHandleP *vqap)
{
	VQAAudio *audio;

	audio = &vqap->Audio;

	#if(!WAITFILL_AUDIO)
	audio->NextBlock = 0;
	audio->CurBlock = -1;
	audio->BufferPosition = 0;
	vqap->RepeatedBuffers = 0;
	#endif

	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_START, NULL, NULL);
	audio->Flags |= VQAAUDF_ISPLAYING;
}

// D2K: 0x004ABE00
// TS: 0x006A96F0
// RA2: 0x007764A0
// YR: 0x007BD290
void VQA_PauseAudio(VQAHandleP *vqap)
{
	#if(!WAITFILL_AUDIO)
	VQAAudio *audio;

	audio = &vqap->Audio;

	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_PAUSE, NULL, NULL);
	audio->Flags &= ~VQAAUDF_ISPLAYING;
	#else
	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_PAUSE, NULL, NULL);
	vqap->Audio.Flags &= ~VQAAUDF_ISPLAYING;
	#endif
}

// D2K: 0x004ABE30
// TS: 0x006A9710
// RA2: 0x007764C0
// YR: 0x007BD2B0
void VQA_StopAudio(VQAHandleP *vqap)
{
	#if(!WAITFILL_AUDIO)
	VQAAudio *audio;

	audio = &vqap->Audio;

	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_STOP, NULL, NULL);
	audio->Flags &= ~VQAAUDF_ISPLAYING;
	#else
	vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_STOP, NULL, NULL);
	vqap->Audio.Flags &= ~VQAAUDF_ISPLAYING;
	#endif
}

// D2K: 0x004ABE60
// TS: 0x006A9730
// RA2: 0x007764E0
// YR: 0x007BD2D0
long CopyAudio(VQAHandleP *vqap)
{
	VQAAudio  *audio;
	VQAConfig *config;
	VQALoader *loader;

	#if(OLDER_AUDIO_TYPES)
	signed long   startblock;
	signed long   endblock;
	signed long   len1,len2;
	signed long   i;
	#else
	unsigned long startblock;
	unsigned long endblock;
	unsigned long len1,len2;
	unsigned long i;
	#endif

	#if(AUDIO_PRELOAD_EXACT)
	unsigned char *tempbuf;
	unsigned long tempbuflen;
	#endif

	audio = &vqap->Audio;
	config = &vqap->Config;
	loader = &vqap->Loader;

	#if(VQAVOC_ON && VQAAUDIO_ON)
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0) || (vqap->vocfh != -1)
			|| (audio->Buffer == NULL) || (audio->TempBufLen == 0)) {
	#else
	if (((config->OptionFlags & VQAOPTF_AUDIO) == 0) || (audio->Buffer == NULL)
			|| (audio->TempBufLen == 0)) {
	#endif

		return (VQAERR_NONE);
	}

	#if(AUDIO_PRELOAD_EXACT)
	tempbuf = audio->TempBuf + audio->BufferOffset;
	tempbuflen = audio->TempBufLen - audio->BufferOffset;

	startblock = (audio->AudBufPos / config->HMIBufSize);
	endblock = (audio->AudBufPos + tempbuflen) / config->HMIBufSize;
	#else
	startblock = (audio->AudBufPos / config->HMIBufSize);
	endblock = (audio->AudBufPos + audio->TempBufLen) / config->HMIBufSize;
	#endif

	if (endblock >= audio->NumAudBlocks) {
		endblock -= audio->NumAudBlocks;
	}

	if (audio->IsLoaded[endblock] == 1) {
		loader->WaitsOnAudio++;
		return (VQAERR_SLEEPING);
	}

	if (startblock <= endblock) {
		#if(AUDIO_PRELOAD_EXACT)
		memcpy((audio->Buffer + audio->AudBufPos), tempbuf, tempbuflen);

		audio->AudBufPos += tempbuflen;
		#else
		memcpy((audio->Buffer + audio->AudBufPos), audio->TempBuf,
				audio->TempBufLen);

		audio->AudBufPos += audio->TempBufLen;
		#endif

		audio->TempBufLen = 0;

		#if(AUDIO_PRELOAD_EXACT)
		audio->BufferOffset = 0;
		#endif

		for (i = startblock; i < endblock; i++) {
			audio->IsLoaded[i] = 1;
		}
	} else {

		len1 = config->AudioBufSize - audio->AudBufPos;

		#if(AUDIO_PRELOAD_EXACT)
		len2 = tempbuflen - len1;

		memcpy((audio->Buffer + audio->AudBufPos), tempbuf, len1);

		memcpy(audio->Buffer, tempbuf + len1, len2);

		#else
		len2 = audio->TempBufLen - len1;

		memcpy((audio->Buffer + audio->AudBufPos), audio->TempBuf, len1);

		memcpy(audio->Buffer, audio->TempBuf + len1, len2);
		#endif

		audio->AudBufPos = len2;

		audio->TempBufLen = 0;

		#if(AUDIO_PRELOAD_EXACT)
		audio->BufferOffset = 0;
		#endif

		for (i = startblock; i < audio->NumAudBlocks; i++) {
			audio->IsLoaded[i] = 1;
		}

		for (i = 0; i < endblock; i++) {
			audio->IsLoaded[i] = 1;
		}
	}

	return (VQAERR_NONE);
}

// D2K: 0x004AC000
// TS: 0x006A98D0
// RA2: 0x00776680
// YR: 0x007BD470
long __cdecl VQA_AudioFillCallback(VQAHandleP *vqap)
{
	#if(!WAITFILL_AUDIO)
	VQAAudio      *audio;
	VQAConfig     *config;
	VQALoader     *loader;
	long          size;
	long          pos;
	unsigned long block;
	long          npos;

	audio = &vqap->Audio;
	config = &vqap->Config;
	loader = &vqap->Loader;
	size = config->HMIBufSize;
	pos = audio->BufferPosition;
	block = audio->NextBlock;
	npos = pos;

	if (audio->IsLoaded[block] == 1) {
		if (audio->CurBlock == -1) {
			audio->CurBlock = block;
			audio->PlayPosition = pos;
		}

		audio->BlockRepeats[block] = 0;
		npos += config->HMIBufSize;
		block++;

		if ((unsigned long)npos >= config->AudioBufSize) {
			npos = block = 0;
		}

		audio->BufferPosition = npos;
		audio->NextBlock = block;
	} else {
		if (vqap->LoopEndFrameMode2 <= loader->CurFrameNum) {
			if ((unsigned)pos < audio->AudBufPos) {
				size = audio->AudBufPos - pos;
			} else {
				size = 0;
			}
		} else {
			++((volatile int &)vqap->RepeatedBuffers);

			pos -= config->HMIBufSize;
			block--;

			if (pos < 0) {
				pos = config->AudioBufSize - config->HMIBufSize;
				block = audio->NumAudBlocks - 1;
			}

			audio->BlockRepeats[block]++;
		}
	}

	if (((unsigned)(pos + size) > audio->AudBufPos) && ((unsigned)pos < audio->AudBufPos)) {
		size = audio->AudBufPos - pos;
	}

	if (size != 0) {
		vqap->Config.AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->Buffer + pos, size);
	}

	return (size);
	#else
	VQAAudio      *audio;
	VQAConfig     *config;
	long          size;
	long          pos;
	unsigned long block;
	long          nblock;
	VQABool       usehmi;

	#if(OLDER_AUDIO_TYPES)
	unsigned long npos;
	#else
	long          npos;
	#endif

	audio = &vqap->Audio;
	config = &vqap->Config;

	size = config->HMIBufSize;

	if (audio->Flags & VQAAUDF_ISDONE) {
		return (0);
	}

	pos = audio->BufferPosition;
	block = audio->NextBlock;

	if (config->OptionFlags & VQAOPTF_WAITFILL) {
		nblock = block + 1;

		if ((unsigned)nblock >= audio->NumAudBlocks) {
			nblock = 0;
		}

		if (!(audio->Flags & VQAAUDF_ISENDOFFILE)) {
			if (audio->IsLoaded[nblock] == 0) {
				audio->Flags |= VQAAUDF_ISSTARVED;
			}
		}
	}

	usehmi = false;

	if (audio->IsLoaded[block] == 1) {
		if (audio->CurBlock == -1) {
			audio->CurBlock = block;
			audio->PlayPosition = pos;
		}

		audio->BlockRepeats[block] = 0;
		block++;
		npos = pos + size;

		if (npos >= config->AudioBufSize) {
			npos = 0;
			block = 0;
		}

		audio->BufferPosition = npos;
		audio->NextBlock = block;
	} else {
		if (audio->Flags & VQAAUDF_ISENDOFFILE) {
			audio->Flags |= VQAAUDF_ISDONE;

			if ((unsigned)pos < audio->AudBufPos) {
				size = audio->AudBufPos - pos;
			} else {
				size = 0;
			}
		} else {
			audio->Flags |= VQAAUDF_ISREPEATING;
			usehmi = true;

			vqap->RepeatedBuffers++;

			pos -= size;

			block--;

			if (pos < 0) {
				pos = config->AudioBufSize - size;
				block = audio->NumAudBlocks - 1;
			}

			audio->BlockRepeats[block]++;
		}
	}

	#if(AUDIO_LOAD_SIZE_POSITIVE)
	if (size > 0) {
	#else
	if (size != 0) {
	#endif
		#if(AUDIO_LOAD_SIZE_POSITIVE)
		if (usehmi == true) {
			config->AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->HMIBuffer, size);
		} else {
			config->AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->Buffer + pos, size);
		}
		#elif(STARVED_AUDIO_SILENCE)
		if (usehmi) {
			config->AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->HMIBuffer, size);
		} else {
			config->AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->Buffer + pos, size);
		}
		#else
		config->AudioHandler((VQAHandle *)vqap, VQAAUDIO_LOAD, audio->Buffer + pos, size);
		#endif
	}

	return (size);
	#endif
}

// D2K: 0x004AC130
// TS: 0x006A9A20
// RA2: 0x007767D0
// YR: 0x007BD5C0
long __cdecl VQA_AudioDoneCallback(VQAHandleP *vqap, unsigned long s)
{
	VQAConfig     *config;
	VQAAudio      *audio;
	unsigned long block;

	audio = &vqap->Audio;
	config = &vqap->Config;

	#if(STARVED_AUDIO_SILENCE)
	if (((void *)s == audio->Buffer + audio->PlayPosition) || ((void *)s == audio->HMIBuffer)) {
	#else
	if ((void *)s == audio->Buffer + audio->PlayPosition) {
	#endif

		block = audio->CurBlock;

		if (block != -1) {
			if (!audio->BlockRepeats[block]) {
				audio->IsLoaded[block] = 0;

				block++;

				if (block >= audio->NumAudBlocks) {
					block = 0;
				}

				if (audio->IsLoaded[block] == 1) {
					audio->PlayPosition += config->HMIBufSize;

					if (audio->PlayPosition >= (unsigned)config->AudioBufSize) {
						audio->PlayPosition = 0;
					}

					audio->CurBlock = block;
				} else {
					audio->CurBlock = -1;
				}
			} else {
				audio->BlockRepeats[block]--;
			}

			return (VQAERR_NONE);
		}

		return (VQAERR_BADBLOCK);
	}

	return (VQAERR_AUDSYNC);
}

static void EndAddr(void)
{
}
