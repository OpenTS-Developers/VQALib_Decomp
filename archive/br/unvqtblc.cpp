/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "unvqtblc.h"

extern "C" double __cdecl pow(double x, double y);

#define  NULL 0

//#include "_vqa.h"
#include "assert.h"
//#include "dsurface.h"

typedef unsigned long       DWORD;
typedef unsigned char       BYTE;
typedef unsigned short      WORD;

#define MAKEWORD(a, b)      ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define MAKELONG(a, b)      ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l)           ((WORD)(l))
#define HIWORD(l)           ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
#define LOBYTE(w)           ((BYTE)(w))
#define HIBYTE(w)           ((BYTE)(((WORD)(w) >> 8) & 0xFF))

unsigned short *HicolorTable;

void Hicolor_Clear_Table(void)
{
	delete [] HicolorTable;
	HicolorTable = NULL;
}

extern float HicolorGamma;

void Hicolor_Set_Color_Mode(int cmode)
{
	char greenshift, blueshift, redshift;

	switch (cmode) {
		case COLORMODE_655:
			greenshift = 5;
			blueshift = 0;
			redshift = 11;
			break;
		case COLORMODE_565:
			greenshift = 6;
			blueshift = 0;
			redshift = 11;
			break;
		case COLORMODE_556:
			greenshift = 6;
			blueshift = 1;
			redshift = 11;
			break;
		case COLORMODE_555:
			greenshift = 5;
			blueshift = 0;
			redshift = 10;
			break;
		default:
			greenshift = 5;
			blueshift = 0;
			redshift = 10;
			break;
	}

	double gamma = (HicolorGamma - 1.0) * 0.8 + 1.0;

	for (int r = 0; r < 32; r++) {
		for (int g = 0; g < 32; g++) {
			for (int b = 0; b < 32; b++) {
				int rv = (int)(pow(r / 31.0, 1.0 / gamma) * 31.0 + 0.5);
				int gv = (int)(pow(g / 31.0, 1.0 / gamma) * 31.0 + 0.5);
				int bv = (int)(pow(b / 31.0, 1.0 / gamma) * 31.0 + 0.5);

				if (rv > 31) {
					rv = 31;
				}
				if (gv > 31) {
					gv = 31;
				}
				if (bv > 31) {
					bv = 31;
				}

				HicolorTable[(unsigned short)(r << 10) | (unsigned short)(g << 5) | (unsigned short)b] = (unsigned short)(rv << redshift) | (unsigned short)(gv << greenshift) | (unsigned short)(bv << blueshift);
			}
		}
	}
}

void Hicolor_Translate(void *buffer, int size)
{
	unsigned short *buf = (unsigned short *)buffer;
	for (int i = 0; i < size; i++) {
		if ((*buf & 0x8000) == 0) {
			*buf = HicolorTable[*buf];
			if (*buf == 0x8000) {
				*buf = 0x8002;
			}
		} else {
			*buf = 0x8000;
		}
		buf++;
	}
}

