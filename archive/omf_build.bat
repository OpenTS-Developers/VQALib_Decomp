@ECHO OFF
SETLOCAL

REM Build both OMF targets: the Watcom C library (lolg\wc_build.bat, output in lolg\build)
REM and the Borland C++ library (br\bc_build.bat, output in br\build). An optional
REM argument, such as "debug", is passed to both builds.
CALL "%~dp0lolg\wc_build.bat" %1
SET "BUILD_RESULT=%ERRORLEVEL%"
IF NOT "%BUILD_RESULT%" == "0" GOTO done
CALL "%~dp0br\bc_build.bat" %1
SET "BUILD_RESULT=%ERRORLEVEL%"

:done
ENDLOCAL & EXIT /B %BUILD_RESULT%
