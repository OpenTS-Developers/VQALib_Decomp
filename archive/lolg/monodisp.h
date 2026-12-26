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

#ifndef VQMMONO_H
#define VQMMONO_H

#ifdef __cplusplus
extern "C" {
#endif

void __cdecl Mono_Enable(void);
void __cdecl Mono_Disable(void);
void __cdecl Mono_Set_Cursor(long x, long y);
void __cdecl Mono_Clear_Screen(void);
void __cdecl Mono_Scroll(long lines);
void __cdecl Mono_Put_Char(long character, long attrib);
void __cdecl Mono_Draw_Rect(long x, long y, long w, long h, long attrib,
		long thick);

void __cdecl Mono_Text_Print(void const *text, long x, long y, long attrib);
void __cdecl Mono_Print(void const *text);
short __cdecl Mono_View_Page(long page);
short __cdecl Mono_X(void);
short __cdecl Mono_Y(void);

#ifdef __cplusplus
}
#endif

#endif
