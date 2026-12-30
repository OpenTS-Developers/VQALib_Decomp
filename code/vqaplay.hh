/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef VQAPLAY_HH
#define VQAPLAY_HH

// These gate the version differences of the library. VQALIB_BUILD orders the builds whose code differs, by the date in the version text of the first game
// release that has them, and it sets all the gates at once. The version number alone cannot: both programs of Lands of Lore and Blade Runner say 4.2.
//
//                                Version  Build date
// Lands of Lore                  4.2      Jun 24 1997 14:39:58
//   DirectX                      4.2      Sep 05 1997 13:14:31
// Blade Runner                   4.2      Oct 31 1997 14:56:40
// Dune 2000 1.02 and 1.03        unknown  unknown: no text is left. The patch 1.03 is of Oct 26 1998.
// Dune 2000 1.06                 5.0      Nov 17 1998 10:45:08
// Tiberian Sun 1.08 to 1.15c     5.0      Jul 19 1999 11:27:50 (1.08)
// Tiberian Sun 1.17 to 2.03      5.0      Oct 27 1999 01:33:06 (1.17)
// Red Alert 2                    5.0      Sep 29 2000 16:56:29 (1.000)
// Yuri's Revenge                 5.0      Aug 22 2001 19:11:41 (1.000)
#define VQALIB_BUILD_LOLG   19970624
#define VQALIB_BUILD_LOLGDX 19970905
#define VQALIB_BUILD_BR     19971031
#define VQALIB_BUILD_D2K103 19981026
#define VQALIB_BUILD_D2K106 19981117
#define VQALIB_BUILD_TS108  19990719
#define VQALIB_BUILD_TS117  19991027
#define VQALIB_BUILD_RA2    20000929
#define VQALIB_BUILD_YR     20010822

// The build of a game names its release, 203 for Tiberian Sun 2.03. No release of the older games is built, so they have only a name.
#if(LOLGDX)
#define VQALIB_BUILD VQALIB_BUILD_LOLGDX
#elif(LOLG)
#define VQALIB_BUILD VQALIB_BUILD_LOLG
#elif(BR)
#define VQALIB_BUILD VQALIB_BUILD_BR
#elif defined(DUNE_PATCH)
#if DUNE_PATCH <= 103
#define VQALIB_BUILD VQALIB_BUILD_D2K103
#else
#define VQALIB_BUILD VQALIB_BUILD_D2K106
#endif
#elif defined(TS_PATCH)
#if TS_PATCH <= 115
#define VQALIB_BUILD VQALIB_BUILD_TS108
#else
#define VQALIB_BUILD VQALIB_BUILD_TS117
#endif
#elif defined(RA2_PATCH)
#define VQALIB_BUILD VQALIB_BUILD_RA2
#elif defined(YR_PATCH)
#define VQALIB_BUILD VQALIB_BUILD_YR
#else
#error Define the release of the game, such as TS_PATCH=203.
#endif

/*
** New in the DirectX version of Lands of Lore.
*/
// Store the last 31 characters of the filename.
#define STORE_FILENAME                (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)
// VQAConfig has a callback that VQA_Play calls each time; the handle keeps the largest step between two results.
#define CONFIG_PLAY_CALLBACK          (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)
// Add padding to VQAConfig.
#define PAD_CONFIG_STRUCT2            (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)
// The audio waits for the loader (VQAOPTF_WAITFILL): it starves, pauses and starts again after a refill. VQAAudio has a buffer of silence for that time.
#define WAITFILL_AUDIO                (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)
// A seek preloads whole frames of audio and BufferOffset skips the part before the wanted position.
#define AUDIO_PRELOAD_EXACT           (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)
// The loop wrap stops as soon as the timer step is zero.
#define LOOP_WRAP_ZERO_STEP_STOPS     (VQALIB_BUILD >= VQALIB_BUILD_LOLGDX)

