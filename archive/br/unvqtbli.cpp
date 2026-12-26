/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "unvqtblc.h"

#define  NULL 0

bool Hicolor_Init_Table(int cmode)
{
	HicolorTable = new unsigned short[65535-1];
	if (HicolorTable == NULL) {
		return false;
	}

	Hicolor_Set_Color_Mode(cmode);
	return true;
}
