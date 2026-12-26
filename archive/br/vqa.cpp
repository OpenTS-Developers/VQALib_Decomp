/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include "vqa.h"
#include "ahandle.h"
#include "unvqtblc.h"

#include <vqafile.h>
#include <vqaplay.h>
#include <vqaplayp.h>

#define VQA_POOL_SIZE     0x600000
#define VQA_POOL_MAX_FREE 0x400000

/*
** Parts of the game that the player uses.
*/
class MemPool
{
	public:
		char field_0[0x34];

		int Init(unsigned long size, unsigned long (*time)(void));
		void Close(void);
		void * Alloc(unsigned long size, void * owner);
		void Free(void * block);
		void Lock_Block(void * block);
		void In_Use(void * block);
		unsigned long Largest_Avail(void);
};

class MainWindowClass
{
	public:
		void Update_Windows_Messages(void);
};

class speech
{
	public:
		int getVolume(void);
};

class setAESC
{
	public:
		void read(void * buffer, long nbytes);
};

class LightNode
{
	public:
		void Read(void * buffer, long nbytes);
};

class ZBuffer
{
	public:
		void Read(void * buffer, long nbytes);
};

class view
{
	public:
		void setFrameViewMatrix(void * buffer, long nbytes);
};

extern unsigned long Get_Game_Time(void);

extern int GameInFocus;
extern int Playing_A_VQA;
extern int VqaStopIsRequested;
extern int HicolorMode;
extern MainWindowClass Main_Window;
extern speech * Speech;
extern setAESC SetAESC;
extern LightNode Lights;
extern ZBuffer * ZBufferPtr;
extern view * CurrentCamera;
extern MemPool VQA_Mem_Pool;

long __cdecl VQA_Resource_Handler(VQAHandle * vqa, long action, void * buffer, long nbytes);
long __cdecl VQA_Cache_Handler(VQAHandle * vqa, long action, void * buffer, long nbytes);
long __cdecl VQA_EventHandler(VQAHandle * vqa, long action, void * buffer, long nbytes);

extern "C" long __cdecl VQA_Mem_Alloc(VQAHandle * vqa, long action, void * buffer, long nbytes);

long TestVBIBit(void)
{
	return(0);
}

int Init_VQA_Mem_Pool(void)
{
	if (!VQA_Mem_Pool.Init(VQA_POOL_SIZE, Get_Game_Time)) {
		return(0);
	}
	return(1);
}

int Free_VQA_Mem_Pool(void)
{
	VQA_Mem_Pool.Close();
	return(1);
}

