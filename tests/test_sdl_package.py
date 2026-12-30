"""Exercise staging and final ZIP checks without redistributing SDL binaries."""
from _repo import ROOT as _REPO_ROOT
import hashlib
import importlib.util
import struct
import tempfile
import warnings
import zipfile
from pathlib import Path

spec = importlib.util.spec_from_file_location("sdl_stage", _REPO_ROOT / "tools/prepare-sdl-runtime.py")
sdl = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sdl)


def write_zip(path, entries):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", UserWarning)
        with zipfile.ZipFile(path, "w") as z:
            for name, data in entries:
                z.writestr(name, data)


def reject(action, message):
    try:
        action()
    except ValueError as e:
        assert message in str(e), str(e)
    else:
        raise AssertionError("Expected rejection: " + message)


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    archive = root / "fixture.zip"
    package = root / "package.zip"
    destination = root / "stage"
    destination.mkdir()
    # Minimal PE header fixture: tests architecture gate, not DLL execution.
    dll = bytearray(128)
    dll[:2] = b"MZ"
    struct.pack_into("<I", dll, 60, 64)
    dll[64:68] = b"PE\0\0"
    struct.pack_into("<H", dll, 68, 0x14c)
    struct.pack_into("<H", dll, 88, 0x10b)
    dll = bytes(dll)
    license_data = b"fixture license\n"
    write_zip(archive, [("upstream/SDL3.dll", dll), ("upstream/LICENSE.txt", license_data)])
    reject(lambda: sdl.stage(archive, destination), "checksum mismatch")
    # Only the fixture module instance is overridden, never production pinning.
    sdl.ARCHIVE_SHA = hashlib.sha256(archive.read_bytes()).hexdigest()
    sdl.stage(archive, destination)
    assert sorted(p.name for p in destination.iterdir()) == ["SDL3-LICENSE.txt", "SDL3.dll"]
    sdl.stage(archive, destination)
    (destination / "SDL3.dll").write_bytes(b"different")
    reject(lambda: sdl.stage(archive, destination), "refusing to replace")
    entries = [("dinput8.dll", b"proxy"), ("psu-fix.ini", b"[Features]\nModernControllers=1\n"), ("SDL3.dll", dll), ("SDL3-LICENSE.txt", license_data)]
    write_zip(package, entries)
    sdl.verify_package(archive, package)
    cases = [
        (entries[:2] + entries[3:], "Missing root package file: SDL3.dll"),
        (entries[:3], "Missing root package file: SDL3-LICENSE.txt"),
        (entries[1:], "Missing root package file: dinput8.dll"),
        (entries[:1] + entries[2:], "Missing root package file: psu-fix.ini"),
        (entries[:2] + [("psu-deps/SDL3.dll", dll)] + entries[3:], "Obsolete psu-deps"),
        (entries + [("other/SDL3.dll", dll)], "only at ZIP root"),
        (entries + [("sdl3.DLL", dll)], "Duplicate package path"),
        (entries[:2] + [("SDL3.dll", dll[:-1] + b"X")] + entries[3:], "differs from pinned archive"),
        (entries[:3] + [("SDL3-LICENSE.txt", b"wrong")], "differs from pinned archive"),
        (entries + [("../SDL3.dll", dll)], "Invalid package path"),
    ]
    for bad, message in cases:
        write_zip(package, bad)
        reject(lambda: sdl.verify_package(archive, package), message)
    bad_dll = bytearray(dll)
    struct.pack_into("<H", bad_dll, 68, 0x8664)
    write_zip(archive, [("SDL3.dll", bad_dll), ("LICENSE.txt", license_data)])
    sdl.ARCHIVE_SHA = hashlib.sha256(archive.read_bytes()).hexdigest()
    reject(lambda: sdl.stage(archive, destination), "x86 PE32")
    print(f"PASS: root staging, idempotence, conflicts, x64 rejection, final ZIP, {len(cases)} invalid packages")
