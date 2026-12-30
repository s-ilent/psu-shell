#!/usr/bin/env python3
"""Stage the pinned app-local x86 SDL3 runtime and verify the final test ZIP."""
import argparse
import hashlib
import struct
import zipfile
from pathlib import Path

VERSION = "3.4.22"
ARCHIVE_SHA = "e6b549abf20568a9c841fe75bc8a44452620ce1d464707de344a9a7de1d9828b"
URL = f"https://github.com/libsdl-org/SDL/releases/download/release-{VERSION}/SDL3-{VERSION}-win32-x86.zip"


def runtime_files(archive):
    if hashlib.sha256(archive.read_bytes()).hexdigest() != ARCHIVE_SHA:
        raise ValueError("SDL3 archive checksum mismatch; expected " + ARCHIVE_SHA)
    with zipfile.ZipFile(archive) as z:
        def get(names):
            matches = [i for i in z.infolist() if not i.is_dir() and Path(i.filename).name.lower() in names]
            if len(matches) != 1:
                raise ValueError("Missing or ambiguous SDL3 archive member: " + str(names))
            return z.read(matches[0])
        dll = get({"sdl3.dll"})
        license_data = get({"license.txt", "license", "copying.txt"})
    if len(dll) < 64 or dll[:2] != b"MZ":
        raise ValueError("SDL3 not MZ")
    pe = struct.unpack_from("<I", dll, 60)[0]
    if pe + 26 > len(dll) or dll[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", dll, pe+4)[0] != 0x14c or struct.unpack_from("<H", dll, pe+24)[0] != 0x10b:
        raise ValueError("SDL3 must be x86 PE32")
    if not license_data.strip():
        raise ValueError("SDL3 license is empty")
    return {"SDL3.dll": dll, "SDL3-LICENSE.txt": license_data}


def stage(archive, destination):
    files = runtime_files(archive)
    if not destination.is_dir():
        raise ValueError("destination must be an existing package directory")
    for name, data in files.items():
        out = destination / name
        if out.exists() and out.read_bytes() != data:
            raise ValueError("refusing to replace different dependency: " + str(out))
    for name, data in files.items():
        (destination / name).write_bytes(data)
    print("SDL3 " + VERSION + " x86 staged; DLL SHA-256 " + hashlib.sha256(files["SDL3.dll"]).hexdigest())


def verify_package(archive, package):
    """Verify the actual distributed ZIP, not just the staging directory."""
    expected = runtime_files(archive)
    required = {"dinput8.dll", "psu-fix.ini", *expected}
    with zipfile.ZipFile(package) as z:
        seen = set()
        roots = {}
        for member in z.infolist():
            # ZIP paths are POSIX; Windows extracts case-insensitively.
            path = member.filename.replace("\\", "/").rstrip("/")
            parts = path.split("/")
            key = path.casefold()
            if not path or any(p in {"", ".", ".."} or ":" in p for p in parts):
                raise ValueError("Invalid package path: " + member.filename)
            if key in seen:
                raise ValueError("Duplicate package path: " + member.filename)
            seen.add(key)
            if "psu-deps" in key.split("/"):
                raise ValueError("Obsolete psu-deps directory in package")
            if member.is_dir():
                continue
            base = parts[-1].casefold()
            if base in {n.casefold() for n in required} and len(parts) != 1:
                raise ValueError("Required file must occur only at ZIP root: " + member.filename)
            if len(parts) == 1:
                roots[base] = member
        for name in required:
            if name.casefold() not in roots:
                raise ValueError("Missing root package file: " + name)
        for name, data in expected.items():
            member = roots[name.casefold()]
            if member.file_size != len(data) or z.read(member) != data:
                raise ValueError("Packaged dependency differs from pinned archive: " + name)
    print("Package verified: root x86 SDL3.dll and license match pinned runtime")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, epilog="Upstream: " + URL)
    p.add_argument("archive", type=Path)
    p.add_argument("destination", type=Path, nargs="?")
    p.add_argument("--verify-package", type=Path, metavar="ZIP")
    a = p.parse_args()
    if (a.destination is None) == (a.verify_package is None):
        p.error("provide a staging directory or --verify-package ZIP, not both")
    if a.verify_package is not None:
        verify_package(a.archive, a.verify_package)
    else:
        stage(a.archive, a.destination)
