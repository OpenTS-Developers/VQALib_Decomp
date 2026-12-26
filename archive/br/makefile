.AUTODEPEND

CPP_CMD = bcc32i
LIB_CMD = tlib
ASM_CMD = tasm32

OBJPATH = build

# The other include folders are in bcc32.cfg: the compiler takes at most 126 characters of arguments.
CC_CFG = $(EXTRA_CFG) -I$(BCROOT)\INCLUDE -I$(BCROOT)\INCLUDE\WIN32
ASM_CFG = /t /m /w+ /jJUMPS /ml /p /z /zi /dPHARLAP_TNT=0 /i..\..\code

# This folder comes first, then archive: unvq.cpp is also in code.
.path.cpp = .;..;..\..\code
.path.asm = .
.path.obj = $(OBJPATH)
.path.lib = $(OBJPATH)

# If new files are added, update bc_vqalib.lst in this directory.
OBJECTS = \
	asserts.obj \
	ahandle.obj \
	astream.obj \
	vqa.obj \
	audio.obj \
	buffer_.obj \
	config.obj \
	drawer.obj \
	dstream.obj \
	loader.obj \
	task.obj \
	timer.obj \
	unvq_asm.obj \
	unvqtblc.obj \
	unvqtbli.obj \
	unvq.obj

.cpp.obj:
	$(CPP_CMD) $(CC_CFG) $<

.asm.obj:
	$(ASM_CMD) $(ASM_CFG) $<,$(OBJPATH)\$*

all: bc_vqalib.lib

# This uses a response file because Borland Make does not support loops over
# lists or reliably handle a hyphen in the project path.
bc_vqalib.lib: $(OBJECTS)
	$(LIB_CMD) "$(OBJPATH)\bc_vqalib.lib" @bc_vqalib.lst

# The game's own files were built with debug information, which changes the code.
ahandle.obj : ahandle.cpp
	$(CPP_CMD) $(CC_CFG) -v ahandle.cpp

astream.obj : astream.cpp
	$(CPP_CMD) $(CC_CFG) -v astream.cpp

unvqtblc.obj : unvqtblc.cpp unvqtblc.h
	$(CPP_CMD) $(CC_CFG) -v unvqtblc.cpp

unvqtbli.obj : unvqtbli.cpp unvqtblc.h
	$(CPP_CMD) $(CC_CFG) -v unvqtbli.cpp

vqa.obj : vqa.cpp vqa.h
	$(CPP_CMD) $(CC_CFG) -v vqa.cpp

clean:
	-del /Q $(OBJPATH)\*.*

rebuild:
	-del /Q $(OBJPATH)\*.*
	make all
