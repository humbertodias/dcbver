# dcbver

Identifies engines from DCB, DCL, DC3, DL3, DIV executables, Gemix bytecode and Windows executables, and generated DIV Go HTML or JavaScript. It reports the bytecode version for standalone DCB, DCL, DC3, and DL3 files, and for executables with embedded BennuGD bytecode.

## Downloads

Download a prebuilt archive from [GitHub Releases](https://github.com/humbertodias/dcbversion/releases). Releases include Windows x86-64 and ARM64, Linux x86-64 and ARM64, and macOS Intel and Apple Silicon. Pushing a version tag such as `v1.0.0` starts the release workflow.

## Build

Run `make` from the project directory. You need `make` and a C compiler.

## Tests

Run `make test` with Python 3 to build `dcbver` and test the detectors. The suite generates the small fixtures it needs and runs without network access.

For full-file checks, put the previously verified samples in `tests/samples/` or run `make test TEST_SAMPLES=/path/to/samples`. Use the filenames listed in [the sample tests](tests/test_detectors.py), keeping each Columns executable next to its `columns.dat`. The local sample directory is ignored by Git. The OpenDingux runtime check requires `upx` on `PATH` on macOS or Linux.

## Usage

```sh
./dcbver path/to/file.dcb
./dcbver path/to/game.exe
./dcbver path/to/game.gbc
./dcbver path/to/game.html
```

You can also pass a `.dcl`, `.dc3`, or `.dl3` file.

Run `./dcbver --headers` to list known signatures, DCB format versions, and file markers.
Run `./dcbver --headers path/to/file.dcb` to show the table first, followed by the result for the file.
Run `./dcbver --help` to see these usage options from the command line.

For DCB, DCL, DC3, and DL3, the reader lists all matching engines, or `Unknown` when no entry matches.
The same applies to embedded bytecode. For DCB version `0x0710` in an executable, the reader checks the runtime bytes before the bytecode for the BennuGD and PixTudio banners. A single banner identifies the runtime. If both or neither are present, it reports `BennuGD or PixTudio`. See the [BennuGD banner](https://github.com/SplinterGU/BennuGD/blob/d49f71891f38db9bbf08c0f6f0002007f564a03c/core/bgdi/src/main.c#L197) and [early PixTudio banner](https://github.com/panreyes/pixtudio/blob/988cf7d79ba32635ea009eaae2bc66adbd49d7d5/core/bgdi/src/main.c#L183).

## Header references

- Fenix `0x0000` was verified with a DCB compiled by FXC 0.82. Version `0x0100` was verified by compiling `debian/tests/t/data/hello.prg` with Fenix64. Version `0x0200` was verified with the Animatch GP2X Wiz DCB and its bundled Fenix runtime. Versions `0x0300` and `0x0600` were verified with the [PiX Bros GP32 build](https://www.pixjuegos.com/descargas/pixbros-0.5-gp32.zip) and [Fenix 0.92a source](https://deb.debian.org/debian/pool/main/f/fenix/fenix_0.92a.dfsg1.orig.tar.gz).
- Fenix `0x0400` was verified with a DCB compiled from the historical FXC checkout with `include/dcb.h` revision 1.2. Version `0x0500` was verified with DCBs produced by FXC 0.86g and 0.87e. See the [Fenix CVS archive](https://sourceforge.net/p/fenix/cvs/) and [Fenix release files](https://sourceforge.net/projects/fenix/files/Fenix/).
- BennuGD `0x0700` and `0x0710` come from the [initial header](https://github.com/SplinterGU/BennuGD/blob/0bb13a59abad869ecb9e5d5ff4663b0f760804dd/core/include/dcb.h) and the [revision that adds DCL](https://github.com/SplinterGU/BennuGD/blob/d37806ddcae7abeac2341cd26c8033d36a8319d7/core/include/dcb.h).
- PixTudio `0x0710` and `0x0800` come from the [initial header](https://github.com/panreyes/pixtudio/blob/36c4f7d565e634c5f00c3a47df92b64007c3f940/core/include/dcb.h) and the [version change](https://github.com/panreyes/pixtudio/commit/357424df3b98ff01dd8278dac6cd21b9327b4567).
- BennuGD2 `0x0800` and `0x0801` use an eight-byte version field, as shown in the [initial header](https://github.com/SplinterGU/BennuGD2/blob/84de174bb8dd8ab8bde4a8cce19654ada099e51c/core/include/dcb.h) and the [version change](https://github.com/SplinterGU/BennuGD2/commit/14ed3d60064f5c00125c162672138a1f4fc6cab7).
- BennuGD3 `0x0801` uses an eight-byte version field and `dc3` for programs or `dl3` for libraries. See the [header](https://github.com/SplinterGU/BennuGD3/blob/87c3ae2e2983ff15af737e6721783f61ce52cabb/bgdapps/include/dcb.h) and the [compiler writer](https://github.com/SplinterGU/BennuGD3/blob/87c3ae2e2983ff15af737e6721783f61ce52cabb/bgdapps/bgdc/dcbw.c).
- Embedded executables end with a `DCB Stub` or `DC3 Stub` signature and a little-endian file offset. The offset is four bytes for BennuGD and eight bytes for BennuGD2 and BennuGD3. See the [BennuGD writer](https://github.com/SplinterGU/BennuGD/blob/d49f71891f38db9bbf08c0f6f0002007f564a03c/core/bgdc/src/dcbw.c), [BennuGD2 writer](https://github.com/SplinterGU/BennuGD2/blob/f09151a0dbe27bfa5b8ec4f44110cb283883d7a2/core/bgdc/dcbw.c), and [BennuGD3 writer](https://github.com/SplinterGU/BennuGD3/blob/87c3ae2e2983ff15af737e6721783f61ce52cabb/bgdapps/bgdc/dcbw.c).
- DIV 1 for DOS uses an 8,819-byte `MZ` stub with `DIV\0` at offset `0x1c`. Verified with [The Castle of Dr. Malvado](https://www.dosgamesarchive.com/file/the-castle-of-dr-malvado/codm-box).
- DIV 2 for DOS uses a 602-byte `MZ` stub with `DIV32RUN.DLL` at offset `0x21f`. Verified with the [compiler stub](https://github.com/vii1/DIV/blob/3692483012cbdf9c85b2f93f2ae6a35ac4dd193e/src/div/div_stub.h) and [Crown](https://www.dosgamesarchive.com/file/crown/crown1).
- DIV DX packages contain a runtime, a game executable, optional data, and a ten-byte trailer with two little-endian lengths and `DX`. Detection checks the lengths and the embedded DIV 2 DOS stub. For releases with separate bytecode, pass the native executable and keep its same-named `.dat` or `.DAT` in the same directory. Detection checks the runtime banner and the companion's DIV DOS stub. Verified with the [Columns OpenPandora release](https://github.com/MikeDX/div-columns/releases/tag/v1.0.0-beta). See the [DIV DX packer](https://github.com/DIVGAMES/DIV-Games-Studio/blob/6ce89c5e67dd21de984651013a2e0903f79b638a/src/divpack.c) and [runtime](https://github.com/DIVGAMES/DIV-Games-Studio/blob/6ce89c5e67dd21de984651013a2e0903f79b638a/src/runtime/i.c#L2060).
- On macOS and Linux, UPX-packed DIV DX runtimes with separate bytecode require `upx` on `PATH`. The reader checks the companion `.dat`, then unpacks a temporary copy to inspect the runtime banner. Verified with `columns.opk` from the [Columns OpenDingux release](https://github.com/MikeDX/div-columns/releases/tag/v1.0.0-beta).
- Gemix 0.7.5 GBC files start with a program name, length-prefixed source names, and a module list beginning with `GMX_mod_stdmain` in the tested outputs. In the older Windows EXE format, the last four bytes give the file offset of the bytecode immediately after the PE sections. The reader also checks for Gemix runtime strings. See the [Gemix compiler kit](https://github.com/DoZ1984/gemix-learning/blob/HEAD/linux.zip) and [Rikep executable](https://github.com/riseven/rikep/blob/d6d944d5f9ac114b3d96f6cdb1c500f030da5663/rikep.exe).
- DIV Go detection looks for generated process code. HTML must also load the DIV Go runtime and start the generated app. See the [compiled example](https://www.divgo.net/c-fb096e12) and [integration documentation](https://www.divgo.net/secciones/en/componentes.php).
