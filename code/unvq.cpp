/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <string.h>
#include "vqaplay.hh"

// D2K: 0x004AE8E0
// TS: 0x006AFDF0
// RA2: 0x0077CBD0
// YR: 0x007C39C0
void __cdecl UnVQ2_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned char  *dataend;
	unsigned char  *rowbase;
	unsigned char  *rowend;
	unsigned short *src;
	unsigned short command;
	unsigned long  count;
	unsigned long  paircount;
	unsigned long  i;
	int            k;
	int            r;
	unsigned long  pixelpair;
	unsigned short pix;
	unsigned short *cb;
	unsigned short *dstpixels;
	unsigned short *pixeldst;
	unsigned long  *dstpairs;
	unsigned long  solidpixel;
	int            blockrowstride;

	bufwidth *= 2;
	blockrowstride = bufwidth * 4;
	dataend = (unsigned char *)buffer + numrows * bufwidth * 4;
	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	rowend = rowbase + blocksperrow * 8;
	dst = rowbase;

	while (dst < dataend) {
		command = *src++;
		count = command & ~0xf000;

		switch (command & 0xf000) {
			case 0x2000:
				cb = (unsigned short *)(codebook + *src++ * 0x20);

				for (r = 4; r != 0; r--) {
					pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs = (unsigned long *)dst;

					for (i = count; i > 0; i--) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = count; i > 0; i--) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst += count * 8 - blockrowstride;
				break;

			case 0x1000:
				dst += count * 8;
				break;

			case 0x0000:
				solidpixel = *src++;
				pixelpair = (solidpixel << 16) | solidpixel;
				paircount = count * 2;
				dstpairs = (unsigned long *)dst;

				for (i = paircount; i > 0; i--) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth);

				for (i = paircount; i > 0; i--) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2);

				for (i = paircount; i > 0; i--) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2 + bufwidth);

				for (i = paircount; i > 0; i--) {
					*dstpairs++ = pixelpair;
				}

				dst += count * 8;
				break;

			case 0x3000:
				cb = (unsigned short *)(codebook + *src++ * 0x20);

				for (r = 4; r != 0; r--) {
					dstpixels = (unsigned short *)dst;

					for (k = 4; k != 0; k--) {
						pix = *cb;

						if ((pix & 0x8000) == 0) {
							pixeldst = dstpixels;

							for (i = count; i > 0; i--) {
								*pixeldst = pix;
								pixeldst += 4;
							}
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst += count * 8 - blockrowstride;
				break;

			case 0x7000:
				for (i = count; i > 0; i--) {
					cb = (unsigned short *)(codebook + *src++ * 0x20);
					dstpixels = (unsigned short *)dst;

					for (r = 4; r != 0; r--) {
						pixeldst = dstpixels;

						for (k = 4; k != 0; k--) {
							if ((*cb & 0x8000) == 0) {
								*pixeldst = *cb;
							}

							pixeldst++;
							cb++;
						}

						dstpixels += (unsigned long)bufwidth / 2;
					}

					dst += 8;
				}
				break;

			case 0x6000:
				for (i = count; i > 0; i--) {
					cb = (unsigned short *)(codebook + *src++ * 0x20);
					dstpairs = (unsigned long *)dst;

					for (r = 4; r != 0; r--) {
						pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
						cb += 2;
						dstpairs[0] = pixelpair;
						pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
						cb += 2;
						dstpairs[1] = pixelpair;
						dstpairs += (unsigned long)bufwidth / 4;
					}

					dst += 8;
				}
				break;

			case 0x5000:
				for (i = count; i > 0; i--) {
					solidpixel = *src;
					pixelpair = (solidpixel << 16) | solidpixel;
					src++;
					dstpairs = (unsigned long *)dst;

					for (r = 4; r != 0; r--) {
						dstpairs[0] = pixelpair;
						dstpairs[1] = pixelpair;
						dstpairs += (unsigned long)bufwidth / 4;
					}

					dst += 8;
				}
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = dst + blocksperrow * 8;
		}
	}
}

