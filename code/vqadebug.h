/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef VQADEBUG_H
#define VQADEBUG_H

// Tiberian Sun 1.17 and 1.17a print the debug text in the release build too.
#if defined(_DEBUG) || TS_PATCH == 117
#define _DEBUG_PRINT
#endif

#ifdef _DEBUG_PRINT
extern void __cdecl DebugString(const char *string, ...);
extern void __cdecl DebugStringNoID(const char *string, ...);
#else
inline void __cdecl DebugString(const char *string, ...) {}
inline void __cdecl DebugStringNoID(const char *string, ...) {}
#endif

#endif
