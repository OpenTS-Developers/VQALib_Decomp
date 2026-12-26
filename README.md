# VQALib_Decomp

A matching decompilation of Westwood's VQA movie player library, as used by *Dune 2000*, *Tiberian Sun*, *Red Alert 2* and *Yuri's Revenge*, with
the parts that only *Lands of Lore* and *Blade Runner* use. Portions are derived from the player libraries `VQA32` and `VQM32` in the
[Red Alert](https://github.com/electronicarts/CnC_Red_Alert) source released by Electronic Arts.

This is not an original Westwood Studios or Electronic Arts source release, and OpenTS is not affiliated with or endorsed by Electronic Arts.

## How the games use it

`code/` holds the player and the buffer decoders (`VQA32` in Red Alert), and `vqm/` the codecs, all in assembly (`VQM32` in Red Alert).

- Dune 2000 links two libraries, `VQALib.lib` from `code/` and `VQM.lib` from `vqm/`. The library names are ours.
- Tiberian Sun, Red Alert 2 and Yuri's Revenge have the files in the game project itself, not in a library.

## Variants

A preprocessor symbol selects the version:

| Symbol | Version |
|---|---|
| none | Tiberian Sun |
| `VQA_RA2` | Red Alert 2; Yuri's Revenge adds `VQA_YR` |
| `D2K` | Dune 2000 |
| `LOLG`, `BR` | Lands of Lore and Blade Runner, built by the scripts in `archive/` |
| `LOLGDX` | with `LOLG`: the DirectX version of Lands of Lore |

`code/vqaplay.hh` turns the symbol into the build date of that version and derives the feature switches from it. Each switch is described there.

`code/asserts.cpp` checks the structure sizes of each variant at compile time. It is not part of any game's build.

## Building and comparing

The library builds inside [Decomp_Workspace](https://github.com/OpenTS-Developers/Decomp_Workspace), as part of each game: it has no build of its own.
From the workspace root, with `dune2000`, `tibsun`, `ra2` or `yr` as GAME:

```powershell
.\ws.cmd build GAME
.\ws.cmd compare GAME
```

The C++ is built with Visual C++ 6.0 and the assembly with MASM. The Lands of Lore and Blade Runner versions have
[their own scripts](archive/README.md#building).

## Contributing

Fork the repository and open a pull request against `main`. All four games use this source, so every function that matched should still match in each of
them. Build and compare the published games before and after your change. [Decomp_Rules](https://github.com/OpenTS-Developers/Decomp_Rules) has the method.

## Acknowledgments

The reconstruction was created by ZivDero, tomsons26, and the OpenTS contributors.

## License

GPL-3.0-or-later. Files derived from Electronic Arts source carry its copyright notice and the additional terms under GPL Section 7; see
[LICENSE.md](LICENSE.md).
