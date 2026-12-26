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
#include <fcntl.h>
#include <io.h>
#include <string.h>

// D2K: 0x004AD1B0
// TS: 0x006AB6A0
// RA2: 0x00778450
// YR: 0x007BF240
long __cdecl Disk_VQA_Stream_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	long fh;

	#if(INIT_LOCALS)
	long error = 0;
	#else
	long error;
	#endif

	unsigned char temp;

	fh = ((VQAHandleP *)vqa)->Config.StreamFileHandle;

	switch (action) {
		case VQACMD_OPEN:
			error = open((char *)buffer, (O_RDONLY|O_BINARY));

			if (error != -1) {
				((VQAHandleP *)vqa)->Config.StreamFileHandle = error;
				error = 0;
			}
			break;

		case VQACMD_READ:
			error = (read(fh, buffer, nbytes) != nbytes);
			break;

		case VQACMD_WRITE:
			error = 1;
			break;

		case VQACMD_SEEK:
			error = (lseek(fh, nbytes, (long)buffer) == -1);
			break;

		case VQACMD_SEEKPEEK:
			if (nbytes > 0) {
				error = (lseek(fh, nbytes - 1, (long)buffer) == -1);

				if (error == 0) {
					error = (read(fh, &temp, 1) != 1);
				}
			} else {
				error = (lseek(fh, nbytes, (long)buffer) == -1);

				if (error == 0) {
					error = (read(fh, &temp, 1) != 1);
				}

				if (error == 0) {
					error = (lseek(fh, -1, 1) == -1);
				}
			}
			break;

		case VQACMD_SIZE:
			*((long *)buffer) = filelength(fh);
			error = 0;
			break;

		case VQACMD_CLOSE:
			close(fh);
			error = 0;
			break;

		case VQACMD_INIT:
			error = 0;
			break;

		case VQACMD_CLEANUP:
			error = 0;
			break;
	}

	return (error);
}

// D2K: 0x004AD310
// TS: 0x006AB800
// RA2: 0x007785B0
// YR: 0x007BF3A0
long __cdecl Memory_VQA_Stream_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes)
{
	#if(INIT_LOCALS)
	long         error = 0;
	#else
	long         error;
	#endif

	VQAHandleP   *vqap;
	VQALoopCache *cache;

	vqap = (VQAHandleP *)vqa;
	cache = &vqap->LoopCache;

	switch (action) {
		case VQACMD_READ:
			if ((cache->Offset + nbytes) > cache->Bytes) {
				#if(INIT_LOCALS)
				error = 1;
				break;
				#else
				return (1);
				#endif
			}

			memcpy(buffer, &cache->Ptr[cache->Offset], nbytes);
			cache->Offset += nbytes;
			error = 0;
			break;

		case VQACMD_WRITE:
			error = 1;
			break;

		case VQACMD_OPEN:
		case VQACMD_SIZE:
		case VQACMD_CLOSE:
		case VQACMD_INIT:
		case VQACMD_CLEANUP:
			error = 0;
			break;

		case VQACMD_SEEK:
		case VQACMD_SEEKPEEK:
			switch ((long)buffer) {
				case 0:
					if (nbytes >= (int)cache->Buffer) {
						cache->Offset = nbytes - (int)cache->Buffer;
						/// #BUG doesn't set error
						break;
					} else {
						error = 1;
						break;
					}

				case 1:
					cache->Offset += nbytes;
					error = 0;
					break;

				case 2:
				default:
					error = 1;
					break;
			}
			break;
	}

	return (error);
}
