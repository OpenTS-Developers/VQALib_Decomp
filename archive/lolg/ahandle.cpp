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

#if (LOLGDX)

#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "vqaplayp.h"

/*
** The names of the game's functions and variables, of Suspend_Audio_Handler and of Resume_Audio_Handler are ours, not the original ones.
*/
#define MAX_HANDLES 4
#define MAX_BUFFERS 2

#define AHANDLEF_IS_PAUSED (1<<0)

struct AhandleInitParams {
	unsigned short SampleRate;
	unsigned char  Channels;
	unsigned char  BitsPerSample;
	unsigned long  Flags;
	void           *FillCallback;
	void           *DoneCallback;
};

struct Ahandle {
	int                 Used;
	unsigned long       Volume;
	unsigned short      SampleRate;
	unsigned char       Channels;
	unsigned char       BitsPerSample;
	unsigned long       InitFlags;
	unsigned long       Flags;
	char                Reserved[20];
	int                 AudioBufReadIndex;
	int                 AudioBufWriteIndex;
	int                 SuspendAudioCallback;
	int                 AudioBufInUse[MAX_BUFFERS];
	void                *AudioBuf[MAX_BUFFERS];
	unsigned long       AudioBufSize[MAX_BUFFERS];
	UINT                TimerHandle;
	DSBUFFERDESC        BufferDesc;
	WAVEFORMATEX        DsBuffFormat;
	LPDIRECTSOUNDBUFFER SecondaryBufferPtr;
	unsigned long       SecondaryBufferSize;
	unsigned long       ChunksMovedToAudioBuffer;
	unsigned long       LastChunkPosition;
	unsigned long       EndLastAudioChunk;
};

typedef long (__cdecl *AHANDLE_FILL_CALLBACK)(VQAHandle *vqa);
typedef long (__cdecl *AHANDLE_DONE_CALLBACK)(VQAHandle *vqa, void *buffer);

// From the game: its DirectSound object, its 60 per second timer, its volume and its error output.
extern LPDIRECTSOUND DirectSoundObject;
extern void *GameTimer;
extern int UseGameTimer;
extern unsigned long __cdecl Get_Timer_Ticks(void *timer);
extern long __cdecl Get_Volume(int channel);
extern long __cdecl Convert_Volume(long volume, long *pan);
extern void __cdecl Debug_Print(char const *text);
extern void __cdecl Debug_Printf(int channel, char const *format, ...);

static int _AhandleActive;
static AHANDLE_FILL_CALLBACK _AhandleFillCallback;
static AHANDLE_DONE_CALLBACK _AhandleDoneCallback;
static Ahandle _handles[MAX_HANDLES];
static int _AhandleCount;

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa);
long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long nbytes);
long __cdecl Close_Audio_Handler(VQAHandleP *vqap);
long __cdecl Start_Audio_Handler(VQAHandleP *vqap);
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap);
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes);
long __cdecl Pause_Audio_Handler(VQAHandleP *vqap);
void CALLBACK AudioCallback(UINT event_id, UINT res1, DWORD user, DWORD res2, DWORD res3);
BOOL __cdecl Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap);

unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	VQAHandleP    *vqap;
	VQAConfig     *config;
	Ahandle       *handle;
	unsigned long totalbytes;
	unsigned long size;
	unsigned long repeated;
	unsigned long lastchunk;
	DWORD         play_cursor;
	DWORD         write_cursor;

	if (UseGameTimer) {
		return (Get_Timer_Ticks(GameTimer));
	}

	handle = &_handles[((VQAHandleP *)vqa)->AudioHandleIndex];
	vqap = (VQAHandleP *)vqa;
	handle->SuspendAudioCallback = 1;
	config = &((VQAHandleP *)vqa)->Config;

	totalbytes = handle->ChunksMovedToAudioBuffer * config->HMIBufSize;
	size = handle->SecondaryBufferSize;
	repeated = ((VQAHandleP *)vqa)->RepeatedBuffers;
	lastchunk = handle->LastChunkPosition;

	if (handle->SecondaryBufferPtr != NULL) {
		if (handle->SecondaryBufferPtr->GetCurrentPosition(&play_cursor, &write_cursor) == DS_OK) {
			if (lastchunk != 0) {
				totalbytes += play_cursor;
			} else if (play_cursor >= size / 2) {
				totalbytes += play_cursor - size / 2;
			} else {
				totalbytes += size / 2 + play_cursor;
			}
		}
	}

	handle->SuspendAudioCallback = 0;

	totalbytes -= repeated * config->HMIBufSize;
	totalbytes /= vqap->Channels * (vqap->BitsPerSample >> 3);

	return (totalbytes * VQA_TIMETICKS / vqap->SampleRate);
}

