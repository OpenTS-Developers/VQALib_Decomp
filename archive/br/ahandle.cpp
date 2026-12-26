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
#include	"assert.h"

#define Direct_Sound_Object SoundObject

bool _restore_primary = false;
WAVEFORMATEX _restore_format;

AHANDLE_FILL_CALLBACK _AhandleFillCallback;
AHANDLE_DONE_CALLBACK _AhandleDoneCallback;

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long);
long __cdecl Close_Audio_Handler(VQAHandleP *vqap);
long __cdecl Start_Audio_Handler(VQAHandleP *vqap);
long __cdecl Stop_Audio_Handler(VQAHandleP *vqap);
long __cdecl Play_Audio_Handler(VQAHandleP *vqap);
long __cdecl Pause_Audio_Handler(VQAHandleP *vqap);
long __cdecl Resume_Audio_Handler(VQAHandleP *vqap);
long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes);
void CALLBACK AudioCallback(UINT event_id, UINT res1 , DWORD user, DWORD  res2, DWORD res3);
BOOL Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap);

bool restore_primary = false;
WAVEFORMATEX restore_format;

long __cdecl Open_Audio_Handler(VQAHandleP *vqap, AhandleInitParams *params, long b)
{
	//DebugString("Opening VQ audio handler\n");
	//DebugString("Current thread ID is %08x\n", GetCurrentThreadId());

	//if (!Audio_Available()) {
	//	return(VQAERR_AUDIO);
	//}

	int index = 0;
	while (index < Ahandle::MAX_HANDLES) {
		if (!_handles[index].Used) {
			break;
		}
		index++;
	}

	if (index == 1 || b != 16) {
		return(VQAERR_AUDIO);
	}

	VQAConfig *config = &vqap->Config;

	vqap->AudioHandleIndex = index;

	Ahandle *handle = &_handles[index];
	memset(handle, 0, sizeof(*handle));
	handle->Used = TRUE;
	handle->Volume = config->Volume;

	InitializeCriticalSection(&handle->CriticalSection);

	if (config->AudioRate != -1) {
		handle->SampleRate = config->AudioRate;
	} else {
		unsigned int frate = config->FrameRate;
		if (frate != vqap->FrameRate) {
			handle->SampleRate = params->SampleRate * frate / vqap->FrameRate;
		} else {
			handle->SampleRate = params->SampleRate;
		}
	}

#if 0
	DSCAPS dscaps;
	memset(&dscaps, 0, sizeof(dscaps));
	dscaps.dwSize = sizeof(DSCAPS);
	
	//DebugString("Audio.Lock_Mutex\n");
	//Audio.Lock_Mutex();

	Direct_Sound_Object->GetCaps(&dscaps);

	if (dscaps.dwFlags & DSCAPS_EMULDRIVER) {
		//DebugString("Ahandle detected emulated sound driver. LatencyAdjustment = %ld ticks\n", config->LatencyAdjustment);
	} else {
		config->LatencyAdjustment = 0;
	}

	//DebugString("Audio.Get_Primary_Buffer()\n");

	memset(&restore_format, 0, sizeof(restore_format));
	WAVEFORMATEX format;
	memset(&format, 0, sizeof(format));

	//DebugString("Getting current primary buffer format\n");
	//Audio.PrimaryBufferPtr->GetFormat(&restore_format, sizeof(restore_format), NULL);

	restore_primary = false;
	if (params->Channels != restore_format.nChannels || params->SampleRate != restore_format.nSamplesPerSec || params->BitsPerSample != restore_format.wBitsPerSample) {
		//DebugString("Changing primary buffer format\n");
		//Audio.Stop_Primary_Sound_Buffer();
		//DebugString("Primary buffer stopped\n");
		restore_primary = true;

		format.wFormatTag		= WAVE_FORMAT_PCM;
		format.nSamplesPerSec	= params->SampleRate;
		format.nChannels		= params->Channels;
		format.wBitsPerSample	= (short) params->BitsPerSample;
		format.nBlockAlign		= (unsigned short)( (params->BitsPerSample/8) * params->Channels);
		format.nAvgBytesPerSec	= params->SampleRate * format.nBlockAlign;

		//Audio.PrimaryBufferPtr->SetFormat(&format);
		//DebugString("Primary buffer format changed\n");
		//Audio.Start_Primary_Sound_Buffer(false);
	}
#endif

	//DebugString("Audio.Unlock_Mutex\n");
	//Audio.Unlock_Mutex();
	handle->Channels = params->Channels;
	handle->BitsPerSample = params->BitsPerSample;
	handle->InitFlags = params->Flags;
	_AhandleFillCallback = (AHANDLE_FILL_CALLBACK)params->FillCallback;
	_AhandleDoneCallback = (AHANDLE_DONE_CALLBACK)params->DoneCallback;

	//DebugString("Calling timeBeginPeriod\n");
	if (timeBeginPeriod(1000/VQA_TIMETICKS) == TIMERR_NOCANDO) {
		return(VQAERR_AUDIO);
	}
	//DebugString("Creating VQ audio timer thread\n");
	handle->TimerHandle = timeSetEvent ( 1000/VQA_TIMETICKS , 1 , AudioCallback , (DWORD)vqap , TIME_PERIODIC);
	//DebugString("VQ audio handler opened OK\n");
	if (handle->TimerHandle == 0) {
		return(VQAERR_AUDIO);
	}

	return(VQAERR_NONE);
}