VQAClass::VQAClass(char const * filename, long flags, VQA_SURF_LOCK_CALLBACK surface_lock, VQA_SURF_UNLOCK_CALLBACK surface_unlock, VQA_SURF_DRAW_CALLBACK surface_draw, long image_width)
{
	unsigned char buf;

	VQA_DefaultConfig(&Config);

	Flags = flags;
	Config.Owner = this;
	Config.ImageBuf = &buf;
	Config.DrawFlags |= VQACFGF_BUFFER;
	Config.DrawFlags |= VQACFGF_OFFSET;

	if (!(flags & VQACF_SKIP)) {
		Config.DrawFlags |= VQACFGF_NOSKIP;
	}

	Config.OptionFlags |= VQAOPTF_PALOFF;

	if (Flags & VQACF_LOOPS) {
		Config.OptionFlags |= VQAOPTF_LOOPS;
	}

	if (Flags & VQACF_LOOPCACHE) {
		Config.OptionFlags |= VQAOPTF_LOOPS;
		Config.OptionFlags |= VQAOPTF_LOOPCACHE;
	}

	if (Flags & VQACF_STEP) {
		Config.OptionFlags |= VQAOPTF_STEP;
	}

	if (Flags & VQACF_NO_AUDIO) {
		Config.OptionFlags &= ~VQAOPTF_AUDIO;
	} else {
		Config.OptionFlags |= VQAOPTF_AUDIO;
	}

	Config.ImageHeight = -1;
	Config.X1 = 0;
	Config.Y1 = 0;
	Config.ImageWidth = image_width;
	Config.DrawerCallback = NULL;
	Config.FrameRate = -1;
	Config.DrawRate = -1;

	if (Flags & VQACF_NO_AUDIO) {
		Config.NumFrameBufs = 1;
	} else {
		Config.NumFrameBufs = 14;
		Config.OptionFlags |= VQAOPTF_WAITFILL;
	}

	Config.NumCBBufs = -1;

	if (Flags & VQACF_PLAY_FROM_MIXFILE) {
		Config.StreamHandler = VQA_Cache_Handler;
	} else {
		Config.StreamHandler = VQA_Resource_Handler;
	}

	Config.MemoryHandler = VQA_Mem_Alloc;
	Config.EventHandler = VQA_EventHandler;
	Config.TimerCallback = Timer_Callback_Audio_Handler;
	Config.RefreshRate = 60;
	Config.AudioHandler = Stream_Audio_Handler;
	Config.HMIBufSize = 8192;
	Config.Volume = Speech->getVolume();

	SurfaceLockCallback = surface_lock;
	SurfaceUnlockCallback = surface_unlock;
	SurfaceDrawCallback = surface_draw;
	LoopCallback = NULL;
	CurrentFrame = 0;
	CodebookFrame = 0;
	TotalFrames = 0;

	sprintf(Filename, "%s.VQA", filename);

	Width = 0;
	Height = 0;
	BufferWidth = 0;
	BufferHeight = 0;
	XOffset = -1;
	YOffset = -1;
	IsFileOpen = 0;

	if (Flags & VQACF_PLAY_FROM_MIXFILE) {
		Cache_VQA(0);
	}

	IsOpen = 0;
}

long VQAClass::Cache_VQA(unsigned long bytes_to_cache)
{
	if (!IsFileOpen) {
		IsFileOpen = FileHandle.Open_File(Filename, 0);
		if (!IsFileOpen) {
			return(-4);
		}
		CacheFileSize = FileHandle.File_Size();
		CacheBufferPos = 0;
		CacheFileOffset = 0;
		CacheBuffer = (unsigned char *)VQA_Mem_Alloc(Handle, VQAMEM_ALLOC, NULL, CacheFileSize);
		if (CacheBuffer == NULL) {
			FileHandle.Close_File();
			return(-3);
		}
	}

	if (bytes_to_cache == 0) {
		bytes_to_cache = CacheFileSize - CacheFileOffset;
	} else {
		if (CacheFileOffset + bytes_to_cache > CacheFileSize) {
			bytes_to_cache = CacheFileSize - CacheFileOffset;
		}
	}

	if (FileHandle.Read_File(&CacheBuffer[CacheFileOffset], bytes_to_cache) != bytes_to_cache) {
		FileHandle.Close_File();
		IsFileOpen = 0;
		CacheBufferPos = 0;
		CacheFileOffset = 0;
		return(-5);
	}

	CacheFileOffset += bytes_to_cache;
	if (CacheFileOffset >= CacheFileSize) {
		FileHandle.Close_File();
		IsFileOpen = 0;
		return(-2);
	}

	return(-1);
}