long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	long      error;
	VQAConfig *config = &((VQAHandleP *)vqa)->Config;

	switch (action) {
		case VQAAUDIO_INIT:
			config->TimerCallback = Simple_Timer_Callback_Audio_Handler;
			config->RefreshRate = VQA_TIMETICKS;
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

		case VQAAUDIO_STOP:
			error = Stop_Audio_Handler((VQAHandleP *)vqa);
			break;
	}

	return (error);
}

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long nbytes)
{
	VQAConfig *config;
	Ahandle   *handle;
	int       index;
	MMRESULT  rc;

	for (index = 0; index < MAX_HANDLES; index++) {
		if (_handles[index].Used == 0) {
			break;
		}
	}

	if (index == MAX_HANDLES || nbytes != sizeof(AhandleInitParams)) {
		return (0);
	}

	vqap->AudioHandleIndex = index;
	config = &vqap->Config;
	handle = &_handles[index];

	memset(handle, 0, sizeof(*handle));

	handle->Used = 1;
	handle->Volume = config->Volume;

	if (config->AudioRate != -1) {
		handle->SampleRate = config->AudioRate;
	} else if (vqap->FrameRate != config->FrameRate) {
		handle->SampleRate = params->SampleRate * (unsigned)config->FrameRate / vqap->FrameRate;
	} else {
		handle->SampleRate = params->SampleRate;
	}

	handle->Channels = params->Channels;
	handle->BitsPerSample = params->BitsPerSample;
	handle->InitFlags = params->Flags;

	if (_AhandleCount == 0) {
		rc = timeBeginPeriod(1000 / VQA_TIMETICKS);
	}

	if (rc == TIMERR_NOCANDO) {
		return (VQAERR_AUDIO);
	}

	handle->TimerHandle = timeSetEvent(1000 / VQA_TIMETICKS, 1, AudioCallback, (DWORD)vqap, TIME_PERIODIC);

	if (handle->TimerHandle == 0) {
		return (VQAERR_AUDIO);
	}

	_AhandleFillCallback = (AHANDLE_FILL_CALLBACK)params->FillCallback;
	_AhandleDoneCallback = (AHANDLE_DONE_CALLBACK)params->DoneCallback;
	_AhandleActive = 1;
	_AhandleCount++;

	return (VQAERR_NONE);
}

long __cdecl Close_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle;

	if (_AhandleCount == 1) {
		_AhandleActive = 0;
	}

	handle = &_handles[vqap->AudioHandleIndex];

	if (handle->TimerHandle != 0) {
		timeKillEvent(handle->TimerHandle);
		handle->TimerHandle = 0;

		if (_AhandleCount == 1) {
			timeEndPeriod(1000 / VQA_TIMETICKS);
		}
	}

	if (handle->SecondaryBufferPtr != NULL) {
		Stop_Audio_Handler(vqap);
	}

	handle->Used = 0;
	_AhandleCount--;

	return (VQAERR_NONE);
}

