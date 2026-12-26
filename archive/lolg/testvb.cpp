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

#include <sys\timeb.h>
#include <conio.h>

long TestVBIBit(void)
{
	static struct timeb mytime;
	long          curtime;
	long          endtime;
	unsigned long high = 0;
	unsigned long low = 0;

	ftime(&mytime);
	curtime = ((mytime.time * 1000) + mytime.millitm);
	endtime = (curtime + (1000 / 4));

	while (endtime >= curtime) {
		ftime(&mytime);
		curtime = ((mytime.time * 1000) + mytime.millitm);

		if (inp(0x3DA) & 0x08) {
			high++;
		} else {
			low++;
		}
	}

	return (high > low);
}