long __cdecl Close_Audio_Handler(VQAHandleP *vqap)
{
	//DebugString("Closing VQ audio handler\n");

	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	//if (!handle->Used) {
	//	return(VQAERR_NONE);
	//}

	if (handle->SecondaryBufferPtr != NULL) {
	//	//DebugString("Stop_Audio_Handler\n");
		Stop_Audio_Handler(vqap);
	}

	//DebugString("Calling timeKillEvent\n");
	timeKillEvent(handle->TimerHandle);
	handle->TimerHandle = 0;

	//DebugString("Calling timeEndPeriod\n");
	timeEndPeriod(1000/VQA_TIMETICKS);

	handle->Used = false;

	#if 0
	if (_restore_primary) {
		//DebugString("Changing primary buffer format back to original\n");
		_restore_primary = false;

		//DebugString("Audio.Lock_Mutex()\n");
		//Audio.Lock_Mutex();

		//DebugString("Stopping primary buffer\n");
		//Audio.Stop_Primary_Sound_Buffer();

		////DebugString("Calling SetFormat\n");
		//Audio.PrimaryBufferPtr->SetFormat(&_restore_format);

		//Audio.Start_Primary_Sound_Buffer(false);

		//DebugString("Audio.Unlock_Mutex()\n");
		//Audio.Unlock_Mutex();
	}
	#endif
	
	//DebugString("Deleting the critical section object\n");
	DeleteCriticalSection(&handle->CriticalSection);

	//DebugString("VQ audio handler closed OK\n");
	return(VQAERR_NONE);
}