long __cdecl Start_Audio_Handler(VQAHandleP *vqap)
{
	VQAConfig *config;
	Ahandle   *handle;
	long      pan;
	long      volume;

	handle = &_handles[vqap->AudioHandleIndex];
	config = &vqap->Config;

	if (handle->Flags & AHANDLEF_IS_PAUSED) {
		handle->Flags &= ~AHANDLEF_IS_PAUSED;

		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
		}

		return (VQAERR_NONE);
	}

	if (handle->TimerHandle == 0) {
		if (_AhandleCount == 1) {
			if (timeBeginPeriod(1000 / VQA_TIMETICKS) == TIMERR_NOCANDO) {
				return (VQAERR_AUDIO);
			}
		}

		handle->TimerHandle = timeSetEvent(1000 / VQA_TIMETICKS, 1, AudioCallback, (DWORD)vqap, TIME_PERIODIC);

		if (handle->TimerHandle == 0) {
			return (VQAERR_AUDIO);
		}
	}

	if (handle->SecondaryBufferPtr != NULL) {
		handle->SecondaryBufferPtr->Stop();
		handle->SecondaryBufferPtr->Release();
		handle->SecondaryBufferPtr = NULL;
	}

	handle->SecondaryBufferSize = config->HMIBufSize * 2;

	memset(&handle->BufferDesc, 0, sizeof(DSBUFFERDESC));
	handle->BufferDesc.dwSize = sizeof(DSBUFFERDESC);
	handle->BufferDesc.dwBufferBytes = handle->SecondaryBufferSize;
	handle->BufferDesc.dwFlags = DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN;
	handle->BufferDesc.lpwfxFormat = &handle->DsBuffFormat;

	memset(&handle->DsBuffFormat, 0, sizeof(WAVEFORMATEX));
	handle->DsBuffFormat.wFormatTag = WAVE_FORMAT_PCM;
	handle->DsBuffFormat.nSamplesPerSec = handle->SampleRate;
	handle->DsBuffFormat.nChannels = handle->Channels;
	handle->DsBuffFormat.wBitsPerSample = handle->BitsPerSample;
	handle->DsBuffFormat.nBlockAlign = (handle->DsBuffFormat.wBitsPerSample / 8) * handle->DsBuffFormat.nChannels;
	handle->DsBuffFormat.nAvgBytesPerSec = handle->DsBuffFormat.nSamplesPerSec * handle->DsBuffFormat.nBlockAlign;

	DirectSoundObject->CreateSoundBuffer(&handle->BufferDesc, &handle->SecondaryBufferPtr, NULL);

	if (handle->SecondaryBufferPtr == NULL) {
		return (VQAERR_AUDIO);
	}

	_AhandleFillCallback((VQAHandle *)vqap);
	_AhandleFillCallback((VQAHandle *)vqap);

	handle->AudioBufWriteIndex = 0;
	handle->EndLastAudioChunk = 0;
	handle->ChunksMovedToAudioBuffer = 0;

	handle->SecondaryBufferPtr->SetCurrentPosition(0);

	volume = Convert_Volume(Get_Volume(0), &pan);
	handle->SecondaryBufferPtr->SetVolume(volume);
	handle->SecondaryBufferPtr->SetPan(pan);

	if (handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING) != DS_OK) {
		return (VQAERR_AUDIO);
	}

	return (VQAERR_NONE);
}

long __cdecl Stop_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle;
	int     i;

	handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SecondaryBufferPtr != NULL) {
		if (handle->TimerHandle != 0) {
			timeKillEvent(handle->TimerHandle);
			handle->TimerHandle = 0;

			if (_AhandleCount == 1) {
				timeEndPeriod(1000 / VQA_TIMETICKS);
			}
		}

		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Stop();
			handle->SecondaryBufferPtr->Release();
			handle->SecondaryBufferPtr = NULL;
		}

		handle->AudioBufReadIndex = 0;
		handle->AudioBufWriteIndex = 0;

		for (i = 0; i < MAX_BUFFERS; i++) {
			handle->AudioBufInUse[i] = 0;
		}
	}

	return (VQAERR_NONE);
}

long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes)
{
	Ahandle *handle;
	int     index;
	int     next;
	long    pan;
	long    volume;

	handle = &_handles[vqap->AudioHandleIndex];

	if (buffer == NULL || nbytes == 0) {
		return (VQAERR_AUDIO);
	}

	if (handle->AudioBufInUse[handle->AudioBufReadIndex] == 1) {
		return (VQAERR_AUDIO);
	}

	index = handle->AudioBufReadIndex;
	handle->AudioBuf[index] = buffer;
	handle->AudioBufSize[index] = nbytes;
	handle->AudioBufInUse[index] = 1;

	volume = Convert_Volume(Get_Volume(0), &pan);
	handle->SecondaryBufferPtr->SetVolume(volume);
	handle->SecondaryBufferPtr->SetPan(pan);

	Move_HMI_Audio_Block_To_Direct_Sound_Buffer(vqap);

	next = index + 1;

	if (next >= MAX_BUFFERS) {
		next = 0;
	}

	handle->AudioBufReadIndex = next;

	return (VQAERR_NONE);
}

