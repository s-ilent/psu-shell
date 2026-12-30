#!/usr/bin/env python3
"""Exact-checkout post-processing host acceptance. No game/ROM data required.
Pass --exe only on a local machine with the admitted original executable.
Failures are accumulated so one stale fixture does not hide later failures.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--exe", type=Path)
args = parser.parse_args()
results = []
env = dict(os.environ, ASAN_OPTIONS="halt_on_error=1", UBSAN_OPTIONS="halt_on_error=1")

def run(name, command):
    print(f"::group::{name}", flush=True)
    completed = subprocess.run(command, cwd=ROOT, env=env)
    results.append((name, completed.returncode))
    print("::endgroup::", flush=True)

def parity():
    for name in ("bloom", "dof"):
        path = ROOT / "graphics/modules" / (name + "_source.inc")
        actual = "".join(json.loads(s.rstrip(";")) for s in path.read_text().splitlines()[2:])
        expected = (ROOT / "graphics/shaders/post" / (name + ".hlsl")).read_text()
        if actual != expected:
            raise ValueError(f"{name}: embedded HLSL differs from canonical source")
    if (ROOT / "graphics/research/dof-filter-core/dof.hlsl").read_text() != (ROOT / "graphics/shaders/post/dof.hlsl").read_text():
        raise ValueError("DoF research shader differs from runtime source")

try:
    parity()
    results.append(("embedded shader parity", 0))
except (OSError, ValueError) as exc:
    print(exc)
    results.append(("embedded shader parity", 1))

with tempfile.TemporaryDirectory() as directory:
    for path in (
        "graphics/tests/post_boundary_test.c",
        "graphics/tests/post_workspace_test.c",
        "graphics/tests/post_lifetime_test.c",
        "graphics/tests/post_graph_lifetime_test.c",
        "graphics/tests/post_preview_lifetime_test.c",
        "graphics/tests/dof_fold_test.c",
        "graphics/tests/dof_fold_image_test.c",
        "graphics/tests/dof_boundary_test.c",
        "graphics/tests/bloom_optical_plan_test.c",
        "graphics/research/dof-filter-core/test_plan.c",
        "graphics/tests/dof_live_mock.c",
        "graphics/tests/dxvk_depth_snapshot_mock.c",
        "graphics/tests/stage_timing_test.c",
        "graphics/tests/geometry_batch_test.c",
        "graphics/tests/forward_texture_test.c",
        "graphics/tests/forward_restore_reserve_test.c",
    ):
        exe = str(Path(directory) / (Path(path).stem + ".out"))
        before = len(results)
        run(path + " compile", ["clang", "-std=c11", "-D_GNU_SOURCE", "-O1", "-g",
            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
            "-I.", "-Igraphics/modules", path, "-lm", "-o", exe])
        if results[before][1] == 0:
            run(path + " execute", [exe])

for path in (
    "graphics/test_bloom.py",
    "graphics/tests/test_post_filter_reference.py",
    "graphics/tests/test_linear_optics.py",
    "graphics/test_bloom_plan.py",
    "graphics/test_bloom_live.py",
    "graphics/test_scene_msaa.py",
    "graphics/tests/test_soft_depth.py",
    "tests/test_dof_startup.py",
    "tests/test_graphics_live.py",
    "tests/test_debug_contract.py",
    "tests/test_debug_controls.py",
    "tests/test_debug_workspace.py",
    "tests/test_imgui_panel.py",
    "tests/test_framework.py",
):
    run(path, [sys.executable, path])

if args.exe:
    run("graphics site admission (original executable)", [sys.executable, "graphics/test_graphics_sites.py", str(args.exe.resolve())])
    run("framework mapped executable", [sys.executable, "tests/test_framework.py", "--exe", str(args.exe.resolve())])
else:
    print("SKIP: original executable site/mapped-image admission (no --exe)")
print("\nPost-processing acceptance summary:")
for name, code in results:
    print(f"{'PASS' if code == 0 else 'FAIL'} {name}")
sys.exit(int(any(code for _, code in results)))