long __cdecl Start_Audio_Handler(VQAHandleP *vqap)
{
	VQAConfig *config = &vqap->Config;
	Ahandle *audio = &_handles[vqap->AudioHandleIndex];

	if (audio->Flags & AHANDLEF_IS_PAUSED) {
		//return(Play_Audio_Handler(vqap));
		audio->Flags &= ~AHANDLEF_IS_PAUSED;
		if (audio->SecondaryBufferPtr != NULL) {
			audio->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
			return(VQAERR_NONE);
		}
	}

	EnterCriticalSection(&audio->CriticalSection);

	//assert(audio->SecondaryBufferPtr == NULL);

	if (audio->SecondaryBufferPtr != NULL){
		audio->SecondaryBufferPtr->Stop();
		audio->SecondaryBufferPtr->Release();
		audio->SecondaryBufferPtr = NULL;
	}

	audio->SecondaryBufferSize = config->HMIBufSize*2;

	memset (&audio->BufferDesc , 0 , sizeof(DSBUFFERDESC));
	audio->BufferDesc.dwSize				= sizeof(DSBUFFERDESC);
	audio->BufferDesc.dwFlags				= DSBCAPS_CTRLALL;
	audio->BufferDesc.dwBufferBytes		= audio->SecondaryBufferSize;
	audio->BufferDesc.lpwfxFormat 		= (LPWAVEFORMATEX) &audio->DsBuffFormat;
	memset (&audio->DsBuffFormat , 0 , sizeof(WAVEFORMATEX));
	audio->DsBuffFormat.wFormatTag		= WAVE_FORMAT_PCM;
	audio->DsBuffFormat.nSamplesPerSec	= audio->SampleRate;
	audio->DsBuffFormat.nChannels			= audio->Channels;
	audio->DsBuffFormat.wBitsPerSample	= audio->BitsPerSample;
	audio->DsBuffFormat.nBlockAlign		= (short) ((audio->DsBuffFormat.wBitsPerSample/8) * audio->DsBuffFormat.nChannels);
	audio->DsBuffFormat.nAvgBytesPerSec	= audio->DsBuffFormat.nSamplesPerSec * audio->DsBuffFormat.nBlockAlign;

	//Audio.Lock_Mutex();
	Direct_Sound_Object->CreateSoundBuffer (&audio->BufferDesc , &audio->SecondaryBufferPtr , NULL);
	//Audio.Unlock_Mutex();

	if (audio->SecondaryBufferPtr == NULL) {
		LeaveCriticalSection(&audio->CriticalSection);
		return(VQAERR_AUDIO);
	}

	_AhandleFillCallback((VQAHandle *)vqap);
	_AhandleFillCallback((VQAHandle *)vqap);
	audio->AudioBufWriteIndex = 0;
	audio->EndLastAudioChunk = 0;
	audio->ChunksMovedToAudioBuffer = 0;
	audio->SecondaryBufferPtr->SetCurrentPosition (0);

	audio->SecondaryBufferPtr->SetVolume(Convert_HMI_To_Direct_Sound_Volume(audio->Volume));

	HRESULT return_code = audio->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
	if (return_code != DS_OK) {
		LeaveCriticalSection(&audio->CriticalSection);
		return(VQAERR_AUDIO);
	}
	LeaveCriticalSection(&audio->CriticalSection);
	return(VQAERR_NONE);
}

long __cdecl Load_Audio_Handler(VQAHandleP *vqap, void *buffer, long nbytes)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	if (buffer == NULL || nbytes == 0) {
		return(VQAERR_AUDIO);
	}

	//EnterCriticalSection(&handle->CriticalSection);
	if (handle->AudioBufInUse[handle->AudioBufReadIndex] == TRUE) {
		//LeaveCriticalSection(&handle->CriticalSection);
		return(VQAERR_AUDIO);
	}
	int readindex = handle->AudioBufReadIndex;
	handle->AudioBuf[readindex] = buffer;
	handle->AudioBufSize[readindex] = nbytes;
	handle->AudioBufInUse[readindex] = TRUE;
	Move_HMI_Audio_Block_To_Direct_Sound_Buffer(vqap);
	int index = readindex + 1;
	if (index >= Ahandle::MAX_BUFFERS) {
		index = 0;
	}
	handle->AudioBufReadIndex = index;
	//LeaveCriticalSection(&handle->CriticalSection);
	return(VQAERR_NONE);
}

long __cdecl Pause_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	EnterCriticalSection(&handle->CriticalSection);

	if (handle->Used && handle->SecondaryBufferPtr != NULL) {
		handle->SecondaryBufferPtr->Stop();
	}
	handle->Flags |= AHANDLEF_IS_PAUSED;

	LeaveCriticalSection(&handle->CriticalSection);

	return(VQAERR_NONE);
}