void CALLBACK AudioCallback(UINT event_id, UINT, DWORD user, DWORD, DWORD)
{
	VQAHandleP *vqap;
	Ahandle    *handle;
	DWORD      play_cursor;
	DWORD      write_cursor;
	DWORD      status;
	HRESULT    return_code;
	int        write_more;
	int        buffer_stopped;
	int        next;

	buffer_stopped = 0;

	if (_AhandleActive == 0) {
		return;
	}

	vqap = (VQAHandleP *)user;
	handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SuspendAudioCallback != 0) {
		return;
	}

	if (handle->SecondaryBufferPtr == NULL || event_id != handle->TimerHandle) {
		return;
	}

	handle->SecondaryBufferPtr->GetStatus(&status);

	if (!(status & DSBSTATUS_PLAYING) && !(status & DSBSTATUS_LOOPING)) {
		return;
	}

	return_code = handle->SecondaryBufferPtr->GetCurrentPosition(&play_cursor, &write_cursor);
	write_more = 0;

	if (return_code == DSERR_BUFFERLOST) {
		handle->SecondaryBufferPtr->Restore();
		handle->SecondaryBufferPtr->Stop();
		buffer_stopped = 1;
		handle->SecondaryBufferPtr->SetCurrentPosition(0);
		handle->LastChunkPosition = 0;
		handle->EndLastAudioChunk = 0;
		write_more = 1;
	}

	if (play_cursor < handle->EndLastAudioChunk) {
		write_more = 1;
	} else if ((play_cursor >= handle->SecondaryBufferSize / 2) && (handle->EndLastAudioChunk == 0)) {
		write_more = 1;
	}

	if (write_more) {
		_AhandleDoneCallback((VQAHandle *)vqap, handle->AudioBuf[handle->AudioBufWriteIndex]);
		handle->ChunksMovedToAudioBuffer++;

		next = handle->AudioBufWriteIndex + 1;

		if (next >= MAX_BUFFERS) {
			next = 0;
		}

		handle->AudioBufInUse[handle->AudioBufWriteIndex] = 0;

		_AhandleFillCallback((VQAHandle *)vqap);

		if (handle->AudioBufInUse[next]) {
			handle->AudioBufWriteIndex = next;
		}

		if (buffer_stopped) {
			handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
		}
	}
}

BOOL __cdecl Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap)
{
	VQAConfig *config;
	Ahandle   *handle;
	LPVOID    play_buffer_ptr1;
	LPVOID    play_buffer_ptr2;
	DWORD     lock_length1;
	DWORD     lock_length2;
	DWORD     next_fill_pos;
	HRESULT   return_code;
	int       index;

	config = &vqap->Config;
	handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SecondaryBufferPtr == NULL) {
		return (FALSE);
	}

	next_fill_pos = handle->EndLastAudioChunk;

	return_code = handle->SecondaryBufferPtr->Lock(next_fill_pos, config->HMIBufSize, &play_buffer_ptr1,
			&lock_length1, &play_buffer_ptr2, &lock_length2, 0);

	if (return_code != DS_OK) {
		return (FALSE);
	}

	index = handle->AudioBufReadIndex;

	if (handle->AudioBufSize[index] > lock_length1) {
		Debug_Print("ShorT!");
	}

	memcpy(play_buffer_ptr1, handle->AudioBuf[index], lock_length1);

	return_code = handle->SecondaryBufferPtr->Unlock(play_buffer_ptr1, lock_length1, play_buffer_ptr2, lock_length2);

	if (return_code != DS_OK) {
		return (FALSE);
	}

	if (return_code == DSERR_INVALIDCALL) {
		Debug_Printf(1, "UNLOCK:INVALID CALL");
	}

	if (return_code == DSERR_INVALIDPARAM) {
		Debug_Printf(1, "UNLOCK:INVALID PARAM");
	}

	if (return_code == DSERR_PRIOLEVELNEEDED) {
		Debug_Printf(1, "UNLOCK:PRI needed");
	}

	handle->LastChunkPosition = next_fill_pos;
	handle->EndLastAudioChunk = next_fill_pos + handle->AudioBufSize[index];

	if (handle->EndLastAudioChunk >= handle->SecondaryBufferSize) {
		handle->EndLastAudioChunk = 0;
	}

	return (TRUE);
}

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	return (Get_Timer_Ticks(GameTimer));
}

