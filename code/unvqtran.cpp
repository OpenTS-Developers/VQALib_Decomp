/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <string.h>

// D2K: 0x004AD450
// TS: 0x006B0B60
// RA2: 0x0077D940
// YR: 0x007C4730
void __cdecl UnVQ2_C0_4x4_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short *src;
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned char  *cb;
	unsigned long  total;
	unsigned long  buf;
	unsigned short word;
	unsigned long  count;
	unsigned long  n;
	unsigned long  i;
	int            r;
	unsigned long  k;
	unsigned char  hi;

	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	dst = (unsigned char *)buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if ((word & 0x8000) != 0) {
			switch (word & 0xf000) {
				case 0xA000:
					count = word & 0xfff;
					word = *++src;

					if ((word & 0x8000) != 0) {
						switch (word & 0xc000) {
							case 0xC000:
								cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

								for (r = 4; r != 0; r--) {
									for (i = count; i > 0; i--) {
										for (k = 4; k != 0; k--) {
											if (*cb != 0) {
												*dst = *cb;
											}

											dst++;
											cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst += bufwidth - count * 4;
								}

								dst += (count - bufwidth) * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								if ((unsigned char)word != 0) {
									for (r = 4; r != 0; r--) {
										for (k = 0; k < count * 4; k++) {
											*dst++ = (unsigned char)word;
										}

										dst += bufwidth - count * 4;
									}

									dst -= bufwidth * 4;
								}

								dst += count * 4;
								buf += count;
								src++;
								break;
						}
					} else {
						cb = (unsigned char *)(word * 16 + codebook);

						for (r = 4; r != 0; r--) {
							for (i = count; i > 0; i--) {
								for (k = 4; k != 0; k--) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst += bufwidth - count * 4;
						}

						dst += (count - bufwidth) * 4;
						src++;
						buf += count;
					}
					break;

				case 0xB000:
					count = (word >> 8) & 0xf;

					if ((unsigned char)word != 0) {
						n = count * 4;

						for (r = 4; r != 0; r--) {
							for (k = 0; k < n; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - n;
						}

						dst -= bufwidth * 4;
					}

					dst += count * 4;
					buf += count;
					src++;
					break;

				case 0xC000:
					count = word & 0xfff;
					src++;

					for (i = count >> 1; i != 0; i--) {
						word = *src;
						hi = word >> 8;

						if (hi != 0) {
							for (r = 4; r != 0; r--) {
								for (k = 0; k < 4; k++) {
									*dst++ = hi;
								}

								dst += bufwidth - 4;
							}

							dst -= bufwidth * 4;
						}

						dst += 4;

						if ((unsigned char)word != 0) {
							for (r = 4; r != 0; r--) {
								for (k = 0; k < 4; k++) {
									*dst++ = (unsigned char)word;
								}

								dst += bufwidth - 4;
							}

							dst -= bufwidth * 4;
						}

						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xE000:
					cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

					for (r = 4; r != 0; r--) {
						for (k = 4; k != 0; k--) {
							if (*cb != 0) {
								*dst = *cb;
							}

							dst++;
							cb++;
						}

						dst += bufwidth - 4;
					}

					dst += 4 - bufwidth * 4;
					src++;
					buf++;
					break;

				case 0xF000:
					if ((unsigned char)word != 0) {
						for (r = 4; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - 4;
						}

						dst -= bufwidth * 4;
					}

					dst += 4;
					src++;
					buf++;
					break;
			}
		} else {
			cb = (unsigned char *)(word * 16 + codebook);

			for (r = 4; r != 0; r--) {
				for (k = 4; k != 0; k--) {
					*dst++ = *cb++;
				}

				dst += bufwidth - 4;
			}

			dst += 4 - bufwidth * 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += bufwidth * 4;
			dst = rowbase;
		}
	}
}

// D2K: 0x004AD8A0
// TS: 0x006B0FB0
// RA2: 0x0077DD90
// YR: 0x007C4B80
void __cdecl UnVQ2_C0_4x4_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short *src;
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned char  *cb;
	unsigned long  total;
	unsigned long  buf;
	unsigned short word;
	unsigned long  count;
	unsigned long  n;
	unsigned long  i;
	int            r;
	unsigned long  k;
	unsigned char  hi;

	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	dst = (unsigned char *)buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if ((word & 0x8000) != 0) {
			switch (word & 0xf000) {
				case 0xA000:
					count = word & 0xfff;
					word = *++src;

					if ((word & 0x8000) != 0) {
						switch (word & 0xc000) {
							case 0xC000:
								cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

								for (r = 4; r != 0; r--) {
									for (i = count; i > 0; i--) {
										for (k = 4; k != 0; k--) {
											*dst++ = *cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst += bufwidth - count * 4;
								}

								dst += (count - bufwidth) * 4;
								src++;
								buf += count;
								break;

							case 0x8000:
								for (r = 4; r != 0; r--) {
									for (k = 0; k < count * 4; k++) {
										*dst++ = (unsigned char)word;
									}

									dst += bufwidth - count * 4;
								}

								dst += (count - bufwidth) * 4;
								buf += count;
								src++;
								break;
						}
					} else {
						cb = (unsigned char *)(word * 16 + codebook);

						for (r = 4; r != 0; r--) {
							for (i = count; i > 0; i--) {
								for (k = 4; k != 0; k--) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst += bufwidth - count * 4;
						}

						dst += (count - bufwidth) * 4;
						src++;
						buf += count;
					}
					break;

				case 0xB000:
					count = (word >> 8) & 0xf;
					n = count * 4;

					for (r = 4; r != 0; r--) {
						for (k = 0; k < n; k++) {
							*dst++ = (unsigned char)word;
						}

						dst += bufwidth - n;
					}

					dst += (count - bufwidth) * 4;
					buf += count;
					src++;
					break;

				case 0xC000:
					count = word & 0xfff;
					src++;

					for (i = count >> 1; i != 0; i--) {
						word = *src;
						hi = word >> 8;

						for (r = 4; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = hi;
							}

							dst += bufwidth - 4;
						}

						dst += 4 - bufwidth * 4;

						for (r = 4; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - 4;
						}

						dst += 4 - bufwidth * 4;
						src++;
					}

					buf += count;
					break;

				case 0xE000:
					cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

					for (r = 4; r != 0; r--) {
						for (k = 4; k != 0; k--) {
							*dst++ = *cb++;
						}

						dst += bufwidth - 4;
					}

					dst += 4 - bufwidth * 4;
					src++;
					buf++;
					break;

				case 0xF000:
					for (r = 4; r != 0; r--) {
						for (k = 0; k < 4; k++) {
							*dst++ = (unsigned char)word;
						}

						dst += bufwidth - 4;
					}

					dst += 4 - bufwidth * 4;
					src++;
					buf++;
					break;
			}
		} else {
			cb = (unsigned char *)(word * 16 + codebook);

			for (r = 4; r != 0; r--) {
				for (k = 4; k != 0; k--) {
					*dst++ = *cb++;
				}

				dst += bufwidth - 4;
			}

			dst += 4 - bufwidth * 4;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += bufwidth * 4;
			dst = rowbase;
		}
	}
}

// D2K: 0x004ADCB0
// TS: 0x006B13C0
// RA2: 0x0077E1A0
// YR: 0x007C4F90
void __cdecl UnVQ2_C0_4x4_TRANS_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short *src;
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned char  *cb;
	unsigned long  total;
	unsigned long  buf;
	unsigned short word;
	unsigned long  count;
	unsigned long  n;
	unsigned long  i;
	int            r;
	unsigned long  k;
	unsigned char  hi;

	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	dst = (unsigned char *)buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if ((word & 0x8000) != 0) {
			switch (word & 0xf000) {
				case 0xA000:
					count = word & 0xfff;
					word = *++src;

					if ((word & 0x8000) != 0) {
						switch (word & 0xc000) {
							case 0xC000:
								cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

								for (r = 2; r != 0; r--) {
									for (i = count; i > 0; i--) {
										for (k = 2; k != 0; k--) {
											if (*cb != 0) {
												*dst = *cb;
											}

											dst++;
											cb += 2;
										}

										cb -= 4;
									}

									cb += 4;
									dst += bufwidth - count * 2;
								}

								dst += (count - bufwidth) * 2;
								src++;
								buf += count;
								break;

							case 0x8000:
								if ((unsigned char)word != 0) {
									for (r = 2; r != 0; r--) {
										for (k = 0; k < count * 2; k++) {
											*dst++ = (unsigned char)word;
										}

										dst += bufwidth - count * 2;
									}

									dst -= bufwidth * 2;
								}

								dst += count * 2;
								buf += count;
								src++;
								break;
						}
					} else {
						cb = (unsigned char *)(word * 16 + codebook);

						for (r = 2; r != 0; r--) {
							for (i = count; i > 0; i--) {
								for (k = 2; k != 0; k--) {
									*dst++ = *cb;
									cb += 2;
								}

								cb -= 4;
							}

							cb += 4;
							dst += bufwidth - count * 2;
						}

						dst += (count - bufwidth) * 2;
						src++;
						buf += count;
					}
					break;

				case 0xB000:
					count = (word >> 8) & 0xf;

					if ((unsigned char)word != 0) {
						n = count * 2;

						for (r = 2; r != 0; r--) {
							for (k = 0; k < n; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - n;
						}

						dst -= bufwidth * 2;
					}

					dst += count * 2;
					buf += count;
					src++;
					break;

				case 0xC000:
					count = word & 0xfff;
					src++;

					for (i = count >> 1; i != 0; i--) {
						word = *src;
						hi = word >> 8;

						if (hi != 0) {
							for (r = 2; r != 0; r--) {
								for (k = 0; k < 2; k++) {
									*dst++ = hi;
								}

								dst += bufwidth - 2;
							}

							dst -= bufwidth * 2;
						}

						dst += 2;

						if ((unsigned char)word != 0) {
							for (r = 2; r != 0; r--) {
								for (k = 0; k < 2; k++) {
									*dst++ = (unsigned char)word;
								}

								dst += bufwidth - 2;
							}

							dst -= bufwidth * 2;
						}

						dst += 2;
						src++;
					}

					buf += count;
					break;

				case 0xE000:
					cb = (unsigned char *)((word & 0xfff) * 16 + codebook);

					for (r = 2; r != 0; r--) {
						for (k = 2; k != 0; k--) {
							if (*cb != 0) {
								*dst = *cb;
							}

							dst++;
							cb += 2;
						}

						dst += bufwidth - 2;
					}

					dst += 2 - bufwidth * 2;
					src++;
					buf++;
					break;

				case 0xF000:
					if ((unsigned char)word != 0) {
						for (r = 2; r != 0; r--) {
							for (k = 0; k < 2; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - 2;
						}

						dst -= bufwidth * 2;
					}

					dst += 2;
					src++;
					buf++;
					break;
			}
		} else {
			cb = (unsigned char *)(word * 16 + codebook);

			for (r = 2; r != 0; r--) {
				for (k = 2; k != 0; k--) {
					*dst++ = *cb;
					cb += 2;
				}

				dst += bufwidth - 2;
			}

			dst += 2 - bufwidth * 2;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += bufwidth * 2;
			dst = rowbase;
		}
	}
}

// D2K: 0x004AE0C0
// TS: 0x006B17D0
// RA2: 0x0077E5B0
// YR: 0x007C53A0
void __cdecl UnVQ2_C0_4x2_TRANS(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short *src;
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned char  *cb;
	unsigned long  total;
	unsigned long  buf;
	unsigned short word;
	unsigned long  count;
	unsigned long  n;
	unsigned long  i;
	int            r;
	unsigned long  k;
	unsigned char  hi;

	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	dst = (unsigned char *)buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if ((word & 0x8000) != 0) {
			switch (word & 0xf000) {
				case 0xA000:
					count = word & 0xfff;
					word = *++src;

					if ((word & 0x8000) != 0) {
						switch (word & 0xc000) {
							case 0xC000:
								cb = (unsigned char *)(codebook + (word & 0xfff) * 8);

								for (r = 2; r != 0; r--) {
									for (i = count; i > 0; i--) {
										for (k = 4; k != 0; k--) {
											if (*cb != 0) {
												*dst = *cb;
											}

											dst++;
											cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst += bufwidth - count * 4;
								}

								dst += (count * 2 - bufwidth) * 2;
								src++;
								buf += count;
								break;

							case 0x8000:
								if ((unsigned char)word != 0) {
									for (r = 2; r != 0; r--) {
										for (k = 0; k < count * 4; k++) {
											*dst++ = (unsigned char)word;
										}

										dst += bufwidth - count * 4;
									}

									dst -= bufwidth * 2;
								}

								dst += count * 4;
								buf += count;
								src++;
								break;
						}
					} else {
						cb = (unsigned char *)(codebook + word * 8);

						for (r = 2; r != 0; r--) {
							for (i = count; i > 0; i--) {
								for (k = 4; k != 0; k--) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst += bufwidth - count * 4;
						}

						dst += (count * 2 - bufwidth) * 2;
						src++;
						buf += count;
					}
					break;

				case 0xB000:
					count = (word >> 8) & 0xf;

					if ((unsigned char)word != 0) {
						n = count * 4;

						for (r = 2; r != 0; r--) {
							for (k = 0; k < n; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - n;
						}

						dst -= bufwidth * 2;
					}

					dst += count * 4;
					buf += count;
					src++;
					break;

				case 0xC000:
					count = word & 0xfff;
					src++;

					for (i = count >> 1; i != 0; i--) {
						word = *src;
						hi = word >> 8;

						if (hi != 0) {
							for (r = 2; r != 0; r--) {
								for (k = 0; k < 4; k++) {
									*dst++ = hi;
								}

								dst += bufwidth - 4;
							}

							dst -= bufwidth * 2;
						}

						dst += 4;

						if ((unsigned char)word != 0) {
							for (r = 2; r != 0; r--) {
								for (k = 0; k < 4; k++) {
									*dst++ = (unsigned char)word;
								}

								dst += bufwidth - 4;
							}

							dst -= bufwidth * 2;
						}

						dst += 4;
						src++;
					}

					buf += count;
					break;

				case 0xE000:
					cb = (unsigned char *)(codebook + (word & 0xfff) * 8);

					for (r = 2; r != 0; r--) {
						for (k = 4; k != 0; k--) {
							if (*cb != 0) {
								*dst = *cb;
							}

							dst++;
							cb++;
						}

						dst += bufwidth - 4;
					}

					dst += (2 - bufwidth) * 2;
					src++;
					buf++;
					break;

				case 0xF000:
					if ((unsigned char)word != 0) {
						for (r = 2; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - 4;
						}

						dst -= bufwidth * 2;
					}

					dst += 4;
					src++;
					buf++;
					break;
			}
		} else {
			cb = (unsigned char *)(codebook + word * 8);

			for (r = 2; r != 0; r--) {
				for (k = 4; k != 0; k--) {
					*dst++ = *cb++;
				}

				dst += bufwidth - 4;
			}

			dst += (2 - bufwidth) * 2;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += bufwidth * 2;
			dst = rowbase;
		}
	}
}

// D2K: 0x004AE4F0
// TS: 0x006B1C00
// RA2: 0x0077E9E0
// YR: 0x007C57D0
void __cdecl UnVQ2_C0_4x2_KEY(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	unsigned short *src;
	unsigned char  *dst;
	unsigned char  *rowbase;
	unsigned char  *cb;
	unsigned long  total;
	unsigned long  buf;
	unsigned short word;
	unsigned long  count;
	unsigned long  n;
	unsigned long  i;
	int            r;
	unsigned long  k;
	unsigned char  hi;

	src = (unsigned short *)pointers;
	rowbase = (unsigned char *)buffer;
	dst = (unsigned char *)buffer;
	buf = 0;
	total = blocksperrow * numrows;

	while (buf < total) {
		word = *src;

		if ((word & 0x8000) != 0) {
			switch (word & 0xf000) {
				case 0xA000:
					count = word & 0xfff;
					word = *++src;

					if ((word & 0x8000) != 0) {
						switch (word & 0xc000) {
							case 0xC000:
								cb = (unsigned char *)(codebook + (word & 0xfff) * 8);

								for (r = 2; r != 0; r--) {
									for (i = count; i > 0; i--) {
										for (k = 4; k != 0; k--) {
											*dst++ = *cb++;
										}

										cb -= 4;
									}

									cb += 4;
									dst += bufwidth - count * 4;
								}

								dst += (count * 2 - bufwidth) * 2;
								src++;
								buf += count;
								break;

							case 0x8000:
								for (r = 2; r != 0; r--) {
									for (k = 0; k < count * 4; k++) {
										*dst++ = (unsigned char)word;
									}

									dst += bufwidth - count * 4;
								}

								dst += (count * 2 - bufwidth) * 2;
								buf += count;
								src++;
								break;
						}
					} else {
						cb = (unsigned char *)(codebook + word * 8);

						for (r = 2; r != 0; r--) {
							for (i = count; i > 0; i--) {
								for (k = 4; k != 0; k--) {
									*dst++ = *cb++;
								}

								cb -= 4;
							}

							cb += 4;
							dst += bufwidth - count * 4;
						}

						dst += (count * 2 - bufwidth) * 2;
						src++;
						buf += count;
					}
					break;

				case 0xB000:
					count = (word >> 8) & 0xf;
					n = count * 4;

					for (r = 2; r != 0; r--) {
						for (k = 0; k < n; k++) {
							*dst++ = (unsigned char)word;
						}

						dst += bufwidth - n;
					}

					dst += (count * 2 - bufwidth) * 2;
					buf += count;
					src++;
					break;

				case 0xC000:
					count = word & 0xfff;
					src++;

					for (i = count >> 1; i != 0; i--) {
						word = *src;
						hi = word >> 8;

						for (r = 2; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = hi;
							}

							dst += bufwidth - 4;
						}

						dst += (2 - bufwidth) * 2;

						for (r = 2; r != 0; r--) {
							for (k = 0; k < 4; k++) {
								*dst++ = (unsigned char)word;
							}

							dst += bufwidth - 4;
						}

						dst += (2 - bufwidth) * 2;
						src++;
					}

					buf += count;
					break;

				case 0xE000:
					cb = (unsigned char *)(codebook + (word & 0xfff) * 8);

					for (r = 2; r != 0; r--) {
						for (k = 4; k != 0; k--) {
							*dst++ = *cb++;
						}

						dst += bufwidth - 4;
					}

					dst += (2 - bufwidth) * 2;
					src++;
					buf++;
					break;

				case 0xF000:
					for (r = 2; r != 0; r--) {
						for (k = 0; k < 4; k++) {
							*dst++ = (unsigned char)word;
						}

						dst += bufwidth - 4;
					}

					dst += (2 - bufwidth) * 2;
					src++;
					buf++;
					break;
			}
		} else {
			cb = (unsigned char *)(codebook + word * 8);

			for (r = 2; r != 0; r--) {
				for (k = 4; k != 0; k--) {
					*dst++ = *cb++;
				}

				dst += bufwidth - 4;
			}

			dst += (2 - bufwidth) * 2;
			src++;
			buf++;
		}

		if (buf % blocksperrow == 0) {
			rowbase += bufwidth * 2;
			dst = rowbase;
		}
	}
}