/*
** New in Blade Runner.
*/
// Handle MSCI chunks.
#define MSCI_CHUNKS                   (VQALIB_BUILD >= VQALIB_BUILD_BR)
// The iterations and the stop frame of a loop jump change only when the jump happens, so VQA_Open seeks into the initial loop, which primes the buffers.
#define LOOP_JUMP_DELAYED             (VQALIB_BUILD >= VQALIB_BUILD_BR)
// A frame at the start of a loop loads or restores the codebook of the loop.
#define LOOP_CODEBOOK                 (VQALIB_BUILD >= VQALIB_BUILD_BR)
// VQA_UnVQFrame gets the buffer from the LOCK and UNLOCK events and tests it.
#define LOCK_EVENTS                   (VQALIB_BUILD >= VQALIB_BUILD_BR)
// VQA_ComputeDesiredFrame is optimized to take time value instead of calling timer.
#define COMPUTE_DESIRED_OPT           (VQALIB_BUILD >= VQALIB_BUILD_BR)
// The loop cache is as large as the largest loop, a function resets it, and VQA_LoadFrame reads the frame offset only for the cache and tests the frame number.
#define BETTER_LOOP_CACHING           (VQALIB_BUILD >= VQALIB_BUILD_BR)
// A seek clears the last frame number, sets the timer and seeks the stream once, not twice. With VQAOPTF_STEP each drawn frame sets the timer.
#define RESYNC_TIMER                  (VQALIB_BUILD >= VQALIB_BUILD_BR)
// VQA_Play repaints the current frame while paused, and the drawer holds that frame.
#define PAUSED_REPAINT                (VQALIB_BUILD >= VQALIB_BUILD_BR)
// With VQACFGF_NOSKIP a late drawer sets VQADATF_FRAMESTALL, turns the timer back only without audio, and wraps a loop only at its start frame.
#define NOSKIP_FRAMESTALL             (VQALIB_BUILD >= VQALIB_BUILD_BR)
// VQA_Set_DrawBuffer doubles the drawing position in the 16-bit color modes.
#define SET_DRAWBUFFER_HICOLOR        (VQALIB_BUILD >= VQALIB_BUILD_BR)

/*
** Only in the DOS version of Lands of Lore.
*/
// Call WaitNoVB and WaitVB.
#define WAIT_VBLANK                   (VQALIB_BUILD < VQALIB_BUILD_LOLGDX)

/*
** Only in the two versions of Lands of Lore.
*/
// Calls DPMI lock functions.
#define USE_DPMI_LOCKS                (VQALIB_BUILD < VQALIB_BUILD_BR)

/*
** New in Dune 2000 1.06.
*/
// Compressed data has spare bytes after it, one set to 0x80 before file version 3. Codebooks and pointers always get a separate buffer to unpack into, and
// MaxFramesize counts units of 256 bytes from version 3 on.
#define BUFFER_SPARE_BYTES            (VQALIB_BUILD >= VQALIB_BUILD_D2K106)
// The ADPCM state is only the predictors of two channels, and SN2J chunks set both.
#define ADPCM_STEREO                  (VQALIB_BUILD >= VQALIB_BUILD_D2K106)
// VQA_Set_DrawBuffer keeps the old buffer when the new one is NULL.
#define SET_DRAWBUFFER_NULL_TEST      (VQALIB_BUILD >= VQALIB_BUILD_D2K106)
// Locals are set where they are declared or before the first use, and AllocBuffers tests its nodes for NULL.
#define INIT_LOCALS                   (VQALIB_BUILD >= VQALIB_BUILD_D2K106)
// VQA_Close also tests the header audio flags before stopping audio.
#define CLOSE_AUDIO_HEADER_TEST       (VQALIB_BUILD >= VQALIB_BUILD_D2K106)
// VQA_LoadLoop passes 1 rather than 0 to VQA_ReloadPalette.
#define LOAD_LOOP_RELOAD_PAL_ARG      (VQALIB_BUILD >= VQALIB_BUILD_D2K106)

/*
** New in Dune 2000 1.02.
*/
// 4x2 blocks have decoders for the 16-bit color mode 4.
#define BLOCK_4X2_HICOLOR             (VQALIB_BUILD >= VQALIB_BUILD_D2K103)

/*
** Gone in Dune 2000: the audio types in 1.02, the rest in 1.06.
*/
// The library uses the VGA registers: the page flips call SetPalette, and VQA_Open tests for the vertical blank bit.
#define USE_VGA                       (VQALIB_BUILD < VQALIB_BUILD_D2K106)
// Flags are int and VQAAudio::IsLoaded is short, before the change to bool; some parameters and locals have the other signedness or size.
#define OLDER_TYPES                   (VQALIB_BUILD < VQALIB_BUILD_D2K106)
// The audio code has the older types too.
#define OLDER_AUDIO_TYPES             (VQALIB_BUILD < VQALIB_BUILD_D2K103)

/*
** Only in Dune 2000 1.02 and 1.03.
*/
// The private handle and the loop and palette information are packed.
#define PACK_HANDLE                   (VQALIB_BUILD == VQALIB_BUILD_D2K103)
// The ADPCM functions still have the names of the HMI SOS library, and the index is a full int.
#define SOS_LIBRARY_NAMES             (VQALIB_BUILD == VQALIB_BUILD_D2K103)
// In the 16-bit color mode 4 the short repeat command sets the codebook index itself, not the code that it shares with the long one.
#define SHORT_REPEAT_SETS_INDEX       (VQALIB_BUILD == VQALIB_BUILD_D2K103)

