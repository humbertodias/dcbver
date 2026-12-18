import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / ("dcbver.exe" if os.name == "nt" else "dcbver")
SAMPLE_PATH = os.environ.get("DCBVER_TEST_SAMPLES")
SAMPLES = Path(SAMPLE_PATH) if SAMPLE_PATH else ROOT / "tests" / "samples"

BENNU_BANNER = b"Bennu Game Development Interpreter\n"
PIXTUDIO_BANNER = b"Pixtudio comes with ABSOLUTELY NO WARRANTY;"
DIV_DX_BANNER = b"DIV2015 Run time library - version 2.02a\n"
ELF = b"\x7fELF"


def run_cli(*args):
    return subprocess.run([PROGRAM, *args], capture_output=True, text=True, timeout=20)


def dcb(version, signature=b"dcb", width=4):
    return signature + b"\r\n\x1f\0\0" + version.to_bytes(width, "little")


def bytecode_output(version, engine, file_format="DCB", embedded=False):
    header = f"EXE\nbytecode: {file_format}" if embedded else file_format
    return f"{header}\nversion: {version >> 8}.{version & 0xff:02d}  (0x{version:04X})\nengine: {engine}\n"


def dos_game(version):
    if version == 1:
        data = bytearray(8820)
        data[:6] = b"MZ\x73\0\x12\0"
        data[28:32] = b"DIV\0"
    else:
        data = bytearray(643)
        data[:6] = b"MZ\x6a\0\x02\0"
        data[543:556] = b"DIV32RUN.DLL\0"
    return bytes(data)


class DetectorTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.directory = Path(temp.name)

    def write(self, name, content):
        path = self.directory / name
        path.write_bytes(content)
        return path

    def check(self, path, expected):
        result = run_cli(path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, expected)
        self.assertEqual(result.stderr, "")

    def check_unrecognized(self, path):
        result = run_cli(path)
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertIn("file format not recognized", result.stderr)

    def test_standalone_bytecode(self):
        cases = [
            (b"dcb", version, 4, "Fenix") for version in range(0, 0x0700, 0x0100)
        ] + [
            (b"dcb", 0x0700, 4, "BennuGD"),
            (b"dcl", 0x0710, 4, "BennuGD or PixTudio"),
            (b"dcb", 0x0800, 4, "PixTudio"),
            (b"dcb", 0x0800, 8, "PixTudio or BennuGD2"),
            (b"dcb", 0x0801, 8, "BennuGD2"),
            (b"dcl", 0x0801, 8, "BennuGD2"),
            (b"dc3", 0x0801, 8, "BennuGD3"),
            (b"dl3", 0x0801, 8, "BennuGD3"),
            (b"dcb", 0x0801, 4, "Unknown"),
            (b"dc3", 0x0802, 8, "Unknown"),
        ]
        for signature, version, width, engine in cases:
            with self.subTest(signature=signature, version=hex(version), width=width):
                path = self.write("game", dcb(version, signature, width))
                self.check(path, bytecode_output(version, engine, signature.decode().upper()))

    def test_embedded_bytecode(self):
        ambiguous = "BennuGD or PixTudio"
        cases = [
            (b"dcb", 0x0710, 4, BENNU_BANNER, PIXTUDIO_BANNER, "BennuGD"),
            (b"dcb", 0x0710, 4, PIXTUDIO_BANNER, BENNU_BANNER, "PixTudio"),
            (b"dcb", 0x0710, 4, BENNU_BANNER + PIXTUDIO_BANNER, b"", ambiguous),
            (b"dcb", 0x0710, 4, b"", BENNU_BANNER + PIXTUDIO_BANNER, ambiguous),
            (b"dcb", 0x0800, 8, b"", b"", "BennuGD2"),
            (b"dc3", 0x0801, 8, b"", b"", "BennuGD3"),
        ]
        for signature, version, width, banner, payload, engine in cases:
            with self.subTest(signature=signature, version=hex(version), engine=engine):
                runtime = ELF + banner
                trailer = signature.upper() + b" Stub\x1a\r\n\0"
                exe = runtime + dcb(version, signature, width) + payload
                exe += trailer + len(runtime).to_bytes(width, "little")
                path = self.write("game.exe", exe)
                self.check(path, bytecode_output(version, engine, signature.decode().upper(), embedded=True))

        bad_offset = ELF + dcb(0x0710) + b"DCB Stub\x1a\r\n\0" + b"\xff" * 4
        self.check_unrecognized(self.write("bad.exe", bad_offset))

    def test_div_executables(self):
        div1, div2 = dos_game(1), dos_game(2)
        self.check(self.write("div1.exe", div1), "EXE\nengine: DIV 1\n")
        self.check(self.write("div2.exe", div2), "EXE\nengine: DIV 2\n")

        packed = ELF + div2 + struct.pack("<II2s", len(div2), 0, b"DX")
        self.check(self.write("packed.exe", packed), "EXE\nengine: DIV DX\n")
        self.check_unrecognized(self.write("broken.exe", packed[:-3] + b"DX"))

        runtime = self.write("game.EXE", ELF + DIV_DX_BANNER)
        self.check_unrecognized(runtime)
        self.write("game.DAT", div1)
        self.check_unrecognized(runtime)
        self.write("game.DAT", div2)
        self.check(runtime, "EXE\nengine: DIV DX\n")
        self.check_unrecognized(self.write("game.EXE", ELF + b"not a DIV runtime"))

    def test_gemix(self):
        gbc = b"hello\0" + struct.pack("<II", 1, 5) + b"hello"
        gbc += struct.pack("<II", 1, 15) + b"GMX_mod_stdmain\0"
        self.check(self.write("game.gbc", gbc), "GBC\nengine: Gemix\n")
        self.check_unrecognized(self.write("bad.gbc", gbc[:-1]))

        runtime = bytearray(768)
        runtime[:2] = b"MZ"
        struct.pack_into("<I", runtime, 0x3C, 64)
        runtime[64:68] = b"PE\0\0"
        struct.pack_into("<H", runtime, 70, 1)
        struct.pack_into("<H", runtime, 84, 224)
        struct.pack_into("<II", runtime, 64 + 24 + 224 + 16, 256, 512)
        markers = b"GemixApp\0Erroneous bytecode format\0"
        runtime[512:512 + len(markers)] = markers
        exe = runtime + gbc + struct.pack("<I", len(runtime))
        self.check(self.write("gemix.exe", exe), "EXE\nengine: Gemix\n")
        self.check_unrecognized(self.write("bad.exe", exe[:-4] + b"\xff" * 4))

    def test_div_go(self):
        script = b"this.process = {}; DivGO.functions.process(DivGO_padre);"
        self.check(self.write("game.js", script), "JS\nengine: DIV Go\n")
        html = b'<script src="divGO-min.js"></script><script>' + script
        self.check(self.write("game.html", html + b"DivGO.app.start();</script>"),
                   "HTML\nengine: DIV Go\n")
        self.check_unrecognized(self.write("bad.html", html + b"</script>"))

    def test_cli_headers(self):
        headers = run_cli("--headers")
        self.assertEqual(headers.returncode, 0, headers.stderr)
        self.assertIn("DCB version", headers.stdout)
        self.assertIn("DIV DX", headers.stdout)
        sample = self.write("game.dcb", dcb(0x0100))
        expected = headers.stdout + "\n" + bytecode_output(0x0100, "Fenix")
        for args in (("--headers", sample), (sample, "--headers")):
            with self.subTest(args=args):
                result = run_cli(*args)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout, expected)
        self.assertIn("--headers FILE", run_cli("--help").stdout)

    def require_samples(self):
        if not SAMPLE_PATH and not SAMPLES.is_dir():
            self.skipTest("local samples unavailable (set TEST_SAMPLES)")
        self.assertTrue(SAMPLES.is_dir(), f"sample directory not found: {SAMPLES}")

    def test_real_samples(self):
        self.require_samples()
        cases = {
            f"fenix-{version:04x}.dcb": bytecode_output(version, "Fenix")
            for version in (0x0000, 0x0100, 0x0300, 0x0400, 0x0500, 0x0600)
        }
        cases.update({
            "animatch.dcb": bytecode_output(0x0200, "Fenix"),
            "pixtudio.dcb": bytecode_output(0x0800, "PixTudio"),
            "dorait2.exe": "EXE\nengine: DIV 1\n",
            "pacoman.exe": "EXE\nengine: DIV 2\n",
            "columns-local-dx": "EXE\nengine: DIV DX\n",
            "openpandora/columns": "EXE\nengine: DIV DX\n",
            "openpandora/columns.dat": "EXE\nengine: DIV 2\n",
            "rikep.exe": "EXE\nengine: Gemix\n",
            "gemix.gbc": "GBC\nengine: Gemix\n",
            "divgo.html": "HTML\nengine: DIV Go\n",
        })
        for filename, expected in cases.items():
            with self.subTest(filename=filename):
                path = SAMPLES / filename
                self.assertTrue(path.is_file(), f"sample not found: {path}")
                self.check(path, expected)

    def test_real_upx_sample(self):
        self.require_samples()
        runtime = SAMPLES / "opendingux" / "columns"
        for path in (runtime, runtime.with_suffix(".dat")):
            self.assertTrue(path.is_file(), f"sample not found: {path}")
        self.check(runtime.with_suffix(".dat"), "EXE\nengine: DIV 2\n")
        if os.name == "nt" or shutil.which("upx") is None:
            self.skipTest("packed runtime test requires upx on macOS or Linux")
        self.check(runtime, "EXE\nengine: DIV DX\n")


if __name__ == "__main__":
    unittest.main(verbosity=2)
