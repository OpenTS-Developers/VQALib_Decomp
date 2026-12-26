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

// D2K: 0x004AD3E0
// TS: 0x006AFD70
// RA2: 0x0077CB20
// YR: 0x007C3910
void VQA_SetTimer(VQAHandleP *vqap, long time)
{
	unsigned long curtime;

	vqap->TickOffset = 0;
	curtime = VQA_GetTime(vqap);
	vqap->TickOffset = (time - curtime);
}

// D2K: 0x004AD410
// TS: 0x006AFDB0
// RA2: 0x0077CB60
// YR: 0x007C3950
void VQA_StepTimer(VQAHandleP *vqap, long step)
{
	vqap->TickOffset += step;
}

// D2K: 0x004AD420
// TS: 0x006AFDC0
// RA2: 0x0077CB70
// YR: 0x007C3960
unsigned long VQA_GetTime(VQAHandleP *vqap)
{
	unsigned long ticks;

	ticks = (vqap->Config.TimerCallback((VQAHandle *)vqap) * VQA_TIMETICKS) / vqap->Config.RefreshRate;
	ticks += vqap->TickOffset;

	return (ticks);
}

#if(GET_MOVIE_TIME)
// RA2: 0x0077CBA0
// YR: 0x007C3990
unsigned long VQA_GetMovieTime(VQAHandle *vqa)
{
	VQAHandleP    *vqap;
	VQAConfig     *config;
	unsigned long rate;
	unsigned long ticks;

	vqap = (VQAHandleP *)vqa;
	config = &vqap->Config;
	rate = config->RefreshRate;

	ticks = (config->TimerCallback((VQAHandle *)vqap) * VQA_TIMETICKS) / rate;
	ticks += vqap->TickOffset;

	return (ticks);
}
#endif
