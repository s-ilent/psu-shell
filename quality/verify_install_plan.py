"""Mandatory proxy-build gate. Uses the real strict installer on a private PE
copy, not the degraded runtime recovery path. No native code is executed.
Never store proprietary reference binaries in the repository.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    offline = Path(os.environ.get("PSU_PLAN_EXE", str(ROOT / "PsuIlluminusOff.exe")))
    if not offline.is_file():
        raise SystemExit("INSTALL PLAN GATE: set PSU_PLAN_EXE to the local AOTI Offline reference executable. No proxy build was authorised.")
    psuc = os.environ.get("PSU_PLAN_PSUC_EXE")
    if psuc and not Path(psuc).is_file():
        raise SystemExit("INSTALL PLAN GATE: PSU_PLAN_PSUC_EXE does not exist.")
    compiler = os.environ.get("PSU_HOST_CC", "clang" if os.name == "nt" else "cc")
    flags = ["-m64"] if os.name == "nt" else []
    print("INSTALL PLAN GATE: strict combined AOTI plans", flush=True)
    subprocess.run([sys.executable, str(ROOT / "tests/test_framework.py"), "--build-gate",
                    "--exe", str(offline.resolve())], cwd=ROOT, check=True)
    host_fixtures(psuc, compiler, flags)
    print("INSTALL PLAN GATE PASS (PSUC " + ("actual reference" if psuc else "synthetic signature fixture only") + ")", flush=True)


def host_fixtures(psuc, compiler, flags):
    with tempfile.TemporaryDirectory() as d:
        executable = Path(d) / ("profile.exe" if os.name == "nt" else "profile")
        subprocess.run([compiler, *flags, "-O2", "-w", "-DPSU_PRESENT_PRECISION=1",
                        str(ROOT / "tests/profile_install_host.c"), "-o", str(executable)], cwd=ROOT, check=True)
        subprocess.run([str(executable), "--failure-fixture"], cwd=ROOT, check=True)
        subprocess.run([str(executable), "--gate-psuc", str(Path(psuc).resolve()) if psuc else "--synthetic-clementine"],
                       cwd=ROOT, check=True)
def host_only():
    compiler = os.environ.get("PSU_HOST_CC", "clang" if os.name == "nt" else "cc")
    flags = ["-m64"] if os.name == "nt" else []
    subprocess.run([sys.executable, str(ROOT / "tests/test_framework.py")], cwd=ROOT, check=True)
    host_fixtures(None, compiler, flags)
    print("HOST FIXTURES PASS — no actual executable validation; NOT a build acceptance receipt", flush=True)


if __name__ == "__main__":
    if sys.argv[1:] == ["--host-only"]:
        host_only()
    elif not sys.argv[1:]:
        main()
    else:
        raise SystemExit("Usage: verify_install_plan.py [--host-only]")
