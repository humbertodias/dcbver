[![Release](https://github.com/humbertodias/dcbver/actions/workflows/release.yml/badge.svg)](https://github.com/humbertodias/dcbver/actions/workflows/release.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/dcbver)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/dcbver/total)

# dcbver

Identify game engines from DCB (Dynamically Compiled Binary) bytecode, executables, or DIV Go HTML and JavaScript. Get bytecode versions for DCB, DCL, DC3, and DL3 files.

## Install

<details>
<summary>Linux and macOS (Homebrew)</summary>

```sh
brew trust humbertodias/tap
brew install humbertodias/tap/dcbver
```

</details>

<details>
<summary>Windows (Scoop)</summary>

```powershell
scoop update
scoop install humbertodias/dcbver
```

</details>

[Download binaries](https://github.com/humbertodias/dcbver/releases) for Windows, Linux, or macOS (x86-64 and ARM64).

## Usage

```sh
dcbver path/to/game.dcb
dcbver path/to/game.exe
dcbver --headers
dcbver --help
```

See [supported formats and detection rules](docs/formats.md).

<details>
<summary>Build, test, and release</summary>

```sh
make       # Requires a C compiler
make test  # Requires Python 3
```

Tests run offline with generated fixtures. To start the release workflow, push a version tag such as `v1.0.0`.

</details>

<details>
<summary>Test with local samples</summary>

Place samples in `tests/samples/` (ignored by Git) and run `make test`, or specify another directory:

```sh
make test TEST_SAMPLES=/path/to/samples
```

Use the filenames in [test_detectors.py](tests/test_detectors.py). Keep each Columns executable next to its `columns.dat`. On macOS and Linux, the OpenDingux runtime check requires `upx` on `PATH`.

</details>
