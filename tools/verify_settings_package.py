#!/usr/bin/env python3
"""Check that a combined release contains the exact validated Settings App."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import zipfile


SETTINGS_NAME = "psusettings.exe"
SELF_TEST_NAME = "test_settings_win32.exe"


def verify_package(package, built_exe):
    """Check archive placement and bytes; the CLI first validates the build's PE."""
    expected = built_exe.read_bytes()
    if not expected:
        raise ValueError("Built Settings App is empty")
    with zipfile.ZipFile(package) as z:
        matches = []
        for member in z.infolist():
            path = member.filename.replace("\\", "/").rstrip("/")
            parts = path.split("/")
            name = parts[-1].casefold()
            if name == SELF_TEST_NAME:
                raise ValueError("Do not ship the Windows settings self-test: " + member.filename)
            if name != SETTINGS_NAME:
                continue
            if len(parts) != 1 or member.is_dir() or member.filename != path:
                raise ValueError("Settings App must be a file at ZIP root: " + member.filename)
            matches.append(member)
        if len(matches) != 1:
            raise ValueError(f"Expected exactly one root PSUSettings.exe; found {len(matches)}")
        member = matches[0]
        if member.file_size != len(expected) or z.read(member) != expected:
            raise ValueError("Packaged PSUSettings.exe differs from the validated build")
    print("Package Settings App matches validated build; SHA-256 " + hashlib.sha256(expected).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("built_exe", type=Path, help="PSUSettings.exe from the same release build")
    args = parser.parse_args()
    # Keep the existing x86 GUI/entry/RCDATA schema gate authoritative.
    subprocess.run([sys.executable, str(Path(__file__).with_name("verify_settings_binary.py")),
                    str(args.built_exe)], check=True)
    verify_package(args.package, args.built_exe)


if __name__ == "__main__":
    main()