long __cdecl Play_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];

	long rc;
	if (!handle->Used || handle->SecondaryBufferPtr == NULL) {
		rc = (VQAERR_AUDIO);
	} else {
		//EnterCriticalSection(&handle->CriticalSection);

		rc = handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
		if (rc != S_OK) {
			//LeaveCriticalSection(&handle->CriticalSection);
			return (VQAERR_AUDIO);
		} else {
			//handle->PauseAdjust = Simple_Timer_Callback_Audio_Handler(NULL) - handle->LastTimerTick;
			//DebugString("Ahandle: PauseAdjust %ld\n", handle->PauseAdjust);
			//handle->Flags &= ~AHANDLEF_IS_PAUSED;
		}
		//LeaveCriticalSection(&handle->CriticalSection);
	}

	return(rc);
}

long __cdecl Stop_Audio_Handler(VQAHandleP *vqap)
{
	Ahandle *handle = &_handles[vqap->AudioHandleIndex];
	CRITICAL_SECTION *cs = &handle->CriticalSection;

	if (handle->SecondaryBufferPtr != NULL) {
		EnterCriticalSection(cs);
		if (handle->SecondaryBufferPtr != NULL) {
			handle->SecondaryBufferPtr->Stop();
			handle->SecondaryBufferPtr->Release();
			handle->SecondaryBufferPtr = NULL;
		}
		handle->AudioBufReadIndex = 0;
		handle->AudioBufWriteIndex = 0;
		for (int i = 0; i < Ahandle::MAX_BUFFERS; i++) {
			handle->AudioBufInUse[i] = false;
		}

		LeaveCriticalSection(cs);
	}
	return(VQAERR_NONE);
}

void CALLBACK AudioCallback ( UINT uTimerID, UINT, DWORD dwUser, DWORD, DWORD )
{
	Ahandle  	*audio;
	DWORD			play_cursor;
	DWORD			write_cursor;
	HRESULT		return_code;
	bool			buffer_stopped = false;
	DWORD			status;

	VQAHandle *vqa = (VQAHandle *)dwUser;
	VQAHandleP *vqap = (VQAHandleP *)dwUser;

	audio = &_handles[vqap->AudioHandleIndex];

	if (InterlockedIncrement(&audio->SuspendAudioCallback) != TRUE) {
		InterlockedDecrement(&audio->SuspendAudioCallback);
		return;
	}

	if (!(audio->Flags & AHANDLEF_IS_PAUSED)) {
		EnterCriticalSection(&audio->CriticalSection);

		if (audio->SecondaryBufferPtr != NULL && audio->TimerHandle == uTimerID) {
			return_code = audio->SecondaryBufferPtr->GetStatus(&status);
			if (return_code == S_OK && ((status & DSBSTATUS_PLAYING) || (status & DSBSTATUS_LOOPING))) {
				return_code = audio->SecondaryBufferPtr->GetCurrentPosition (&play_cursor , &write_cursor);

				if (return_code == S_OK) {
					bool write_more = false;

				#if 0
					if (return_code == DSERR_BUFFERLOST) {
						audio->SecondaryBufferPtr->Restore();
						audio->SecondaryBufferPtr->Stop();
						buffer_stopped = true;
						audio->SecondaryBufferPtr->SetCurrentPosition (0);
						audio->LastChunkPosition = 0;
						audio->EndLastAudioChunk = 0;
						write_more = true;
					}
				#endif

					if (play_cursor < audio->EndLastAudioChunk){
						write_more = true;
					}else{
						if ((play_cursor >= audio->SecondaryBufferSize / 2) && audio->EndLastAudioChunk==0){
							write_more = true;
						}
					}

					if (write_more) {
						_AhandleDoneCallback((VQAHandle *)vqa, audio->AudioBuf[audio->AudioBufWriteIndex]);
						audio->ChunksMovedToAudioBuffer++;
						int index = audio->AudioBufWriteIndex + 1;
						if (index >= Ahandle::MAX_BUFFERS) {
							index = 0;
						}
						audio->AudioBufInUse[audio->AudioBufWriteIndex] = FALSE;
						_AhandleFillCallback((VQAHandle *)vqa);

						if (audio->AudioBufInUse[index]) {
							audio->AudioBufWriteIndex = index;
						}

						//if (buffer_stopped == true) {
						//	audio->SecondaryBufferPtr->Play(0,0,DSBPLAY_LOOPING);
						//}
					}
				}
			}
		}
		LeaveCriticalSection(&audio->CriticalSection);
		InterlockedDecrement(&audio->SuspendAudioCallback);
		return;
	}

	InterlockedDecrement(&audio->SuspendAudioCallback);
}