void __cdecl UnVQ2_4x4_Table(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer, unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	unsigned long rowbytes = bufwidth * 2;
	unsigned long linebytes = blocksperrow * 8;
	unsigned long blockbytes = rowbytes * 4;
	unsigned char *end = buffer + numrows * 4 * rowbytes;
	unsigned short *src = (unsigned short *)pointers;
	unsigned char *rowend = buffer + linebytes;
	unsigned char *dst = buffer;
	unsigned long color;
	unsigned long i;
	unsigned long r;
	unsigned long c;

	while (dst < end) {
		unsigned long word = *src++;
		unsigned long count = word & ~0xf000;

		switch (word & 0xf000) {
			case 0x0000: {
				unsigned long *ptr;

				color = HicolorTable[*src++];
				color |= color << 16;

				ptr = (unsigned long *)dst;
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes * 2);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes * 2 + rowbytes);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				dst += count * 8;
				break;
			}

			case 0x1000:
				dst += count * 8;
				break;

			case 0x2000: {
				unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

				for (r = 0; r < 4; r++) {
					unsigned long *ptr;

					color = cb[0] | (cb[1] << 16);
					ptr = (unsigned long *)dst;
					for (i = 0; i < count; i++) {
						*ptr = color;
						ptr += 2;
					}

					color = cb[2] | (cb[3] << 16);
					cb += 4;
					ptr = (unsigned long *)(dst + 4);
					for (i = 0; i < count; i++) {
						*ptr = color;
						ptr += 2;
					}

					dst += rowbytes;
				}

				dst -= blockbytes;
				dst += count * 8;
				break;
			}

			case 0x3000: {
				unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

				for (r = 0; r < 4; r++) {
					unsigned short *pixel = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						unsigned short value = *cb;

						if (value != 0x8000) {
							unsigned short *ptr = pixel;

							for (i = 0; i < count; i++) {
								*ptr = value;
								ptr += 4;
							}
						}

						pixel++;
						cb++;
					}

					dst += rowbytes;
				}

				dst -= blockbytes;
				dst += count * 8;
				break;
			}

			case 0x5000:
				for (i = 0; i < count; i++) {
					unsigned long *ptr = (unsigned long *)dst;

					color = HicolorTable[*src++];
					color |= color << 16;

					for (r = 0; r < 4; r++) {
						ptr[0] = color;
						ptr[1] = color;
						ptr += rowbytes / 4;
					}

					dst += 8;
				}
				break;

			case 0x6000:
				for (i = 0; i < count; i++) {
					unsigned long *ptr = (unsigned long *)dst;
					unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

					for (r = 0; r < 4; r++) {
						color = cb[0] | (cb[1] << 16);
						cb += 2;
						ptr[0] = color;
						color = cb[0] | (cb[1] << 16);
						cb += 2;
						ptr[1] = color;
						ptr += rowbytes / 4;
					}

					dst += 8;
				}
				break;

			case 0x7000:
				for (i = 0; i < count; i++) {
					unsigned short *line = (unsigned short *)dst;
					unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

					for (r = 0; r < 4; r++) {
						unsigned short *pixel = line;

						for (c = 0; c < 4; c++) {
							if (*cb != 0x8000) {
								*pixel = *cb;
							}

							pixel++;
							cb++;
						}

						line += rowbytes / 2;
					}

					dst += 8;
				}
				break;
		}

		if (dst == rowend) {
			buffer += rowbytes * 4;
			dst = buffer;
			rowend = buffer + linebytes;
		}
	}
}

// The original has the 4x4 code here too: it writes four lines per block.
void __cdecl UnVQ2_4x2_Table(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer, unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	unsigned long rowbytes = bufwidth * 2;
	unsigned long linebytes = blocksperrow * 8;
	unsigned long blockbytes = rowbytes * 4;
	unsigned char *end = buffer + numrows * 4 * rowbytes;
	unsigned short *src = (unsigned short *)pointers;
	unsigned char *rowend = buffer + linebytes;
	unsigned char *dst = buffer;
	unsigned long color;
	unsigned long i;
	unsigned long r;
	unsigned long c;

	while (dst < end) {
		unsigned long word = *src++;
		unsigned long count = word & ~0xf000;

		switch (word & 0xf000) {
			case 0x0000: {
				unsigned long *ptr;

				color = HicolorTable[*src++];
				color |= color << 16;

				ptr = (unsigned long *)dst;
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes * 2);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				ptr = (unsigned long *)(dst + rowbytes * 2 + rowbytes);
				for (i = 0; i < count * 2; i++) {
					*ptr++ = color;
				}

				dst += count * 8;
				break;
			}

			case 0x1000:
				dst += count * 8;
				break;

			case 0x2000: {
				unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

				for (r = 0; r < 4; r++) {
					unsigned long *ptr;

					color = cb[0] | (cb[1] << 16);
					ptr = (unsigned long *)dst;
					for (i = 0; i < count; i++) {
						*ptr = color;
						ptr += 2;
					}

					color = cb[2] | (cb[3] << 16);
					cb += 4;
					ptr = (unsigned long *)(dst + 4);
					for (i = 0; i < count; i++) {
						*ptr = color;
						ptr += 2;
					}

					dst += rowbytes;
				}

				dst -= blockbytes;
				dst += count * 8;
				break;
			}

			case 0x3000: {
				unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

				for (r = 0; r < 4; r++) {
					unsigned short *pixel = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						unsigned short value = *cb;

						if (value != 0x8000) {
							unsigned short *ptr = pixel;

							for (i = 0; i < count; i++) {
								*ptr = value;
								ptr += 4;
							}
						}

						pixel++;
						cb++;
					}

					dst += rowbytes;
				}

				dst -= blockbytes;
				dst += count * 8;
				break;
			}

			case 0x5000:
				for (i = 0; i < count; i++) {
					unsigned long *ptr = (unsigned long *)dst;

					color = HicolorTable[*src++];
					color |= color << 16;

					for (r = 0; r < 4; r++) {
						ptr[0] = color;
						ptr[1] = color;
						ptr += rowbytes / 4;
					}

					dst += 8;
				}
				break;

			case 0x6000:
				for (i = 0; i < count; i++) {
					unsigned long *ptr = (unsigned long *)dst;
					unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

					for (r = 0; r < 4; r++) {
						color = cb[0] | (cb[1] << 16);
						cb += 2;
						ptr[0] = color;
						color = cb[0] | (cb[1] << 16);
						cb += 2;
						ptr[1] = color;
						ptr += rowbytes / 4;
					}

					dst += 8;
				}
				break;

			case 0x7000:
				for (i = 0; i < count; i++) {
					unsigned short *line = (unsigned short *)dst;
					unsigned short *cb = (unsigned short *)(codebook + *src++ * 32);

					for (r = 0; r < 4; r++) {
						unsigned short *pixel = line;

						for (c = 0; c < 4; c++) {
							if (*cb != 0x8000) {
								*pixel = *cb;
							}

							pixel++;
							cb++;
						}

						line += rowbytes / 2;
					}

					dst += 8;
				}
				break;
		}

		if (dst == rowend) {
			buffer += rowbytes * 4;
			dst = buffer;
			rowend = buffer + linebytes;
		}
	}
}

