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

#include	"dsaudio.h"
#include	"Ahandle.h"
#include	"vqaplayp.h"

Ahandle _handles[Ahandle::MAX_HANDLES];

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long);
long __cdecl Close_Audio_Handler(VQAHandleP *vqap);
long __cdecl Start_Audio_Handler(VQAHandleP *vqap);
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap);
long __cdecl Play_Audio_Handler(VQAHandleP *vqap);
long __cdecl Pause_Audio_Handler(VQAHandleP *vqap);
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes);
unsigned long Get_Playback_Position(VQAHandle *vqa, Ahandle *handle, VQAConfig *config);

void Set_Audio_Handler_Buffer_Ptr(int index, LPDIRECTSOUNDBUFFER buf)
{
	_handles[index].SecondaryBufferPtr = buf;
}

unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	VQAHandleP    *vqap = (VQAHandleP *)vqa;
	VQAConfig     *config = &vqap->Config;
	Ahandle       *handle = &_handles[vqap->AudioHandleIndex];
	unsigned long d;
	unsigned long t;

	if (!(handle->Flags & AHANDLEF_IS_PAUSED)) {
		t = Simple_Timer_Callback_Audio_Handler(NULL);// - handle->PauseAdjust;

		d = Get_Playback_Position(vqa, handle, config);

		if (d > 0 && d <= handle->LastPlaybackPosition) {
			
			handle->dw_5C = 1;
			if (t != handle->LastTimerTick) {
				int l = handle->LastTimerTick;
				handle->LastTimerTick = t;
				handle->TickCount += (t - l);
				return handle->TickCount;
			}
			return handle->TickCount;
		} else {
		
			int v = (VQA_TIMETICKS * (d / (vqap->Channels * (vqap->BitsPerSample >> 3))) / vqap->SampleRate);
			handle->LastPlaybackPosition = d;
			handle->TickCount = v;
			handle->LastTimerTick = t;

			return handle->TickCount;
			
			#if 0
			if (handle->TickCount >= config->LatencyAdjustment) {
				handle->TickCount -= config->LatencyAdjustment;
			} else {
				handle->TickCount = 0;
			}
			#endif
		}
	}
	//else {
	//	DebugString("Ahandle: Paused %ld\n", handle->TickCount);
	//}
	return handle->TickCount;
}

unsigned long Get_Playback_Position(VQAHandle *vqa, Ahandle *audio, VQAConfig *config)
{
	VQAHandleP *vqap = (VQAHandleP *)vqa;

	//assert(vqap != 0);
	//assert(audio != 0);
	//assert(config != 0);

	unsigned long s = audio->SecondaryBufferSize;
	//assert(s > 0);

	unsigned long dma_diff;
	unsigned long totalbytes;
	DWORD				play_cursor;
	DWORD				write_cursor;

	EnterCriticalSection(&audio->CriticalSection);

	long r = vqap->RepeatedBuffers;
	long l = audio->LastChunkPosition;
	long m = audio->ChunksMovedToAudioBuffer;

	totalbytes = config->HMIBufSize * m;

	if (audio->SecondaryBufferPtr &&
		audio->SecondaryBufferPtr->GetCurrentPosition (&play_cursor, &write_cursor) == S_OK) {
		if (l) {
			totalbytes += play_cursor;
		} else {
			if (play_cursor >= (s / 2)) {
				totalbytes += play_cursor - (s / 2);
			} else {
				if (totalbytes > 0) {
					totalbytes += play_cursor + (s / 2);
				}
			}
		}
	}

	LeaveCriticalSection(&audio->CriticalSection);

	dma_diff = totalbytes - (r * config->HMIBufSize);
	if (dma_diff > totalbytes) {
		dma_diff = 0;
	}
	return dma_diff;
}

long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	long error;

	switch(action) {
		case VQAAUDIO_INIT:
			((VQAHandleP *)vqa)->Config.TimerCallback = Simple_Timer_Callback_Audio_Handler;
			((VQAHandleP *)vqa)->Config.RefreshRate = VQA_TIMETICKS;
			error = VQAERR_NONE;
			break;

		case VQAAUDIO_OPEN:
			error = Open_Audio_Handler((VQAHandleP *)vqa, (AhandleInitParams *)buffer, nbytes);
			break;

		case VQAAUDIO_CLOSE:
			error = Close_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_START:
			error = Start_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_LOAD:
			error = Load_Audio_Handler((VQAHandleP *)vqa, buffer, nbytes);
			break;

		case VQAAUDIO_PAUSE:
			error = Pause_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_PLAY:
			error = Play_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_STOP:
			error = Stop_Audio_Handler((VQAHandleP *)vqa);
			break;
	}

	return(error);
}
