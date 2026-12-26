/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef AHANDLE_H
#define AHANDLE_H

#pragma once

#include "vqaplay.h"

struct AhandleInitParams {
	unsigned short SampleRate;
	unsigned char  Channels;
	unsigned char  BitsPerSample;
	unsigned long  Flags;
	void           *FillCallback;
	void           *DoneCallback;
};

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa);
unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa);

long __cdecl Audio_Handler_Dummy(void);
long __cdecl Lock_Audio_Handler(void);
long __cdecl Unlock_Audio_Handler(void);
long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);

typedef long (__cdecl *AHANDLE_FILL_CALLBACK)(VQAHandle *vqa);
typedef long (__cdecl *AHANDLE_DONE_CALLBACK)(VQAHandle *vqa, void *buffer);

#endif
