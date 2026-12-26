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

#ifdef __WATCOMC__
#define DEVNAME "Watcom"
#elif __BORLANDC__
#define DEVNAME "Borland"
#elif _MSC_VER
#define DEVNAME "MSVC"
#else
#define DEVNAME "???????????"
#endif

// TS: 0x00717F2C
// YR: 0x0084E7EC
char VerTag[] = {"$VER$" VQA_IDSTRING" "DEVNAME" ("VQA_DATE")"};
// TS: 0x00717F78
// YR: 0x0084E838
char ReqTag[] = {"$REQ$" VQA_REQUIRES};