long VQAClass::Cache_Handler(long action, void * buffer, long nbytes)
{
	long error;

	switch (action) {
		case VQACMD_INIT:
		case VQACMD_CLEANUP:
		case VQACMD_OPEN:
		case VQACMD_CLOSE:
			error = 0;
			break;

		case VQACMD_READ:
			if (CacheBufferPos + nbytes > CacheFileSize) {
				return(1);
			}
			memcpy(buffer, CacheBuffer + CacheBufferPos, nbytes);
			CacheBufferPos += nbytes;
			error = 0;
			break;

		case VQACMD_SEEK:
			switch ((unsigned long)buffer) {
				case SEEK_SET:
					CacheBufferPos = nbytes;
					error = 0;
					break;

				case SEEK_CUR:
					CacheBufferPos += nbytes;
					error = 0;
					break;

				case SEEK_END:
					CacheBufferPos = CacheFileSize - nbytes - 1;
					error = 0;
					break;

				default:
					error = 1;
					break;
			}
			break;

		case VQACMD_WRITE:
		default:
			error = 1;
			break;
	}

	return(error);
}

long VQAClass::Open_And_Load_Buffers(long buffer_width)
{
	long blockw;
	long blockh;
	long cmode;

	if (VQA_Open(Filename, &Config, &Handle) != VQAERR_NONE) {
		IsOpen = 0;
		return(0);
	}

	VQAHeader * header = &((VQAHandleP *)Handle)->Header;

	TotalFrames = ((VQAHandleP *)Handle)->NumFrames;
	Width = ((VQAHandleP *)Handle)->ImageWidth;
	Height = ((VQAHandleP *)Handle)->ImageHeight;
	BufferWidth = buffer_width;
	BufferHeight = 480;
	IsOpen = 1;

	VQA_GetBlockInfo(Handle, blockw, blockh, cmode);

	IsPaused = 0;

	return(1);
}

void VQAClass::Seek_To_Frame(long frame)
{
	if (IsOpen) {
		if (VQA_SeekFrame(Handle, frame, SEEK_SET) != VQAERR_SEEK) {
			CurrentFrame = frame;
		}
	}
}

long VQAClass::Resume_VQA(void)
{
	if (IsOpen) {
		if (VQA_SeekFrame(Handle, CodebookFrame, SEEK_SET) == VQAERR_SEEK) {
			return(0);
		}
		CurrentFrame = CodebookFrame;
	}
	return(1);
}

long VQAClass::Update(unsigned char * buffer, long flags)
{
	long rc;
	long mode;
	long playflags;

	if (!IsOpen || IsPaused) {
		return(-1);
	}

	if (buffer != NULL) {
		HasBuffer = 1;
	} else {
		HasBuffer = 0;
	}

	if (!Set_Draw_Buffer(buffer, -1, -1, -1, -1)) {
		return(-3);
	}

	mode = VQAMODE_WALK;
	playflags = 0;

	if (flags & 1) {
		playflags = 2;
	}

	if (flags & 2) {
		mode = VQAMODE_PAUSE;
	}

	rc = VQA_Play(Handle, mode, playflags);

	if (rc >= VQAERR_OK) {
		CurrentFrame = rc + 1;
		return(rc);
	}

	if (rc == VQAERR_NONE || rc == VQAERR_NOT_TIME || rc == VQAERR_NOBUFFER || rc == VQAERR_SLEEPING) {
		return(-1);
	}

	if (rc == VQAERR_EOF) {
		return(-3);
	}

	return(-2);
}

long VQAClass::Play_VQA(unsigned char * buffer)
{
	bool stopped = false;
	long rc = 0;

	Playing_A_VQA = 1;
	VqaStopIsRequested = 0;

	while ((rc >= VQAERR_OK || rc == VQAERR_NONE || rc == VQAERR_NOT_TIME || rc == VQAERR_NOBUFFER || rc == VQAERR_SLEEPING) && !stopped) {
		Main_Window.Update_Windows_Messages();

		if (GameInFocus && !IsPaused) {
			if (!Set_Draw_Buffer(buffer, -1, -1, -1, -1)) {
				return(2);
			}

			rc = VQA_Play(Handle, VQAMODE_WALK, 0);

			if (rc >= VQAERR_OK) {
				if (SurfaceDrawCallback) {
					SurfaceDrawCallback();
				}
				CurrentFrame = rc + 1;
			}

			if (VqaStopIsRequested == 1) {
				stopped = true;
			}
		}
	}

	Playing_A_VQA = 0;
	VqaStopIsRequested = 0;

	if (stopped) {
		return(1);
	}
	return(0);
}