// VQA_Open and VQA_Close both call this one.
long __cdecl Audio_Handler_Dummy(void)
{
	return (1);
}

void __cdecl Suspend_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle;

	if (vqap != NULL) {
		handle = &_handles[vqap->AudioHandleIndex];

		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Stop();
		}
	}
}

void __cdecl Resume_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle;

	if (vqap != NULL) {
		handle = &_handles[vqap->AudioHandleIndex];

		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
		}
	}
}

long __cdecl Pause_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle;

	handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SecondaryBufferPtr != NULL) {
		handle->SecondaryBufferPtr->Stop();
	}

	handle->Flags |= AHANDLEF_IS_PAUSED;

	return (VQAERR_NONE);
}
#else

#include <string.h>
#include "vqaplayp.h"
#include "vqamem.h"

/*
** The names that the DirectX version does not have are ours, not the original ones.
*/
#define MAX_HANDLES 4
#define MAX_BUFFERS 2

struct AhandleInitParams {
	unsigned short SampleRate;
	unsigned char  Channels;
	unsigned char  BitsPerSample;
	unsigned long  Flags;
	void           *FillCallback;
	void           *DoneCallback;
};

struct Ahandle {
	int            Used;
	int            SampleHandle;
	unsigned long  Volume;
	unsigned short SampleRate;
	unsigned char  Channels;
	unsigned char  BitsPerSample;
	unsigned long  InitFlags;
	int            AudioBufReadIndex;
	int            AudioBufWriteIndex;
	int            AudioBufInUse[MAX_BUFFERS];
	void           *AudioBuf[MAX_BUFFERS];
	unsigned long  AudioBufSize[MAX_BUFFERS];
	long           DoneResult;
	long           DoneCount;
};

// HMI's sample structure. Only the members that this file uses have names.
struct _SOS_START_SAMPLE {
	void          *SamplePtr;
	long          Unknown04[2];
	unsigned long SampleSize;
	long          Unknown10[3];
	void          *UserData;
	long          Unknown20[3];
	unsigned long Volume;
	long          Unknown30;
	unsigned long Rate;
	unsigned long BitsPerSample;
	unsigned long Channels;
	unsigned long Format;
	unsigned long PanPosition;
	long          Unknown48[5];
	void          (__cdecl *ProcessedCallback)(_SOS_START_SAMPLE *sample);
	void          (__cdecl *DoneCallback)(_SOS_START_SAMPLE *sample);
	long          Unknown64[35];
};

extern "C" {
unsigned long __cdecl sosDIGIGetBytesProcessed(unsigned driver, unsigned sample);
unsigned __cdecl sosDIGIStartSample(unsigned driver, _SOS_START_SAMPLE *sample);
unsigned __cdecl sosDIGIStopSample(unsigned driver, unsigned sample);
}

typedef long (__cdecl *AHANDLE_FILL_CALLBACK)(VQAHandle *vqa);
typedef long (__cdecl *AHANDLE_DONE_CALLBACK)(VQAHandle *vqa, void *buffer);

// From the game: the open sound driver, and the state and timer of its movie player.
extern unsigned DigiHandle;
extern int MovieInitState;
extern unsigned long __cdecl Movie_Timer_Callback(VQAHandle *vqa);

static int _AhandleDataStart;
static AHANDLE_FILL_CALLBACK _AhandleFillCallback;
static AHANDLE_DONE_CALLBACK _AhandleDoneCallback;
static Ahandle _handles[MAX_HANDLES];
static int _AhandleDataEnd;