BOOL Move_HMI_Audio_Block_To_Direct_Sound_Buffer(VQAHandleP *vqap)
{
	Ahandle  	*audio;

	LPVOID		play_buffer_ptr1;
	LPVOID		play_buffer_ptr2;
	DWORD			lock_length1;
	DWORD			lock_length2;
	unsigned		next_fill_pos;
	HRESULT		return_code;

	audio = &_handles[vqap->AudioHandleIndex];
	VQAConfig *config = &vqap->Config;

	if (audio->SecondaryBufferPtr == NULL) {
		return 0;
	}

	next_fill_pos = audio->EndLastAudioChunk;

	return_code= audio->SecondaryBufferPtr->Lock ((DWORD)next_fill_pos,
																	(DWORD)config->HMIBufSize,
																	&play_buffer_ptr1,
																	&lock_length1,
																	&play_buffer_ptr2,
																	&lock_length2,
																	0 );

	if (return_code!=DS_OK) return(FALSE);

	int index = audio->AudioBufReadIndex;

	#if 0
	if (audio->AudioBufSize[index] > lock_length1) {
		//DebugString("ShorT!");
	}
	#endif

	if (audio->AudioBufSize[index] > lock_length1) {
		memcpy((char*)play_buffer_ptr1, audio->AudioBuf[index], lock_length1);

		int left = audio->AudioBufSize[index] - lock_length1;
		if (left > lock_length2) {
			memcpy(play_buffer_ptr2, audio->AudioBuf[index], lock_length2);
		} else {
			memcpy(play_buffer_ptr2, audio->AudioBuf[index], left);
		}
	} else {
		memcpy(play_buffer_ptr1, audio->AudioBuf[index], audio->AudioBufSize[index]);
	}

	audio->SecondaryBufferPtr->Unlock(play_buffer_ptr1,
												lock_length1,
												play_buffer_ptr2,
												lock_length2);

	audio->LastChunkPosition = next_fill_pos;
	audio->EndLastAudioChunk = next_fill_pos + audio->AudioBufSize[index];
	if (audio->EndLastAudioChunk >= audio->SecondaryBufferSize) {
		audio->EndLastAudioChunk = 0;
	}

	return(TRUE);
}

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa)
{
	return Get_Game_Time_50();
}

void Pause_All_Audio_Handler(void)
{
	for (int i = 0; i < Ahandle::MAX_HANDLES; i++) {
		Ahandle *handle = &_handles[i];
		
		EnterCriticalSection(&handle->CriticalSection);
		
		if (handle->Used && handle->SecondaryBufferPtr != NULL) {
			//EnterCriticalSection(&handle->CriticalSection);

			handle->SecondaryBufferPtr->Stop();
			//handle->Flags |= AHANDLEF_IS_PAUSED;

			//LeaveCriticalSection(&handle->CriticalSection);
		}
		LeaveCriticalSection(&handle->CriticalSection);
	}
}

void Resume_All_Audio_Handler(void)
{
	for (int i = 0; i < Ahandle::MAX_HANDLES; i++) {
		Ahandle *handle = &_handles[i];
		if (handle->Used && handle->SecondaryBufferPtr != NULL) {
			//EnterCriticalSection(&handle->CriticalSection);

			handle->SecondaryBufferPtr->Play(0, 0, DSBPLAY_LOOPING);
			//handle->Flags &= ~AHANDLEF_IS_PAUSED;

			//LeaveCriticalSection(&handle->CriticalSection);
			
		}
	}
}

long __cdecl Lock_Audio_Handler(void)
{
	return(1);
}

long __cdecl Unlock_Audio_Handler(void)
{
	return(1);
}
