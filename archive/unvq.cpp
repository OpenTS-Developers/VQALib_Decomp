/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#if(LOLG && !LOLGDX)
// Set to decode at half size from the averaged codebook.
extern int UseAverageCodebook;
// The same decoder with a table of 2x2 blocks, each pixel the average of a quarter of the 4x4 block.
extern void __cdecl UnVQ2_C0_4x4_TRANS_HALF_AVERAGE(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);
#endif

void __cdecl UnVQ2_C0_4x4_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned short *src;
	unsigned char  *rowbase;
	unsigned short word;
	unsigned long  total;
	unsigned char  *cb;
	unsigned long  buf;
	unsigned long  width;
	unsigned char  color;
	int            c;
	int            r;
	unsigned long  i;
	unsigned long  count;

	width = bufwidth;
	src = (unsigned short *)pointers;
	dst = buffer;
	rowbase = buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if (word & 0x8000) {
			switch (word & 0xf000) {
				case 0xf000:
					color = word & 0xff;

					if ((int)color) {
						for (r = 0; r < 4; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 4;
					}

					dst += 4;
					src++;
					buf++;
					break;

				case 0xe000:
					word &= 0x0fff;
					cb = codebook + word * 16;

					for (r = 0; r < 4; r++) {
						for (c = 0; c < 4; c++) {
							if ((int)*cb) {
								*dst = *cb;
							}

							dst++;
							cb++;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 4;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xc000:
					count = word & 0x0fff;
					src++;

					for (i = 0; i < count / 2; i++) {
						word = *src;
						color = (word & 0xff00) >> 8;

						if ((int)color) {
							for (r = 0; r < 4; r++) {
								for (c = 0; c < 4; c++) {
									*dst++ = color;
								}

								dst -= 4;
								dst += width;
							}

							dst -= width * 4;
						}

						dst += 4;
						color = word & 0xff;

						if ((int)color) {
							for (r = 0; r < 4; r++) {
								for (c = 0; c < 4; c++) {
									*dst++ = color;
								}

								dst -= 4;
								dst += width;
							}

							dst -= width * 4;
						}

						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xb000:
					color = word & 0xff;
					count = word & 0x0f00;
					count >>= 8;

					if ((int)color) {
						for (r = 0; r < 4; r++) {
							for (i = 0; i < count * 4; i++) {
								*dst++ = color;
							}

							dst -= count * 4;
							dst += width;
						}

						dst -= width * 4;
					}

					dst += count * 4;
					src++;
					buf += count;
					break;

				case 0xa000:
					count = word & 0x0fff;
					src++;
					word = *src;

					if (word & 0x8000) {
						switch (word & 0xc000) {
							case 0xc000:
								word &= 0x0fff;
								cb = codebook + word * 16;

								for (r = 0; r < 4; r++) {
									for (i = 0; i < count; i++) {
										for (c = 0; c < 4; c++) {
											if ((int)*cb) {
												*dst = *cb;
											}

											dst++;
											cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst -= count * 4;
									dst += width;
								}

								dst -= width * 4;
								dst += count * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								color = word & 0xff;

								if ((int)color) {
									for (r = 0; r < 4; r++) {
										for (i = 0; i < count * 4; i++) {
											*dst++ = color;
										}

										dst -= count * 4;
										dst += width;
									}

									dst -= width * 4;
								}

								dst += count * 4;
								src++;
								buf += count;
								break;
						}
					} else {

						cb = codebook + word * 16;

						for (r = 0; r < 4; r++) {
							for (i = 0; i < count; i++) {
								for (c = 0; c < 4; c++) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst -= count * 4;
							dst += width;
						}

						dst -= width * 4;
						dst += count * 4;
						src++;
						buf += count;
					}
					break;
			}
		} else {

			cb = codebook + word * 16;

			for (r = 0; r < 4; r++) {
				for (c = 0; c < 4; c++) {
					*dst++ = *cb++;
				}

				dst -= 4;
				dst += width;
			}

			dst -= width * 4;
			dst += 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += width * 4;
			dst = rowbase;
		}
	}
}

void __cdecl UnVQ2_C0_4x4_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *cb;
	unsigned long  i;
	unsigned short *src;
	int            index;
	unsigned long  width;
	unsigned char  *dst;
	unsigned long  buf;
	unsigned char  *rowbase;
	int            r;
	unsigned short word;
	unsigned long  count;
	unsigned long  total;
	unsigned char  color;
	int            c;

	src = (unsigned short *)pointers;
	width = bufwidth;
	dst = buffer;
	rowbase = buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if (word & 0x8000) {
			switch (word & 0xf000) {
				case 0xf000:
					color = word & 0xff;

					for (r = 0; r < 4; r++) {
						for (c = 0; c < 4; c++) {
							*dst++ = color;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 4;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xe000:
					index = (unsigned short)(word & 0x0fff);
					cb = codebook + index * 16;

					for (r = 0; r < 4; r++) {
						for (c = 0; c < 4; c++) {
							*dst++ = *cb++;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 4;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xc000:
					count = word & 0x0fff;
					src++;

					for (i = 0; i < count / 2; i++) {
						word = *src;
						color = (word & 0xff00) >> 8;

						for (r = 0; r < 4; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 4;
						dst += 4;
						color = word & 0xff;

						for (r = 0; r < 4; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 4;
						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xb000:
					color = word & 0xff;
					count = word & 0x0f00;
					count >>= 8;

					for (r = 0; r < 4; r++) {
						for (i = 0; i < count * 4; i++) {
							*dst++ = color;
						}

						dst -= count * 4;
						dst += width;
					}

					dst -= width * 4;
					dst += count * 4;
					buf += count;
					src++;
					break;

				case 0xa000:
					count = word & 0x0fff;
					src++;
					word = *src;

					if (word & 0x8000) {
						switch (word & 0xc000) {
							case 0xc000:
								index = (unsigned short)(word & 0x0fff);
								cb = codebook + index * 16;

								for (r = 0; r < 4; r++) {
									for (i = 0; i < count; i++) {
										for (c = 0; c < 4; c++) {
											*dst++ = *cb++;
										}

										cb -= 4;
									}

									dst -= count * 4;
									dst += width;
									cb += 4;
								}

								dst -= width * 4;
								dst += count * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								color = word & 0xff;

								for (r = 0; r < 4; r++) {
									for (i = 0; i < count * 4; i++) {
										*dst++ = color;
									}

									dst -= count * 4;
									dst += width;
								}

								dst -= width * 4;
								dst += count * 4;
								buf += count;
								src++;
								break;
						}
					} else {

						cb = codebook + word * 16;

						for (r = 0; r < 4; r++) {
							for (i = 0; i < count; i++) {
								for (c = 0; c < 4; c++) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							dst -= count * 4;
							dst += width;
							cb += 4;
						}

						dst -= width * 4;
						dst += count * 4;
						src++;
						buf += count;
					}
					break;
			}
		} else {

			cb = codebook + word * 16;

			for (r = 0; r < 4; r++) {
				for (c = 0; c < 4; c++) {
					*dst++ = *cb++;
				}

				dst -= 4;
				dst += width;
			}

			dst -= width * 4;
			dst += 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += width * 4;
			dst = rowbase;
		}
	}
}

void __cdecl UnVQ2_C0_4x4_TRANS_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long  count;
	unsigned long  buf;
	unsigned short word;
	unsigned long  total;
	unsigned char  color;
	unsigned long  i;
	int            c;
	unsigned long  width;
	unsigned short *src;
	unsigned char  *cb;
	unsigned char  *rowbase;
	int            r;
	unsigned char  *dst;

	#if(LOLG && !LOLGDX)
	if (UseAverageCodebook) {
		UnVQ2_C0_4x4_TRANS_HALF_AVERAGE(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
		return;
	}
	#endif

	src = (unsigned short *)pointers;
	width = bufwidth;
	dst = buffer;
	rowbase = buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if (word & 0x8000) {
			switch (word & 0xf000) {
				case 0xf000:
					color = word & 0xff;

					if ((int)color) {
						for (r = 0; r < 2; r++) {
							for (c = 0; c < 2; c++) {
								*dst++ = color;
							}

							dst -= 2;
							dst += width;
						}

						dst -= width * 2;
					}

					dst += 2;
					src++;
					buf++;
					break;

				case 0xe000:
					word &= 0x0fff;
					cb = codebook + word * 16;

					for (r = 0; r < 2; r++) {
						for (c = 0; c < 2; c++) {
							if ((int)*cb) {
								*dst = *cb;
							}

							dst++;
							cb += 2;
						}

						dst -= 2;
						dst += width;
					}

					dst -= width * 2;
					dst += 2;
					src++;
					buf++;
					break;

				case 0xc000:
					count = word & 0x0fff;
					src++;

					for (i = 0; i < count / 2; i++) {
						word = *src;
						color = (word & 0xff00) >> 8;

						if ((int)color) {
							for (r = 0; r < 2; r++) {
								for (c = 0; c < 2; c++) {
									*dst++ = color;
								}

								dst -= 2;
								dst += width;
							}

							dst -= width * 2;
						}

						dst += 2;
						color = word & 0xff;

						if ((int)color) {
							for (r = 0; r < 2; r++) {
								for (c = 0; c < 2; c++) {
									*dst++ = color;
								}

								dst -= 2;
								dst += width;
							}

							dst -= width * 2;
						}

						dst += 2;
						src++;
					}

					buf += count;
					break;

				case 0xb000:
					color = word & 0xff;
					count = word & 0x0f00;
					count >>= 8;

					if ((int)color) {
						for (r = 0; r < 2; r++) {
							for (i = 0; i < count * 2; i++) {
								*dst++ = color;
							}

							dst -= count * 2;
							dst += width;
						}

						dst -= width * 2;
					}

					dst += count * 2;
					buf += count;
					src++;
					break;

				case 0xa000:
					count = word & 0x0fff;
					src++;
					word = *src;

					if (word & 0x8000) {
						switch (word & 0xc000) {
							case 0xc000:
								word &= 0x0fff;
								cb = codebook + word * 16;

								for (r = 0; r < 2; r++) {
									for (i = 0; i < count; i++) {
										for (c = 0; c < 2; c++) {
											if ((int)*cb) {
												*dst = *cb;
											}

											dst++;
											cb += 2;
										}

										cb -= 4;
									}

									dst -= count * 2;
									dst += width;
									cb += 4;
								}

								dst -= width * 2;
								dst += count * 2;
								src++;
								buf += count;
								break;

							case 0x8000:
								color = word & 0xff;

								if ((int)color) {
									for (r = 0; r < 2; r++) {
										for (i = 0; i < count * 2; i++) {
											*dst++ = color;
										}

										dst -= count * 2;
										dst += width;
									}

									dst -= width * 2;
								}

								dst += count * 2;
								buf += count;
								src++;
								break;
						}
					} else {

						cb = codebook + word * 16;

						for (r = 0; r < 2; r++) {
							for (i = 0; i < count; i++) {
								for (c = 0; c < 2; c++) {
									*dst++ = *cb;
									cb += 2;
								}

								cb -= 4;
							}

							dst -= count * 2;
							dst += width;
							cb += 4;
						}

						dst -= width * 2;
						dst += count * 2;
						src++;
						buf += count;
					}
					break;
			}
		} else {

			cb = codebook + word * 16;

			for (r = 0; r < 2; r++) {
				for (c = 0; c < 2; c++) {
					*dst++ = *cb;
					cb += 2;
				}

				dst -= 2;
				dst += width;
			}

			dst -= width * 2;
			dst += 2;
			src++;
			buf++;
		}

		if (!(buf % blocksperrow)) {
			rowbase += width * 2;
			dst = rowbase;
		}
	}
}

void __cdecl UnVQ2_C0_4x2_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned long  total;
	unsigned short word;
	unsigned short *src;
	unsigned long  width;
	unsigned long  buf;
	unsigned long  count;
	unsigned char  color;
	unsigned long  i;
	int            r;
	unsigned char  *cb;
	int            c;

	width = bufwidth;
	src = (unsigned short *)pointers;
	dst = buffer;
	rowbase = buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if (word & 0x8000) {
			switch (word & 0xf000) {
				case 0xf000:
					color = word & 0xff;

					if ((int)color) {
						for (r = 0; r < 2; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 2;
					}

					dst += 4;
					src++;
					buf++;
					break;

				case 0xe000:
					cb = codebook + (unsigned short)(word & 0x0fff) * 8;

					for (r = 0; r < 2; r++) {
						for (c = 0; c < 4; c++) {
							if ((int)*cb) {
								*dst = *cb;
							}

							dst++;
							cb++;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 2;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xc000:
					count = word & 0x0fff;
					src++;

					for (i = 0; i < count / 2; i++) {
						word = *src;
						color = (word & 0xff00) >> 8;

						if ((int)color) {
							for (r = 0; r < 2; r++) {
								for (c = 0; c < 4; c++) {
									*dst++ = color;
								}

								dst -= 4;
								dst += width;
							}

							dst -= width * 2;
						}

						dst += 4;
						color = word & 0xff;

						if ((int)color) {
							for (r = 0; r < 2; r++) {
								for (c = 0; c < 4; c++) {
									*dst++ = color;
								}

								dst -= 4;
								dst += width;
							}

							dst -= width * 2;
						}

						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xb000:
					color = word & 0xff;
					count = word & 0x0f00;
					count >>= 8;

					if ((int)color) {
						for (r = 0; r < 2; r++) {
							for (i = 0; i < count * 4; i++) {
								*dst++ = color;
							}

							dst -= count * 4;
							dst += width;
						}

						dst -= width * 2;
					}

					dst += count * 4;
					src++;
					buf += count;
					break;

				case 0xa000:
					count = word & 0x0fff;
					src++;
					word = *src;

					if (word & 0x8000) {
						switch (word & 0xc000) {
							case 0xc000:
								word &= 0x0fff;
								cb = codebook + word * 8;

								for (r = 0; r < 2; r++) {
									for (i = 0; i < count; i++) {
										for (c = 0; c < 4; c++) {
											if ((int)*cb) {
												*dst = *cb;
											}

											dst++;
											cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst -= count * 4;
									dst += width;
								}

								dst -= width * 2;
								dst += count * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								color = word & 0xff;

								if ((int)color) {
									for (r = 0; r < 2; r++) {
										for (i = 0; i < count * 4; i++) {
											*dst++ = color;
										}

										dst -= count * 4;
										dst += width;
									}

									dst -= width * 2;
								}

								dst += count * 4;
								src++;
								buf += count;
								break;
						}
					} else {

						cb = codebook + word * 8;

						for (r = 0; r < 2; r++) {
							for (i = 0; i < count; i++) {
								for (c = 0; c < 4; c++) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst -= count * 4;
							dst += width;
						}

						dst -= width * 2;
						dst += count * 4;
						src++;
						buf += count;
					}
					break;
			}
		} else {

			cb = codebook + word * 8;

			for (r = 0; r < 2; r++) {
				for (c = 0; c < 4; c++) {
					*dst++ = *cb++;
				}

				dst -= 4;
				dst += width;
			}

			dst -= width * 2;
			dst += 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += width * 2;
			dst = rowbase;
		}
	}
}

void __cdecl UnVQ2_C0_4x2_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned short *src;
	unsigned short word;
	unsigned long  buf;
	unsigned long  total;
	unsigned long  width;
	unsigned char  *cb;
	unsigned char  color;
	int            c;
	int            r;
	unsigned long  i;
	unsigned long  count;

	width = bufwidth;
	src = (unsigned short *)pointers;
	dst = buffer;
	rowbase = buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if (word & 0x8000) {
			switch (word & 0xf000) {
				case 0xf000:
					color = word & 0xff;

					for (r = 0; r < 2; r++) {
						for (c = 0; c < 4; c++) {
							*dst++ = color;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 2;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xe000:
					word &= 0x0fff;
					cb = codebook + word * 8;

					for (r = 0; r < 2; r++) {
						for (c = 0; c < 4; c++) {
							*dst++ = *cb++;
						}

						dst -= 4;
						dst += width;
					}

					dst -= width * 2;
					dst += 4;
					src++;
					buf++;
					break;

				case 0xc000:
					count = word & 0x0fff;
					src++;

					for (i = 0; i < count / 2; i++) {
						word = *src;
						color = (word & 0xff00) >> 8;

						for (r = 0; r < 2; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 2;
						dst += 4;
						color = word & 0xff;

						for (r = 0; r < 2; r++) {
							for (c = 0; c < 4; c++) {
								*dst++ = color;
							}

							dst -= 4;
							dst += width;
						}

						dst -= width * 2;
						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xb000:
					color = word & 0xff;
					count = word & 0x0f00;
					count >>= 8;

					for (r = 0; r < 2; r++) {
						for (i = 0; i < count * 4; i++) {
							*dst++ = color;
						}

						dst -= count * 4;
						dst += width;
					}

					dst -= width * 2;
					dst += count * 4;
					buf += count;
					src++;
					break;

				case 0xa000:
					count = word & 0x0fff;
					src++;
					word = *src;

					if (word & 0x8000) {
						switch (word & 0xc000) {
							case 0xc000:
								word &= 0x0fff;
								cb = codebook + word * 8;

								for (r = 0; r < 2; r++) {
									for (i = 0; i < count; i++) {
										for (c = 0; c < 4; c++) {
											*dst++ = *cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst -= count * 4;
									dst += width;
								}

								dst -= width * 2;
								dst += count * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								color = word & 0xff;

								for (r = 0; r < 2; r++) {
									for (i = 0; i < count * 4; i++) {
										*dst++ = color;
									}

									dst -= count * 4;
									dst += width;
								}

								dst -= width * 2;
								dst += count * 4;
								buf += count;
								src++;
								break;
						}
					} else {

						cb = codebook + word * 8;

						for (r = 0; r < 2; r++) {
							for (i = 0; i < count; i++) {
								for (c = 0; c < 4; c++) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst -= count * 4;
							dst += width;
						}

						dst -= width * 2;
						dst += count * 4;
						src++;
						buf += count;
					}
					break;
			}
		} else {

			cb = codebook + word * 8;

			for (r = 0; r < 2; r++) {
				for (c = 0; c < 4; c++) {
					*dst++ = *cb++;
				}

				dst -= 4;
				dst += width;
			}

			dst -= width * 2;
			dst += 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += width * 2;
			dst = rowbase;
		}
	}
}

#if(LOLG)
void __cdecl UnVQ2_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long  c;
	unsigned long  i;
	unsigned long  r;
	unsigned long  command;
	unsigned short *repeatpixeldst;
	unsigned char  *end;
	unsigned short *cb;
	unsigned short *dstpixels;
	unsigned short *src;
	unsigned short pixel;
	unsigned long  codebookindex;
	unsigned char  *rowbase;
	unsigned char  *rowend;
	unsigned long  blockrowstride;
	unsigned char  *dst;
	unsigned long  count;
	unsigned long  *dstpairs;
	unsigned long  pixelpair;

	bufwidth *= 2;
	end = buffer + numrows * 4 * bufwidth;
	rowbase = buffer;
	rowend = buffer + blocksperrow * 8;
	dst = buffer;
	blockrowstride = bufwidth * 4;
	src = (unsigned short *)pointers;

	while (dst < end) {
		command = *src & 0xf000;
		count = *src++ & ~0xf000;

		switch (command) {
			case 0x0000:
				pixelpair = *src << 16;
				pixelpair |= *src;
				src++;
				dstpairs = (unsigned long *)(dst);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2 + bufwidth);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

			case 0x1000:
				dst += count * 8;
				break;

			case 0x2000:
				codebookindex = *src;
				cb = (unsigned short *)(codebook + codebookindex * 32);
				src++;

				for (r = 0; r < 4; r++) {
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x3000:
				codebookindex = *src;
				cb = (unsigned short *)(codebook + codebookindex * 32);
				src++;

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if ((pixel & 0x8000) == 0) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x5000:
				for (i = 0; i < count; i++) {
					pixelpair = *src << 16;
					pixelpair |= *src;
					src++;
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						dstpairs[0] = pixelpair;
						dstpairs[1] = pixelpair;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}
				break;

			case 0x6000:
				for (i = 0; i < count; i++) {
					codebookindex = *src;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					src++;
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[0] = pixelpair;
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[1] = pixelpair;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}
				break;

			case 0x7000:
				for (i = 0; i < count; i++) {
					codebookindex = *src;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					src++;
					dstpixels = (unsigned short *)dst;

					for (r = 0; r < 4; r++) {
						repeatpixeldst = dstpixels;

						for (c = 0; c < 4; c++) {
							pixel = *cb;

							if ((pixel & 0x8000) == 0) {
								*repeatpixeldst = pixel;
							}

							repeatpixeldst++;
							cb++;
						}

						dstpixels += bufwidth / 2;
					}

					dst += 8;
				}
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#else
void __cdecl UnVQ2_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long  blockrowstride;
	unsigned char  *rowend;
	unsigned short pixel;
	unsigned char  *dst;
	unsigned long  r;
	unsigned char  *rowbase;
	unsigned long  c;
	unsigned char  *end;
	unsigned long  i;
	unsigned long  *dstpairs;
	unsigned long  command;
	unsigned short *src;
	unsigned short *repeatpixeldst;
	unsigned short *dstpixels;
	unsigned short *cb;
	unsigned long  codebookindex;
	unsigned long  count;
	unsigned long  pixelpair;

	bufwidth *= 2;
	rowend = buffer + blocksperrow * 8;
	rowbase = buffer;
	src = (unsigned short *)pointers;
	end = buffer + numrows * 4 * bufwidth;
	blockrowstride = bufwidth * 4;
	dst = buffer;

	while (dst < end) {
		count = *src;
		count &= ~0xf000;
		command = *src & 0xf000;
		src++;

		switch (command) {
			case 0x0000:
				pixelpair = src[0];
				pixelpair <<= 16;
				pixelpair |= src[0];
				src++;
				dstpairs = (unsigned long *)(dst);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dstpairs = (unsigned long *)(dst + bufwidth * 2 + bufwidth);

				for (i = 0; i < count * 2; i++) {
					*dstpairs++ = pixelpair;
				}

				dst += count * 8;
				break;

			case 0x1000:
				dst += count * 8;
				break;

			case 0x2000:
				codebookindex = *src++;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x3000:
				codebookindex = *src;
				cb = (unsigned short *)(codebook + codebookindex * 32);
				src++;

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if ((pixel & 0x8000) == 0) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x5000:
				for (i = 0; i < count; i++) {
					pixelpair = src[0];
					pixelpair <<= 16;
					pixelpair |= src[0];
					src++;
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						dstpairs[0] = pixelpair;
						dstpairs[1] = pixelpair;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}
				break;

			case 0x6000:
				for (i = 0; i < count; i++) {
					codebookindex = *src;
					src++;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[0] = pixelpair;
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[1] = pixelpair;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}
				break;

			case 0x7000:
				for (i = 0; i < count; i++) {
					codebookindex = *src++;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					dstpixels = (unsigned short *)dst;

					for (r = 0; r < 4; r++) {
						repeatpixeldst = dstpixels;

						for (c = 0; c < 4; c++) {
							pixel = *cb;

							if ((pixel & 0x8000) == 0) {
								*repeatpixeldst = pixel;
							}

							repeatpixeldst++;
							cb++;
						}

						dstpixels += bufwidth / 2;
					}

					dst += 8;
				}
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#endif

#if(LOLG)
void __cdecl UnVQ1_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned char  *end;
	unsigned long  c;
	unsigned short *dstpixels;
	unsigned short cbindex;
	unsigned short *src;
	unsigned long  command;
	unsigned short pixel;
	unsigned char  *rowbase;
	unsigned long  blockrowstride;
	unsigned char  *dst;
	unsigned long  *dstpairs;
	unsigned short *codebookpixels;
	unsigned long  pixelpair;
	unsigned short *cb;
	unsigned char  *rowend;
	unsigned long  r;

	bufwidth *= 2;
	end = buffer + numrows * 4 * bufwidth;
	rowbase = buffer;
	src = (unsigned short *)pointers;
	rowend = buffer + blocksperrow * 8;
	dst = buffer;
	blockrowstride = bufwidth * 4;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;

		switch (command) {
			case 0x0000:
				cb = (unsigned short *)(codebook + cbindex * 32);

				for (r = 0; r < 4; r++) {
					dstpairs = (unsigned long *)dst;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					*dstpairs++ = pixelpair;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					*dstpairs = pixelpair;
					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x2000:
				codebookpixels = (unsigned short *)(codebook + cbindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *codebookpixels;

						if ((pixel & 0x8000) == 0) {
							*dstpixels = pixel;
						}

						dstpixels++;
						codebookpixels += 1;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x4000:
				dst += 8;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#else
void __cdecl UnVQ1_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long  command;
	unsigned short *cb;
	unsigned long  c;
	unsigned short *dstpixels;
	unsigned short cbindex;
	unsigned char  *rowbase;
	unsigned char  *end;
	unsigned short pixel;
	unsigned short *src;
	unsigned long  blockrowstride;
	unsigned long  *dstpairs;
	unsigned long  pixelpair;
	unsigned char  *rowend;
	unsigned char  *dst;
	unsigned short *codebookpixels;
	unsigned long  r;

	bufwidth *= 2;
	src = (unsigned short *)pointers;
	rowbase = buffer;
	rowend = buffer + blocksperrow * 8;
	end = buffer + numrows * 4 * bufwidth;
	dst = buffer;
	blockrowstride = bufwidth * 4;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;

		switch (command) {
			case 0x0000:
				cb = (unsigned short *)(codebook + cbindex * 32);

				for (r = 0; r < 4; r++) {
					dstpairs = (unsigned long *)dst;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					*dstpairs++ = pixelpair;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					*dstpairs = pixelpair;
					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x2000:
				codebookpixels = (unsigned short *)(codebook + cbindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *codebookpixels;

						if (pixel != 0x8000) {
							*dstpixels = pixel;
						}

						dstpixels++;
						codebookpixels += 1;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x4000:
				dst += 8;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#endif

#if(LOLG)
void __cdecl UnVQ2_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned long  blockrowstride;
	unsigned long  i;
	unsigned short pixel;
	unsigned short *src;
	unsigned char  *bytesrc;
	unsigned long  count;
	unsigned char  *rowend;
	unsigned short *cb;
	unsigned long  r;
	unsigned long  pixelpair;
	unsigned long  codebookindex;
	unsigned short *dstpixels;
	unsigned long  c;
	unsigned char  *dst;
	unsigned short *repeatpixeldst;
	unsigned char  *rowbase;
	unsigned long  *dstpairs;
	unsigned char  *end;
	unsigned short cbindex;
	unsigned long  command;

	bufwidth *= 2;
	end = buffer + numrows * 4 * bufwidth;
	rowbase = buffer;
	rowend = buffer + blocksperrow * 8;
	blockrowstride = bufwidth * 4;
	src = (unsigned short *)pointers;
	dst = buffer;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;
		count = 0;

		switch (command) {
			case 0x0000:
				count = cbindex & 0xff;
				dst += count * 8;
				break;

			case 0x6000:
				codebookindex = cbindex;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)dst;
					*dstpairs = pixelpair;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);
					*dstpairs = pixelpair;
					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x8000:
				codebookindex = cbindex;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if ((pixel & 0x8000) == 0) {
							*dstpixels = pixel;
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x2000:
				count = cbindex & 0x1f00;
				count >>= 7;
				count += 2;
				codebookindex = cbindex & 0xff;

			case 0xa000:
				if (count == 0) {
					codebookindex = cbindex;
					bytesrc = (unsigned char *)src;
					count = *bytesrc;
					bytesrc++;
					src = (unsigned short *)bytesrc;
				}

				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0xc000:
				codebookindex = cbindex;
				bytesrc = (unsigned char *)src;
				count = *bytesrc;
				bytesrc++;
				src = (unsigned short *)bytesrc;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if ((pixel & 0x8000) == 0) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x4000:
				count = cbindex & 0x1f00;
				count >>= 7;
				count += 2;
				bytesrc = (unsigned char *)src - 2;
				codebookindex = *bytesrc++;
				bytesrc++;
				cb = (unsigned short *)(codebook + codebookindex * 32);
				dstpairs = (unsigned long *)dst;

				for (r = 0; r < 4; r++) {
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs[0] = pixelpair;
					pixelpair = cb[1];
					pixelpair <<= 16;
					pixelpair |= cb[0];
					cb += 2;
					dstpairs[1] = pixelpair;
					dstpairs += bufwidth / 4;
				}

				dst += 8;
				bytesrc = (unsigned char *)src;

				for (i = 0; i < count; i++) {
					codebookindex = *bytesrc;
					bytesrc++;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[0] = pixelpair;
						pixelpair = cb[1];
						pixelpair <<= 16;
						pixelpair |= cb[0];
						cb += 2;
						dstpairs[1] = pixelpair;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}

				src = (unsigned short *)bytesrc;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#else
void __cdecl UnVQ2_C4_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short cbindex;
	unsigned short *dstpixels;
	unsigned char  *bytesrc;
	unsigned char  *dst;
	unsigned short *src;
	unsigned long  r;
	unsigned char  *end;
	unsigned short *repeatpixeldst;
	unsigned char  *rowend;
	unsigned long  codebookindex;
	unsigned short *cb;
	unsigned long  command;
	unsigned long  blockrowstride;
	unsigned char  *rowbase;
	unsigned long  pixelpair;
	unsigned long  c;
	unsigned long  i;
	unsigned short pixel;
	unsigned long  *dstpairs;
	unsigned long  count;

	bufwidth *= 2;
	rowend = buffer + blocksperrow * 8;
	src = (unsigned short *)pointers;
	blockrowstride = bufwidth * 4;
	end = buffer + numrows * 4 * bufwidth;
	rowbase = buffer;
	dst = buffer;

	while (dst < end) {
		command = *src & 0xe000;
		cbindex = *src & 0x1fff;
		src++;
		count = 0;

		switch (command) {
			case 0x0000:
				dst += (cbindex & 0xff) << 3;
				break;

			case 0x2000:
				count = 2 * (((unsigned long)(cbindex & 0x1f00) >> 8) + 1);
				codebookindex = cbindex & 0xff;

			case 0xa000:
				if (!count) {
					codebookindex = cbindex;
					count = *(unsigned char *)src;
					src = (unsigned short *)((unsigned char *)src + 1);
				}

				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs = (unsigned long *)dst;

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					pixelpair = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs = (unsigned long *)(dst + 4);

					for (i = 0; i < count; i++) {
						*dstpairs = pixelpair;
						dstpairs += 2;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;

			case 0x4000:
				count = 2 * (((unsigned long)(cbindex & 0x1f00) >> 8) + 1);
				codebookindex = *(unsigned char *)(src - 1);
				cb = (unsigned short *)(codebook + codebookindex * 32);
				dstpairs = (unsigned long *)dst;

				for (r = 0; r < 4; r++) {
					dstpairs[0] = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs[1] = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dstpairs += bufwidth / 4;
				}

				dst += 8;
				bytesrc = (unsigned char *)src;

				for (i = 0; i < count; i++) {
					codebookindex = *bytesrc++;
					cb = (unsigned short *)(codebook + codebookindex * 32);
					dstpairs = (unsigned long *)dst;

					for (r = 0; r < 4; r++) {
						dstpairs[0] = cb[0] | ((unsigned long)cb[1] << 16);
						cb += 2;
						dstpairs[1] = cb[0] | ((unsigned long)cb[1] << 16);
						cb += 2;
						dstpairs += bufwidth / 4;
					}

					dst += 8;
				}

				src = (unsigned short *)bytesrc;
				break;

			case 0x6000:
				codebookindex = cbindex;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					*(unsigned long *)dst = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					*(unsigned long *)(dst + 4) = cb[0] | ((unsigned long)cb[1] << 16);
					cb += 2;
					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0x8000:
				codebookindex = cbindex;
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if (pixel != 0x8000) {
							*dstpixels = pixel;
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += 8;
				break;

			case 0xc000:
				codebookindex = cbindex;
				count = *(unsigned char *)src;
				src = (unsigned short *)((unsigned char *)src + 1);
				cb = (unsigned short *)(codebook + codebookindex * 32);

				for (r = 0; r < 4; r++) {
					dstpixels = (unsigned short *)dst;

					for (c = 0; c < 4; c++) {
						pixel = *cb;

						if (pixel != 0x8000) {
							repeatpixeldst = dstpixels;

							for (i = 0; i < count; i++) {
								*repeatpixeldst = pixel;
								repeatpixeldst += 4;
							}
						}

						dstpixels++;
						cb++;
					}

					dst += bufwidth;
				}

				dst -= blockrowstride;
				dst += count * 8;
				break;
		}

		if (dst == rowend) {
			rowbase += blockrowstride;
			dst = rowbase;
			rowend = rowbase + blocksperrow * 8;
		}
	}
}
#endif