// D2K: 0x004AEC80
// TS: 0x006B0190
// RA2: 0x0077CF70
// YR: 0x007C3D60
void __cdecl UnVQ1_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long       blockrowstride;
	unsigned char       *end;
	unsigned char       *dst;
	unsigned char       *rowbase;
	unsigned char       *rowend;
	unsigned short      *src;
	unsigned long       command;
	unsigned short      cbindex;
	const unsigned char *cb;
	unsigned long       r;
	unsigned long       c;
	unsigned long       lo;
	unsigned long       hi;
	unsigned char       *p;
	unsigned short      v;

	bufwidth *= 2;
	blockrowstride = bufwidth * 4;
	end = (unsigned char *)buffer + ((unsigned long)numrows * bufwidth * 4);
	dst = (unsigned char *)buffer;
	rowbase = (unsigned char *)buffer;
	rowend = rowbase + ((unsigned long)blocksperrow * 8);
	src = (unsigned short *)pointers;

	while (dst < end) {
		command = (*src & 0xE000);
		cbindex = (*src & 0x1FFF);

		src++;

		switch (command) {
			case 0x0000:
				cb = (const unsigned char *)codebook + (cbindex << 5);

				for (r = 0; r < 4; r++) {
					lo = ((unsigned long)*(const unsigned short *)(cb + 2) << 16)
							| *(const unsigned short *)(cb + 0);
					cb += 4;
					*(unsigned long *)(dst + 0) = lo;

					hi = ((unsigned long)*(const unsigned short *)(cb + 2) << 16)
							| *(const unsigned short *)(cb + 0);
					cb += 4;
					*(unsigned long *)(dst + 4) = hi;

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0x2000:
				cb = (const unsigned char *)codebook + (cbindex << 5);

				for (r = 0; r < 4; r++) {
					p = dst;

					for (c = 0; c < 4; c++) {
						v = *(const unsigned short *)cb;

						if (v != 0x8000) {
							*(unsigned short *)p = v;
						}

						p += 2;
						cb += 2;
					}

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0x4000:
				dst += 8;
				break;

			default:
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + ((unsigned long)blocksperrow * 8);
		}
	}
}

// D2K: 0x004AEDD0
// TS: 0x006B02E0
// RA2: 0x0077D0C0
// YR: 0x007C3EB0
void __cdecl UnVQ2_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned char  *end;
	unsigned char  *rowbase;
	unsigned char  *rowend;
	unsigned short *src;
	unsigned short cbindex;
	unsigned long  command;
	unsigned long  count;
	unsigned long  codebookindex;
	unsigned long  i;
	int            r;
	int            c;
	unsigned short *codebookpixels;
	unsigned short *maskedcodebookpixels;
	unsigned long  *dstpairs;
	unsigned short *repeatpixeldst;
	unsigned long  pixelpair;
	unsigned short *dstpixels;
	unsigned short pixel;
	unsigned char  *bytesrc;
	int            blockrowstride;

	bufwidth *= 2;
	blockrowstride = bufwidth * 4;
	end = (unsigned char *)buffer + numrows * bufwidth * 4;
	dst = (unsigned char *)buffer;
	src = (unsigned short *)pointers;
	rowbase = dst;
	rowend = dst + blocksperrow * 8;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;
		count = 0;

		switch (command) {
			case 0x4000:
				count = (cbindex >> 7 & 0x3e) + 2;
				codebookindex = ((unsigned char *)src)[-2];
				codebookpixels = (unsigned short *)(codebook + codebookindex * 32);
				dstpairs = (unsigned long *)dst;

				for (r = 0; r < 4; r++) {
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					dstpairs[0] = pixelpair;
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					dstpairs[1] = pixelpair;
					dstpairs += (unsigned long)bufwidth / 4;
				}

				dst += 8;
				bytesrc = (unsigned char *)src;

				for (i = 0; i < count; i++) {
					codebookindex = *bytesrc++;
					codebookpixels = (unsigned short *)(codebook + codebookindex * 32);
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
						codebookpixels += 2;
						dstpairs[0] = pixelpair;
						pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
						codebookpixels += 2;
						dstpairs[1] = pixelpair;
						dstpairs += (unsigned long)bufwidth / 4;
					}

					dst += 8;
				}

				src = (unsigned short *)bytesrc;
				break;

			case 0x2000:
				count = (cbindex >> 7 & 0x3e) + 2;
				#if(SHORT_REPEAT_SETS_INDEX)
				codebookindex = cbindex & 0xff;
				#endif

			case 0xa000:
				if (count == 0) {
					codebookindex = cbindex;
					count = *(unsigned char *)src;
					src = (unsigned short *)((unsigned char *)src + 1);
				#if(!SHORT_REPEAT_SETS_INDEX)
				} else {
					codebookindex = cbindex & 0xff;
				#endif
				}

				codebookpixels = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = ((unsigned long)codebookpixels[1] << 16) | codebookpixels[0];
					codebookpixels += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = ((unsigned long)codebookpixels[1] << 16) | codebookpixels[0];
					codebookpixels += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst += (count << 3) - blockrowstride;
				break;

			case 0x0000:
				dst += (cbindex & 0xff) * 8;
				break;

			case 0x6000:
				codebookindex = cbindex;
				codebookpixels = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					((unsigned long *)dst)[0] = pixelpair;
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					((unsigned long *)dst)[1] = pixelpair;
					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0xc000:
				count = *(unsigned char *)src;
				src = (unsigned short *)((unsigned char *)src + 1);
				codebookindex = cbindex;
				maskedcodebookpixels = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *maskedcodebookpixels;

						if (pixel != 0x8000) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						maskedcodebookpixels++;
					}

					dst += bufwidth;
				}

				dst += (count << 3) - blockrowstride;
				break;

			case 0x8000:
				codebookindex = cbindex;
				maskedcodebookpixels = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						if (*maskedcodebookpixels != 0x8000) {
							*dstpixels = *maskedcodebookpixels;
						}

						dstpixels++;
						maskedcodebookpixels++;
					}

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = dst + blocksperrow * 8;
		}
	}
}

