# dcbver

A command-line tool that identifies game engines from bytecode, executables, and generated DIV Go HTML or JavaScript. It also reports DCB, DCL, DC3, and DL3 bytecode versions.

## Download

Get `dcbver` from [GitHub Releases](https://github.com/humbertodias/dcbversion/releases). Builds are available for Windows and Linux (x86-64 and ARM64) and macOS (Intel and Apple Silicon).

## Use

```sh
./dcbver path/to/game.dcb
./dcbver path/to/game.exe
./dcbver --headers
./dcbver --help
```

On Windows, use `dcbver.exe`. The [format detection reference](https://github.com/humbertodias/dcbversion/blob/main/docs/formats.md) explains supported signatures, bytecode versions, and companion files.

## Build and test

Run `make` with a C compiler and `make test` with Python 3. The default tests generate their own fixtures and run offline. Pushing a version tag such as `v1.0.0` starts the release workflow.

<details>
<summary>Run tests with local samples</summary>

Put the sample files in `tests/samples/` or run `make test TEST_SAMPLES=/path/to/samples`. Use the filenames in the [sample tests](https://github.com/humbertodias/dcbversion/blob/main/tests/test_detectors.py) and keep each Columns executable next to its `columns.dat`. Git ignores `tests/samples/`. The OpenDingux runtime check requires `upx` on `PATH` on macOS or Linux.

</details>
