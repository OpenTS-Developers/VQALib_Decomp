# Archive

The parts of the library that only the Lands of Lore and Blade Runner versions use. They are kept here so that the work on them is not lost;
no game's build uses them.

## Contents

| Path | What |
|---|---|
| `br/` | Blade Runner (Borland C++ 5.01, TASM): its audio handle, assembly and table decoders and movie code, the makefile and its settings |
| `lolg/` | Lands of Lore (Watcom C 10.5a): its audio handles (DOS and DirectX), mono display and vertical blank test, and the makefile |
| `unvq.cpp` | the C++ block decoders of both |
| `omf_build.bat` | runs both builds |

Both versions also compile the shared player in `../code` with `LOLG=1` or `BR=1`.

## Building

`lolg\wc_build.bat` and `br\bc_build.bat` build every object into a `build` folder beside the script. They find the tools through the
environment; none of the tools are in this repository:

| Variable | What |
|---|---|
| `WATCOM` | the Watcom C 10.5a installation (Lands of Lore) |
| `BCROOT` | the Borland C++ 5.01 installation (Blade Runner) |
| `TASM_BIN` | the folder with `TASM32.EXE` (Blade Runner) |
| `DSOUND_H` | a DirectSound header, for example Visual C++ 5.0's `VC\INCLUDE\DSOUND.H` |

`WATCOM` and `BCROOT` need a path without `-`. Set `LOLGDX=1` for the DirectX version of Lands of Lore (`LOLG95.EXE`).
The Lands of Lore objects go into `build\dos` or `build\dx`.