void VQAClass::Pause_VQA(void)
{
	if (IsOpen) {
		VQA_Play(Handle, VQAMODE_PAUSE, 0);
	}
	IsPaused = 1;
}

void VQAClass::Unpause_VQA(void)
{
	IsPaused = 0;
}

void VQAClass::Close_And_Free_VQA(void)
{
	if (IsOpen) {
		VQA_Close(Handle);
	}
	if (Flags & VQACF_PLAY_FROM_MIXFILE) {
		if (CacheBuffer != NULL) {
			VQA_Mem_Alloc(Handle, VQAMEM_FREE, CacheBuffer, 0);
		}
	}
}

void VQAClass::Reset_VQA(void)
{
	if (IsOpen) {
		VQA_Reset(Handle);
	}
}

long VQAClass::Set_Draw_Buffer(unsigned char * buffer, long buffer_width, long buffer_height, long x_offset, long y_offset)
{
	if (buffer_width < 0) {
		buffer_width = BufferWidth;
	} else {
		BufferWidth = buffer_width;
	}

	if (buffer_height < 0) {
		buffer_height = BufferHeight;
	} else {
		BufferHeight = buffer_height;
	}

	if (x_offset < 0 && XOffset >= 0) {
		x_offset = XOffset;
	} else {
		XOffset = x_offset;
	}

	if (y_offset < 0 && YOffset >= 0) {
		y_offset = YOffset;
	} else {
		YOffset = y_offset;
	}

	if (IsOpen) {
		if (VQA_Set_DrawBuffer(Handle, buffer, buffer_width, buffer_height, x_offset, y_offset) != VQAERR_NONE) {
			return(0);
		}
	}
	return(1);
}

long VQAClass::Set_Loop(int loop_id, int iterations, int mode, VQA_LOOP_CALLBACK callback)
{
	if (IsOpen) {
		if (VQA_SetLoop(Handle, loop_id, iterations, mode) != VQAERR_NONE) {
			return(0);
		}
	} else {
		Config.InitialLoopID = loop_id;
		Config.InitialLoopIterations = iterations;
	}
	LoopCallback = callback;
	return(1);
}

void VQAClass::Set_Step(void)
{
	Flags |= VQACF_STEP;
	((VQAHandleP *)Handle)->Config.OptionFlags |= VQAOPTF_STEP;
}

void VQAClass::Clear_Step(void)
{
	Flags &= ~VQACF_STEP;
	((VQAHandleP *)Handle)->Config.OptionFlags &= ~VQAOPTF_STEP;
}

void VQAClass::Codebook_Event(void * buffer, long nbytes)
{
	if (HicolorMode != COLORMODE_INVALID) {
		Hicolor_Translate(buffer, (unsigned long)nbytes >> 1);
	}
	CodebookFrame = CurrentFrame;
}

void VQAClass::Loop_Event(void * buffer, long nbytes)
{
	if (LoopCallback) {
		LoopCallback(buffer, nbytes);
	}
}

long VQAClass::Get_VQA_Width(void)
{
	return(Width);
}

long VQAClass::Get_VQA_Height(void)
{
	return(Height);
}

long VQAClass::Get_Total_Frames(void)
{
	return(TotalFrames);
}

void * VQAClass::Lock_Surface(void)
{
	void * buffer = NULL;

	if (!HasBuffer) {
		long pitch = 0;
		buffer = SurfaceLockCallback(&pitch);
	}
	return(buffer);
}

void VQAClass::Unlock_Surface(void)
{
	if (!HasBuffer) {
		SurfaceUnlockCallback();
	}
}

