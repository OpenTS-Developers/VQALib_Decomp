@ECHO OFF
SETLOCAL

REM bc_build [target] [debug]: builds every object and bc_vqalib.lib into archive\br\build. A target is an object name, for example loader.obj.

REM Borland's tools are sensitive to modern PATH contents. Keep only Windows,
REM Borland C++ 5.01, and the bundled assembler utilities.
SET "PATH=%SystemRoot%\System32;%SystemRoot%"
REM BCROOT: the Borland C++ 5.01 installation. TASM_BIN: the folder with TASM32.EXE.
IF NOT EXIST "%BCROOT%\BIN\BCC32I.EXE" (
	ECHO Set BCROOT to the Borland C++ 5.01 installation.
	EXIT /B 1
)
IF NOT EXIST "%TASM_BIN%\TASM32.EXE" (
	ECHO Set TASM_BIN to the folder with TASM32.EXE.
	EXIT /B 1
)
REM DSOUND_H: a DirectSound header (DSOUND.H) for the audio handler, e.g. Visual C++ 5.0's VC\INCLUDE\DSOUND.H.
IF NOT EXIST "%DSOUND_H%" (
	ECHO Set DSOUND_H to a DirectSound header file, e.g. Visual C++ 5.0's VC\INCLUDE\DSOUND.H.
	EXIT /B 1
)
REM The tools read a '-' in a path as the start of an option. The makefile passes them only relative paths,
REM except BCROOT's include folders, so BCROOT needs a path without one.
ECHO "%BCROOT%" | FINDSTR /C:"-" >NUL && (
	ECHO BCROOT contains '-', which Borland reads as an option: use a path without '-'.
	EXIT /B 1
)

SET "PATH=%BCROOT%\BIN;%TASM_BIN%;%PATH%"

PUSHD "%~dp0" || EXIT /B 1
IF NOT EXIST build\dxinc MKDIR build\dxinc
COPY /Y "%DSOUND_H%" build\dxinc\dsound.h >NUL || EXIT /B 1

SET "ARGS=all"
IF NOT "%~1" == "" SET "ARGS=%~1"
IF /I "%~x1" == ".obj" SET "ARGS=%~nx1"

REM Debug information changes Borland code generation, so it is opt-in.
IF /I "%~1" == "debug" (
	SET "ARGS=all"
	SET "EXTRA_CFG=-v"
)
IF /I "%~2" == "debug" SET "EXTRA_CFG=-v"

MAKE %ARGS%
SET "BUILD_RESULT=%ERRORLEVEL%"
POPD

ENDLOCAL & EXIT /B %BUILD_RESULT%