#define __int8 char
#define __int16 short
#define __int32 long

void __cdecl UnVQ1_4x4_Table(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer, unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow != 0);
	assert(numrows != 0);
	assert(bufwidth != 0);

	unsigned long row_stride2 = 2 * bufwidth;
	unsigned int total = numrows * row_stride2;
	unsigned long step = 8 * blocksperrow;
	unsigned char *data_end = buffer + (total * 4);
	unsigned char *row_end = buffer + step;
	unsigned short *src = (unsigned short *)pointers;
	unsigned char* dst = buffer;

	unsigned long i;
	unsigned long j;
	unsigned short index;
	unsigned long type;

	while (dst < data_end) {
		type = (*src & 0xE000);
		index = (*src & 0x1FFF);
		src++;

		switch (type)
		{
			case 0: {
				unsigned short *cb = (unsigned short *)&codebook[32 * index];

				unsigned int w0;
				unsigned int w1;
				unsigned int w2;
				unsigned int w3;
				for (i = 0; i != 2; i++) {
					w0 = cb[0];
					w1 = cb[1];
					((unsigned int *)dst)[0] = w0 | (w1 << 16);
					cb += 2;
					w2 = cb[0];
					w3 = cb[1];
					((unsigned int *)dst)[1] = w2 | (w3 << 16);
					cb += 2;

					cb += 4;
					dst += 2 * row_stride2;
				}
				dst += 8 - (int)(row_stride2 << 2);
				break;
			}

			case 0x2000: {
				unsigned short *cb = (unsigned short *)&codebook[32 * index];
				for (i = 0; i != 2; i++) {
					unsigned short *d = (unsigned short *)dst;
					for (j = 0; j != 4; j++) {
						unsigned short c = cb[0];
						if ((c & 0x8000) == 0) {
							d[0] = c;
						}
						d++;
						cb++;
					}
					cb += 4;
					dst += (2 * row_stride2);
				}
				dst += 8 - (int)(row_stride2 << 2);
				break;
			}

			case 0x4000:
				dst += 8;
				break;
		}

		if (dst == row_end) {
			dst = buffer + bufwidth + (row_stride2 << 1);
			buffer = dst;
			row_end = buffer + (blocksperrow << 3);
		}
	}
}

void __cdecl UnVQ1_4x2_Table(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer, unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	codebook = codebook;
	pointers = pointers;
	buffer = buffer;
	blocksperrow = blocksperrow;
	numrows = numrows;

	assert(codebook != 0);
	assert(pointers != 0);
	assert(buffer != 0);
	assert(blocksperrow != 0);
	assert(numrows != 0);
	assert(bufwidth != 0);
}
