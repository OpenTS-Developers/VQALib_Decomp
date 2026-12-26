!ifndef %WATCOM
!error Environment not configured.
!endif

.OPTIMIZE
.ERASE

#----------------------------------------------------------------------------
# PROJECTS DEPENDENT MACROS
#----------------------------------------------------------------------------

OBJECTS = &
	asserts.obj &
	ahandle.obj &
	config.obj &
	task.obj &
	buffer_.obj &
	dstream.obj &
	loader.obj &
	audio.obj &
	drawer.obj &
	timer.obj &
	monodisp.obj &
	testvb.obj &
	unvq.obj

#----------------------------------------------------------------------------
# PATH MACROS
#----------------------------------------------------------------------------

INCLUDEPATH = .;..\..\code;build\dxinc;$(%WATCOM)\H;$(%WATCOM)\H\NT

path_cpp = .;..\..\code
# Each version has its own folder: the objects have the same names.
!ifdef %LOLGDX
path_obj = build\dx
!else
path_obj = build\dos
!endif

#----------------------------------------------------------------------------
# IMPLICIT RULE EXTENSIONS AND PATHS
#----------------------------------------------------------------------------

.EXTENSIONS :
.EXTENSIONS : .obj .cpp

.cpp : $(path_cpp)
.obj : $(path_obj)

#----------------------------------------------------------------------------
# Tools/commands & configurations
#----------------------------------------------------------------------------

CCP_CMD  = wpp386

CC_OPTS  = -i=$(INCLUDEPATH) -j -zp1 -5s -d1 -mf -oaeilrt -s -zq -DLOLG=1 $(%EXTRA_CFG)

!ifdef %LOLGDX
CC_OPTS += -DLOLGDX=1 -D_WIN32=1
!endif

# The audio handle of the DOS version was built for debugging, with stack frames.
AH_OPTS  = -i=$(INCLUDEPATH) -j -zp1 -5s -d2 -of -mf -s -zq -DLOLG=1 $(%EXTRA_CFG)

#----------------------------------------------------------------------------
# DEFAULT TARGET
#----------------------------------------------------------------------------

all : $(OBJECTS) .SYMBOLIC
	@echo --------- All done ---------

clean: .SYMBOLIC
	del /Q $(path_obj)\*.obj

#----------------------------------------------------------------------------
# IMPLICIT RULES
#----------------------------------------------------------------------------

.cpp.obj :
	$(CCP_CMD) $(CC_OPTS) -fo=$(path_obj)\$^. $<

# unvq.cpp is also in code.
unvq.obj : ..\unvq.cpp
	$(CCP_CMD) $(CC_OPTS) -fo=$(path_obj)\$^. $[@

!ifndef %LOLGDX
ahandle.obj : ahandle.cpp
	$(CCP_CMD) $(AH_OPTS) -fo=$(path_obj)\$^. $[@
!endif
