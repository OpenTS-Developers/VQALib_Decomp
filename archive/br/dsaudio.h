/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DS_AUDIO_H
#define DS_AUDIO_H

#include <windows.h>
#include <dsound.h>

#define AHANDLEF_IS_PAUSED (1<<0)

struct Ahandle {
	enum {
		MAX_HANDLES = 1,
		MAX_BUFFERS = 2,
	};

	BOOL                Used;
	unsigned int        Volume;
	unsigned short      SampleRate;
	unsigned char       Channels;
	unsigned char       BitsPerSample;
	char                Reserved1[8];
	unsigned long       LastPlaybackPosition;
	unsigned long       LastTimerTick;
	unsigned long       TickCount;
	unsigned long       InitFlags;
	unsigned long       Flags;
	char                Reserved2[20];
	int                 AudioBufReadIndex;
	int                 AudioBufWriteIndex;
	BOOL                AudioBufInUse[MAX_BUFFERS];
	void                *AudioBuf[MAX_BUFFERS];
	unsigned long       AudioBufSize[MAX_BUFFERS];
	int                 dw_5C;
	UINT                TimerHandle;
	DSBUFFERDESC        BufferDesc;
	WAVEFORMATEX        DsBuffFormat;
	LPDIRECTSOUNDBUFFER SecondaryBufferPtr;
	unsigned long       SecondaryBufferSize;
	unsigned long       ChunksMovedToAudioBuffer;
	unsigned long       LastChunkPosition;
	unsigned long       EndLastAudioChunk;
	CRITICAL_SECTION    CriticalSection;
	LONG                SuspendAudioCallback;
};

extern Ahandle _handles[Ahandle::MAX_HANDLES];

int Convert_HMI_To_Direct_Sound_Volume(float volume);
extern LPDIRECTSOUND SoundObject;

extern unsigned long Get_Game_Time_50();

#endif DS_AUDIO_H