/*
** In Lands of Lore and Dune 2000 1.02 and 1.03, not in Blade Runner.
*/
// VQA_Open passes the handle, which is not set yet, to the memory handler when it allocates that handle; later it passes NULL.
#define OPEN_ALLOC_PASSES_HANDLE      ((VQALIB_BUILD < VQALIB_BUILD_BR) || (VQALIB_BUILD == VQALIB_BUILD_D2K103))

/*
** New in Tiberian Sun.
*/
// VQAHandleP keeps the version of the VQA header.
#define STORE_HEADER_VERSION          (VQALIB_BUILD >= VQALIB_BUILD_TS108)
// The audio callback loads a block only when its size is positive, not whenever it is nonzero.
#define AUDIO_LOAD_SIZE_POSITIVE      (VQALIB_BUILD >= VQALIB_BUILD_TS108)

/*
** Only in Tiberian Sun from 1.17 on. Red Alert 2 has the older forms again.
*/
// The flags of the frame loader are bool, not int, and the default configuration has another volume.
#define LOADER_BOOL_FLAGS             (VQALIB_BUILD == VQALIB_BUILD_TS117)

/*
** Only in Tiberian Sun 1.17 and 1.17a.
*/
// The release build prints the debug text of VQA_Play too.
#define RELEASE_DEBUG_TEXT            (TS_PATCH == 117)

/*
** New in Red Alert 2.
*/
// VQA_GetMovieTime reads the time of the movie for the game.
#define GET_MOVIE_TIME                (VQALIB_BUILD >= VQALIB_BUILD_RA2)

/*
** Gone in Tiberian Sun.
*/
// VQAConfig has one more member at the end.
#define PAD_CONFIG_STRUCT             (VQALIB_BUILD < VQALIB_BUILD_TS108)
// VQAConfig has the VBIBit member, and VQA_Open sets it.
#define CONFIG_VBIBIT                 (VQALIB_BUILD < VQALIB_BUILD_TS108)

/*
** A choice of each game, not of the date.
*/
// Starved audio plays the buffer of silence. Dune 2000 1.06 has that buffer too, but repeats the last block instead.
#define STARVED_AUDIO_SILENCE         ((VQALIB_BUILD >= VQALIB_BUILD_LOLGDX) \
		&& (VQALIB_BUILD != VQALIB_BUILD_D2K106))

/*
** The version text of each release. vqaplayp.h has the version and the date and time of the compilation for a release without a row here.
*/
#if(VQALIB_BUILD < VQALIB_BUILD_D2K103)
#define VQA_VERSION "4.2"
#endif

// The date in the version tag of each release. VQA_ID_DATE is the one of task.cpp, where that was compiled at another time.
#if(VQALIB_BUILD == VQALIB_BUILD_LOLG)
#define VQA_DATE    "Jun 24 1997 14:39:58"
#elif(VQALIB_BUILD == VQALIB_BUILD_LOLGDX)
#define VQA_DATE    "Sep 05 1997 13:14:31"
#elif(VQALIB_BUILD == VQALIB_BUILD_BR)
#define VQA_DATE    "Oct 31 1997 14:56:40"
#elif DUNE_PATCH == 106
#define VQA_DATE    "Nov 17 1998 10:45:08"
#elif TS_PATCH == 108
#define VQA_DATE    "Jul 19 1999 11:27:50"
#elif TS_PATCH == 113
#define VQA_DATE    "Sep  1 1999 12:31:37"
#define VQA_ID_DATE "Sep  1 1999 12:31:36"
#elif TS_PATCH == 115
#define VQA_DATE    "Nov 30 1999 12:19:26"
#define VQA_ID_DATE "Nov 30 1999 12:19:25"
#elif TS_PATCH == 117
#define VQA_DATE    "Oct 27 1999 01:33:06"
#define VQA_ID_DATE "Oct 27 1999 11:45:24"
#elif TS_PATCH == 200
#define VQA_DATE    "Jan 24 2000 18:38:27"
#elif TS_PATCH == 202
#define VQA_DATE    "Feb 22 2000 10:42:48"
#define VQA_ID_DATE "Feb 22 2000 10:42:47"
#elif TS_PATCH == 203
#define VQA_DATE    "Nov 12 1999 13:58:22"
#elif RA2_PATCH == 1000
#define VQA_DATE    "Sep 29 2000 16:56:29"
#define VQA_ID_DATE "Sep 29 2000 16:56:25"
#elif RA2_PATCH == 1005
#define VQA_DATE    "Jun  1 2001 18:48:47"
#define VQA_ID_DATE "Jun  1 2001 18:48:46"
#elif RA2_PATCH == 1006
#define VQA_DATE    "Jun  6 2001 16:25:28"
#elif YR_PATCH == 1000
#define VQA_DATE    "Aug 22 2001 19:11:41"
#elif YR_PATCH == 1001
#define VQA_DATE    "Oct 30 2001 17:30:47"
#endif

#endif /* VQAPLAY_HH */
