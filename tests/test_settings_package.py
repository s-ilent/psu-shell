"""Synthetic archive cases for the Settings App package identity gate."""
import _repo  # Shared tool import paths
import tempfile
import warnings
import zipfile
from pathlib import Path

from verify_settings_package import verify_package


def write_zip(path, entries):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", UserWarning)
        with zipfile.ZipFile(path, "w") as z:
            for name, content in entries:
                z.writestr(name, content)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        candidate = root / "PSUSettings.exe"
        package = root / "release.zip"
        # Byte identity fixture only; PE validation is the separate build gate.
        binary = b"MZ\x00\x01settings fixture"
        candidate.write_bytes(binary)
        other = [("dinput8.dll", b"proxy"), ("psu-fix.ini", b"config"),
                 ("SDL3.dll", b"runtime"), ("SDL3-LICENSE.txt", b"license")]
        valid = other + [("PSUSettings.exe", binary)]
        write_zip(package, valid)
        verify_package(package, candidate)
        write_zip(package, other + [("psusettings.EXE", binary)])
        verify_package(package, candidate)
        cases = [
            (other, "exactly one"),
            (valid + [("PSUSettings.exe", binary)], "exactly one"),
            (valid + [("psusettings.EXE", binary)], "exactly one"),
            (valid + [("old/PSUSettings.exe", binary)], "ZIP root"),
            (valid + [("old\\PSUSettings.exe", binary)], "ZIP root"),
            (other + [("PSUSettings.exe/", b"")], "ZIP root"),
            (other + [("../PSUSettings.exe", binary)], "ZIP root"),
            (other + [("PSUSettings.exe", binary[:-1] + b"X")], "differs"),
            (other + [("PSUSettings.exe", binary[:-1])], "differs"),
            (valid + [("test_settings_win32.exe", b"test")], "self-test"),
            (valid + [("tools/TEST_SETTINGS_WIN32.EXE", b"test")], "self-test"),
        ]
        for entries, message in cases:
            write_zip(package, entries)
            try:
                verify_package(package, candidate)
            except ValueError as e:
                assert message in str(e), str(e)
            else:
                raise AssertionError("Expected rejection: " + message)
        candidate.write_bytes(b"")
        try:
            verify_package(package, candidate)
        except ValueError as e:
            assert "empty" in str(e)
        else:
            raise AssertionError("Empty candidate accepted")
        print(f"Settings package: 2 valid ZIPs, {len(cases)} invalid ZIPs and empty build rejection PASS")


if __name__ == "__main__":
    main()
