@ECHO OFF
SETLOCAL

REM wc_build [target] [debug]: builds every object into archive\lolg\build\dos. A target is an object name, for example loader.obj.
REM Set LOLGDX=1 for the DirectX version of the game, which goes into archive\lolg\build\dx.
SET "PATH=%SystemRoot%\System32;%SystemRoot%"

SET "ARGS=all"
IF NOT "%~1" == "" SET "ARGS=%~1"
IF /I "%~x1" == ".obj" SET "ARGS=%~nx1"

REM Debug information changes the code, so it is opt-in.
IF /I "%~1" == "debug" SET "ARGS=all"
IF /I "%~1" == "debug" SET "EXTRA_CFG=-d2"
IF /I "%~2" == "debug" SET "EXTRA_CFG=-d2"

REM WATCOM: the Watcom C 10.5a installation.
IF NOT EXIST "%WATCOM%\BINNT\WMAKE.EXE" (
	ECHO Set WATCOM to the Watcom C 10.5a installation.
	EXIT /B 1
)
REM DSOUND_H: a DirectSound header (DSOUND.H) for the audio handler, e.g. Visual C++ 5.0's VC\INCLUDE\DSOUND.H.
IF NOT EXIST "%DSOUND_H%" (
	ECHO Set DSOUND_H to a DirectSound header file, e.g. Visual C++ 5.0's VC\INCLUDE\DSOUND.H.
	EXIT /B 1
)
REM The tools read a '-' in a path as the start of an option. The makefile passes them only relative paths,
REM except WATCOM's header folders, so WATCOM needs a path without one.
ECHO "%WATCOM%" | FINDSTR /C:"-" >NUL && (
	ECHO WATCOM contains '-', which the tools read as an option: use a path without '-'.
	EXIT /B 1
)
SET "PATH=%WATCOM%\BINNT;%PATH%"
SET "INCLUDE="

PUSHD "%~dp0" || EXIT /B 1
IF NOT EXIST build\dxinc MKDIR build\dxinc
IF NOT EXIST build\dos MKDIR build\dos
IF NOT EXIST build\dx MKDIR build\dx
COPY /Y "%DSOUND_H%" build\dxinc\dsound.h >NUL || EXIT /B 1

wmake /f makefile.wat %ARGS%
SET BUILD_RESULT=%ERRORLEVEL%
POPD

ENDLOCAL & EXIT /B %BUILD_RESULT%