long VQAClass::Resource_Handler(long action, void * buffer, long nbytes)
{
	long error;
	unsigned char tmp;

	switch (action) {
		case VQACMD_INIT:
			error = 0;
			break;

		case VQACMD_CLEANUP:
			error = 0;
			break;

		case VQACMD_OPEN:
			if (FileHandle.Open_File((char *)buffer, 0)) {
				error = 0;
			} else {
				error = 1;
			}
			break;

		case VQACMD_CLOSE:
			FileHandle.Close_File();
			error = 0;
			break;

		case VQACMD_READ:
			error = (FileHandle.Read_File(buffer, nbytes) != nbytes);
			break;

		case VQACMD_WRITE:
			error = 1;
			break;

		case VQACMD_SEEK:
			error = (FileHandle.Seek(nbytes, (long)buffer) == 0);
			break;

		case VQACMD_SEEKPEEK:
			if (nbytes > 0) {
				error = (FileHandle.Seek(nbytes - sizeof(tmp), (long)buffer) == 0);
				if (!error) {
					error = (FileHandle.Read_File(&tmp, sizeof(tmp)) != sizeof(tmp));
				}
			} else {
				error = (FileHandle.Seek(nbytes, (long)buffer) == 0);
				if (!error) {
					error = (FileHandle.Read_File(&tmp, sizeof(tmp)) != sizeof(tmp));
				}
				if (!error) {
					error = (FileHandle.Seek(-1, SEEK_CUR) == 0);
				}
			}
			break;

		case VQACMD_SIZE:
			*((long *)buffer) = FileHandle.File_Size();
			error = 0;
			break;
	}

	return(error);
}

long __cdecl VQA_Resource_Handler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	return(((VQAHandleP *)vqa)->Config.Owner->Resource_Handler(action, buffer, nbytes));
}

long __cdecl VQA_Cache_Handler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	return(((VQAHandleP *)vqa)->Config.Owner->Cache_Handler(action, buffer, nbytes));
}

extern "C" long __cdecl VQA_Mem_Alloc(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	unsigned long size;

	switch (action) {
		case VQAMEM_ALLOC:
			return((long)VQA_Mem_Pool.Alloc(nbytes, vqa));

		case VQAMEM_FREE:
			VQA_Mem_Pool.Free(buffer);
			break;

		case VQAMEM_LOCK:
			VQA_Mem_Pool.Lock_Block(buffer);
			return((long)buffer);

		case VQAMEM_UNLOCK:
			VQA_Mem_Pool.In_Use(buffer);
			return((long)buffer);

		case VQAMEM_QUERYSIZE:
			size = VQA_Mem_Pool.Largest_Avail();
			if (size > VQA_POOL_MAX_FREE) {
				size = VQA_POOL_MAX_FREE;
			}
			*((unsigned long *)buffer) = size;
			return(0);
	}

	return(0);
}

long __cdecl VQA_EventHandler(VQAHandle * vqa, long action, void * buffer, long nbytes)
{
	VQAClass * player = ((VQAHandleP *)vqa)->Config.Owner;

	switch (action) {
		case VQAEVENT_CODEBOOK:
			player->Codebook_Event(buffer, nbytes);
			break;

		case VQAEVENT_LOOPJUMP:
			player->Loop_Event(buffer, nbytes);
			break;

		case VQAEVENT_LOCK:
			return((long)player->Lock_Surface());

		case VQAEVENT_UNLOCK:
			player->Unlock_Surface();
			break;

		case MAKE_ID('A','E','S','C'):
			SetAESC.read(buffer, nbytes);
			break;

		case MAKE_ID('L','I','T','E'):
			Lights.Read(buffer, nbytes);
			break;

		case MAKE_ID('Z','B','U','F'):
			ZBufferPtr->Read(buffer, nbytes);
			break;

		case MAKE_ID('V','I','E','W'):
			CurrentCamera->setFrameViewMatrix(buffer, nbytes);
			break;
	}

	return(0);
}
