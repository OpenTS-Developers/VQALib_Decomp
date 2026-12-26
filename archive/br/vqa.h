/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef VQACLASS_H
#define VQACLASS_H

#include <vqaplay.h>

/*
** The movie player of Blade Runner. No original source or symbols of it are known, so the names are descriptive.
*/
typedef void * (*VQA_SURF_LOCK_CALLBACK) (long *);
typedef void (*VQA_SURF_UNLOCK_CALLBACK) (void);
typedef void (*VQA_SURF_DRAW_CALLBACK) (void);
typedef void (*VQA_LOOP_CALLBACK) (void * buffer, long nbytes);

enum {
	VQACF_PLAY_FROM_MIXFILE = 1 << 0,
	VQACF_LOOPS = 1 << 1,
	VQACF_LOOPCACHE = 1 << 2,
	VQACF_NO_AUDIO = 1 << 3,
	VQACF_STEP = 1 << 4,
	VQACF_SKIP = 1 << 5,
};

class resource
{
	public:
		char field_0[0x1C];

		resource(void);
		long Open_File(char const * filename, long mode);
		long File_Size(void);
		long Read_File(void * buffer, long size);
		long Seek(long offset, long origin);
		long Close_File(void);
};

class VQAClass
{
	public:
		char Filename[260];
		VQAConfig Config;
		VQAHandle * Handle;
		resource FileHandle;
		long IsFileOpen;
		long CurrentFrame;
		long TotalFrames;
		long IsOpen;
		long Width;
		long Height;
		long BufferWidth;
		long BufferHeight;
		long XOffset;
		long YOffset;
		long Flags;
		long CacheFileSize;
		long CacheFileOffset;
		long CacheBufferPos;
		unsigned char * CacheBuffer;
		VQA_SURF_LOCK_CALLBACK SurfaceLockCallback;
		VQA_SURF_UNLOCK_CALLBACK SurfaceUnlockCallback;
		VQA_SURF_DRAW_CALLBACK SurfaceDrawCallback;
		VQA_LOOP_CALLBACK LoopCallback;
		long IsPaused;
		long HasBuffer;
		long CodebookFrame;

		VQAClass(char const * filename, long flags, VQA_SURF_LOCK_CALLBACK surface_lock, VQA_SURF_UNLOCK_CALLBACK surface_unlock, VQA_SURF_DRAW_CALLBACK surface_draw, long image_width);

		long Cache_VQA(unsigned long bytes_to_cache);
		long Cache_Handler(long action, void * buffer, long nbytes);
		long Open_And_Load_Buffers(long buffer_width);
		void Seek_To_Frame(long frame);
		long Resume_VQA(void);
		long Update(unsigned char * buffer, long flags);
		long Play_VQA(unsigned char * buffer);
		void Pause_VQA(void);
		void Unpause_VQA(void);
		void Close_And_Free_VQA(void);
		void Reset_VQA(void);
		long Set_Draw_Buffer(unsigned char * buffer, long buffer_width, long buffer_height, long x_offset, long y_offset);
		long Set_Loop(int loop_id, int iterations, int mode, VQA_LOOP_CALLBACK callback);
		void Set_Step(void);
		void Clear_Step(void);
		void Codebook_Event(void * buffer, long nbytes);
		void Loop_Event(void * buffer, long nbytes);
		long Get_VQA_Width(void);
		long Get_VQA_Height(void);
		long Get_Total_Frames(void);
		void * Lock_Surface(void);
		void Unlock_Surface(void);
		long Resource_Handler(long action, void * buffer, long nbytes);
};

#endif