void __cdecl Ahandle_Start(void);
void __cdecl Ahandle_End(void);
void __cdecl Sample_Processed(_SOS_START_SAMPLE *sample);
void __cdecl Sample_Done(_SOS_START_SAMPLE *sample);
long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long nbytes);
long __cdecl Close_Audio_Handler(VQAHandleP *vqap);
long __cdecl Start_Audio_Handler(VQAHandleP *vqap);
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes);
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap);

void __cdecl Ahandle_Start(void)
{
}

unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	VQAHandleP    *vqap = (VQAHandleP *)vqa;
	unsigned long d;

	d = sosDIGIGetBytesProcessed(DigiHandle, _handles[vqap->AudioHandleIndex].SampleHandle);
	d *= 2;
	d -= vqap->RepeatedBuffers * vqap->Config.HMIBufSize;
	d /= vqap->Channels * (vqap->BitsPerSample >> 3);

	return (d * VQA_TIMETICKS / vqap->SampleRate);
}

long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	long      error;
	VQAConfig *config = &((VQAHandleP *)vqa)->Config;

	switch (action) {
		case VQAAUDIO_INIT:
			if (MovieInitState == 4) {
				config->TimerCallback = Movie_Timer_Callback;
				config->RefreshRate = VQA_TIMETICKS;
				MovieInitState = 3;
			}

			error = 1;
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
			error = Stop_Audio_Handler((VQAHandleP *)vqa);
			break;

		case VQAAUDIO_STOP:
			error = Stop_Audio_Handler((VQAHandleP *)vqa);
			break;
	}

	return (error);
}

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long nbytes)
{
	VQAConfig         *config;
	AhandleInitParams *init;
	Ahandle           *handle;
	int               index;

	for (index = 0; index < MAX_HANDLES; index++) {
		if (_handles[index].Used == 0) {
			break;
		}
	}

	if (index == MAX_HANDLES || nbytes != sizeof(AhandleInitParams)) {
		return (0);
	}

	vqap->AudioHandleIndex = index;

	config = &vqap->Config;
	init = params;
	handle = &_handles[index];

	memset(handle, 0, sizeof(*handle));

	handle->Used = 1;
	handle->SampleHandle = -1;
	handle->Volume = config->Volume;

	if (config->AudioRate != -1) {
		handle->SampleRate = config->AudioRate;
	} else if (vqap->FrameRate != config->FrameRate) {
		handle->SampleRate = init->SampleRate * (unsigned)config->FrameRate / vqap->FrameRate;
	} else {
		handle->SampleRate = init->SampleRate;
	}

	handle->Channels = init->Channels;
	handle->BitsPerSample = init->BitsPerSample;
	handle->InitFlags = init->Flags;
	_AhandleFillCallback = (AHANDLE_FILL_CALLBACK)init->FillCallback;
	_AhandleDoneCallback = (AHANDLE_DONE_CALLBACK)init->DoneCallback;

	DPMI_Lock((void *)&Ahandle_Start, (long)&Ahandle_End - (long)&Ahandle_Start);
	DPMI_Lock(&_AhandleDataStart, (long)&_AhandleDataEnd - (long)&_AhandleDataStart);

	return (1);
}

long __cdecl Close_Audio_Handler(VQAHandleP *vqap)
{
	VQAConfig *config = &vqap->Config;
	Ahandle   *handle = &_handles[vqap->AudioHandleIndex];

	if (handle->SampleHandle != -1) {
		Stop_Audio_Handler(vqap);
	}

	handle->Used = 0;

	DPMI_Unlock((void *)&Ahandle_Start, (long)&Ahandle_End - (long)&Ahandle_Start);
	DPMI_Unlock(&_AhandleDataStart, (long)&_AhandleDataEnd - (long)&_AhandleDataStart);

	return (1);
}