// D2K: 0x004AF180
// TS: 0x006B0690
// RA2: 0x0077D470
// YR: 0x007C4260
void __cdecl UnVQ1_C4_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long       blockrowstride;
	unsigned char       *end;
	unsigned char       *dst;
	unsigned char       *rowbase;
	unsigned char       *rowend;
	unsigned short      *src;
	unsigned long       command;
	unsigned short      cbindex;
	const unsigned char *cb;
	unsigned long       r;
	unsigned long       c;
	unsigned long       lo;
	unsigned long       hi;
	unsigned char       *p;
	unsigned short      v;

	bufwidth *= 2;
	blockrowstride = bufwidth * 2;
	end = (unsigned char *)buffer + ((unsigned long)numrows * bufwidth * 2);
	dst = (unsigned char *)buffer;
	rowbase = (unsigned char *)buffer;
	rowend = rowbase + ((unsigned long)blocksperrow * 8);
	src = (unsigned short *)pointers;

	while (dst < end) {
		command = (*src & 0xE000);
		cbindex = (*src & 0x1FFF);

		src++;

		switch (command) {
			case 0x0000:
				cb = (const unsigned char *)codebook + (cbindex << 4);

				for (r = 0; r < 2; r++) {
					lo = ((unsigned long)*(const unsigned short *)(cb + 2) << 16)
							| *(const unsigned short *)(cb + 0);
					cb += 4;
					*(unsigned long *)(dst + 0) = lo;

					hi = ((unsigned long)*(const unsigned short *)(cb + 2) << 16)
							| *(const unsigned short *)(cb + 0);
					cb += 4;
					*(unsigned long *)(dst + 4) = hi;

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0x2000:
				cb = (const unsigned char *)codebook + (cbindex << 4);

				for (r = 0; r < 2; r++) {
					p = dst;

					for (c = 0; c < 4; c++) {
						v = *(const unsigned short *)cb;

						if (v != 0x8000) {
							*(unsigned short *)p = v;
						}

						p += 2;
						cb += 2;
					}

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0x4000:
				dst += 8;
				break;

			default:
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + ((unsigned long)blocksperrow * 8);
		}
	}
}

// D2K: 0x004AF2C0
// TS: 0x006B07D0
// RA2: 0x0077D5B0
// YR: 0x007C43A0
void __cdecl UnVQ2_C4_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned char  *end;
	unsigned char  *rowbase;
	unsigned char  *rowend;
	unsigned short *src;
	unsigned short cbindex;
	unsigned long  command;
	unsigned long  count;
	unsigned long  codebookindex;
	unsigned long  i;
	int            r;
	int            c;
	unsigned short *codebookpixels;
	unsigned short *maskedcodebookpixels;
	unsigned long  *dstpairs;
	unsigned short *repeatpixeldst;
	unsigned long  pixelpair;
	unsigned short *dstpixels;
	unsigned short pixel;
	unsigned char  *bytesrc;
	int            blockrowstride;

	bufwidth *= 2;
	blockrowstride = bufwidth * 2;
	end = (unsigned char *)buffer + numrows * bufwidth * 2;
	dst = (unsigned char *)buffer;
	src = (unsigned short *)pointers;
	rowbase = dst;
	rowend = dst + blocksperrow * 8;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;
		count = 0;

		switch (command) {
			case 0x4000:
				count = (cbindex >> 7 & 0x3e) + 2;
				codebookindex = ((unsigned char *)src)[-2];
				codebookpixels = (unsigned short *)(codebook + codebookindex * 16);
				dstpairs = (unsigned long *)dst;

				for (r = 0; r < 2; r++) {
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					dstpairs[0] = pixelpair;
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					dstpairs[1] = pixelpair;
					dstpairs += (unsigned long)bufwidth / 4;
				}

				dst += 8;
				bytesrc = (unsigned char *)src;

				for (i = 0; i < count; i++) {
					codebookindex = *bytesrc++;
					codebookpixels = (unsigned short *)(codebook + codebookindex * 16);
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 2; r++) {
						pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
						codebookpixels += 2;
						dstpairs[0] = pixelpair;
						pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
						codebookpixels += 2;
						dstpairs[1] = pixelpair;
						dstpairs += (unsigned long)bufwidth / 4;
					}

					dst += 8;
				}

				src = (unsigned short *)bytesrc;
				break;

			case 0x2000:
				count = (cbindex >> 7 & 0x3e) + 2;
				#if(SHORT_REPEAT_SETS_INDEX)
				codebookindex = cbindex & 0xff;
				#endif

			case 0xa000:
				if (count == 0) {
					codebookindex = cbindex;
					count = *(unsigned char *)src;
					src = (unsigned short *)((unsigned char *)src + 1);
				#if(!SHORT_REPEAT_SETS_INDEX)
				} else {
					codebookindex = cbindex & 0xff;
				#endif
				}

				codebookpixels = (unsigned short *)(codebook + codebookindex * 16);

				for (r = 0; r < 2; r++) {
					pixelpair = ((unsigned long)codebookpixels[1] << 16) | codebookpixels[0];
					codebookpixels += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = ((unsigned long)codebookpixels[1] << 16) | codebookpixels[0];
					codebookpixels += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst += (count << 3) - blockrowstride;
				break;

			case 0x0000:
				dst += (cbindex & 0xff) * 8;
				break;

			case 0x6000:
				codebookindex = cbindex;
				codebookpixels = (unsigned short *)(codebook + codebookindex * 16);

				for (r = 0; r < 2; r++) {
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					((unsigned long *)dst)[0] = pixelpair;
					pixelpair = codebookpixels[0] | ((unsigned long)codebookpixels[1] << 16);
					codebookpixels += 2;
					((unsigned long *)dst)[1] = pixelpair;
					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;

			case 0xc000:
				count = *(unsigned char *)src;
				src = (unsigned short *)((unsigned char *)src + 1);
				codebookindex = cbindex;
				maskedcodebookpixels = (unsigned short *)(codebook + codebookindex * 16);

				for (r = 0; r < 2; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *maskedcodebookpixels;

						if (pixel != 0x8000) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						maskedcodebookpixels++;
					}

					dst += bufwidth;
				}

				dst += (count << 3) - blockrowstride;
				break;

			case 0x8000:
				codebookindex = cbindex;
				maskedcodebookpixels = (unsigned short *)(codebook + codebookindex * 16);

				for (r = 0; r < 2; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						if (*maskedcodebookpixels != 0x8000) {
							*dstpixels = *maskedcodebookpixels;
						}

						dstpixels++;
						maskedcodebookpixels++;
					}

					dst += bufwidth;
				}

				dst += 8 - blockrowstride;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = dst + blocksperrow * 8;
		}
	}
}
