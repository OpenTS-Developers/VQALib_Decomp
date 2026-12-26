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

#ifndef VQMIFF_H
#define VQMIFF_H

typedef struct _FormHeader {
	long id;
	long size;
	long type;
} FormHeader;

typedef struct _Context {
	long id;
	long size;
	long scan;
} Context;

typedef struct _IFFHandle {
	long       fh;
	long       flags;
	FormHeader form;
	long       scan;
	Context    cn;
} IFFHandle;

#define IFFB_READ  0
#define IFFB_WRITE 1
#define IFFF_READ  (1<<IFFB_READ)
#define IFFF_WRITE (1<<IFFB_WRITE)

#define IFFERR_EOF   -1
#define IFFERR_READ  -2
#define IFFERR_WRITE -3
#define IFFERR_NOMEM -4

#define REVERSE_LONG(id) (unsigned long)((((unsigned long)(id)>>24) \
		&0x000000FFL)|(((unsigned long)(id)>>8) \
		&0x0000FF00L)|(((unsigned long)(id)<<8) \
		&0x00FF0000L)|(((unsigned long)(id)<<24)&0xFF000000L))

#define REVERSE_WORD(id) ((unsigned short)((((unsigned short)(id)<<8) \
		&0x00FF00)|(((unsigned short)(id)>>8)&0x0FF)))

#define PADSIZE(size) (((size)+1)&(~1))

#define ALIGNUP(p, size) ((p + (size - 1)) & ~(size - 1))

#ifndef MAKE_ID
#define MAKE_ID(a,b,c,d) ((long)((long)(d)<<24)|((long)(c)<<16)| \
		((long)(b)<<8)|(long)(a))
#endif

#define ID_FORM MAKE_ID('F','O','R','M')
#define ID_LIST MAKE_ID('L','I','S','T')
#define ID_PROP MAKE_ID('P','R','O','P')
#define ID_NULL MAKE_ID(' ',' ',' ',' ')

IFFHandle *OpenIFF(char *, long);
void CloseIFF(IFFHandle *);
long ReadForm(IFFHandle *, FormHeader *);
long WriteForm(IFFHandle *, FormHeader *);
long ReadChunkHeader(IFFHandle *);
long WriteChunkHeader(IFFHandle *, long, long);
long WriteChunk(IFFHandle *, long, char *, long);
long WriteChunkBytes(IFFHandle *, char *, long);
long ReadChunkBytes(IFFHandle *, char *, long);
long SkipChunkBytes(IFFHandle *, long);
long FindChunk(IFFHandle *, long);
char *IDtoStr(long, char *);
long CurrentFilePos(IFFHandle *);

#endif