long __cdecl Start_Audio_Handler(VQAHandleP *vqap)
{
	_SOS_START_SAMPLE sample;
	Ahandle           *handle;
	VQAConfig         *config;

	if (DigiHandle == -1) {
		return (0);
	}

	config = &vqap->Config;
	handle = &_handles[vqap->AudioHandleIndex];

	memset(&sample, 0, sizeof(sample));

	sample.UserData = vqap;
	sample.PanPosition = 0x8000;
	sample.Volume = config->Volume;
	sample.Rate = handle->SampleRate;
	sample.BitsPerSample = handle->BitsPerSample;
	sample.Channels = handle->Channels;

	if (handle->InitFlags & 1) {
		sample.Format = 0x4000;
	}

	sample.ProcessedCallback = Sample_Processed;
	sample.DoneCallback = Sample_Done;

	_AhandleFillCallback((VQAHandle *)vqap);
	_AhandleFillCallback((VQAHandle *)vqap);

	handle->AudioBufWriteIndex = 0;
	sample.SamplePtr = handle->AudioBuf[0];
	sample.SampleSize = config->HMIBufSize;
	handle->SampleHandle = sosDIGIStartSample(DigiHandle, &sample);

	if (handle->SampleHandle < 0) {
		return (0);
	}

	return (1);
}

long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes)
{
	VQAConfig *config = &vqap->Config;
	Ahandle   *handle = &_handles[vqap->AudioHandleIndex];
	int       index;
	int       next;

	if (buffer == NULL || nbytes == 0) {
		return (0);
	}

	if (handle->AudioBufInUse[handle->AudioBufReadIndex] == 1) {
		return (0);
	}

	index = handle->AudioBufReadIndex;
	handle->AudioBuf[index] = buffer;
	handle->AudioBufSize[index] = nbytes;
	handle->AudioBufInUse[index] = 1;

	next = index + 1;

	if (next >= MAX_BUFFERS) {
		next = 0;
	}

	handle->AudioBufReadIndex = next;

	return (1);
}

long __cdecl Stop_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];
	int     sample = handle->SampleHandle;
	int     i;

	if (sample != -1) {
		handle->SampleHandle = -1;
		handle->AudioBufReadIndex = 0;
		handle->AudioBufWriteIndex = 0;

		for (i = 0; i < MAX_BUFFERS; i++) {
			handle->AudioBufInUse[i] = 0;
		}

		if (sosDIGIStopSample(DigiHandle, sample) == 0) {
			return (1);
		}
	}

	return (0);
}

void __cdecl Sample_Processed(_SOS_START_SAMPLE *sample)
{
	VQAHandleP *vqap = (VQAHandleP *)sample->UserData;
	Ahandle    *handle = &_handles[vqap->AudioHandleIndex];
	int        next;

	handle->DoneResult = _AhandleDoneCallback((VQAHandle *)vqap, handle->AudioBuf[handle->AudioBufWriteIndex]);
	handle->DoneCount++;

	next = handle->AudioBufWriteIndex + 1;

	if (next >= MAX_BUFFERS) {
		next = 0;
	}

	handle->AudioBufInUse[handle->AudioBufWriteIndex] = 0;

	_AhandleFillCallback((VQAHandle *)vqap);

	if (handle->AudioBufInUse[next]) {
		handle->AudioBufWriteIndex = next;
		sample->SamplePtr = handle->AudioBuf[next];
		sample->SampleSize = handle->AudioBufSize[next];
	}
}

void __cdecl Sample_Done(_SOS_START_SAMPLE *sample)
{
	VQAHandleP *vqap = (VQAHandleP *)sample->UserData;
	Ahandle    *handle = &_handles[vqap->AudioHandleIndex];
	int        i;

	handle->SampleHandle = -1;
	handle->AudioBufReadIndex = 0;
	handle->AudioBufWriteIndex = 0;

	for (i = 0; i < MAX_BUFFERS; i++) {
		handle->AudioBufInUse[i] = 0;
	}
}

long __cdecl Get_Done_Result(VQAHandleP *vqap)
{
	return (_handles[vqap->AudioHandleIndex].DoneResult);
}

long __cdecl Get_Done_Count(VQAHandleP *vqap)
{
	return (_handles[vqap->AudioHandleIndex].DoneCount);
}

void __cdecl Ahandle_End(void)
{
}
#endif
