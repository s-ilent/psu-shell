# D23 — controller fusion regression gate

Tested revision: `80495db937f50db8942316ff134c73c1df0bfd21` (D21 + D22). Native reference: supplied AOTI offline PsuIlluminusOff.exe SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`. Clang 17.0.0, Linux host. No Windows process or SDL hardware was exercised.

The private Git clone is unavailable in the test runtime; individual source files were retrieved through GitHub and copied into a local test tree. All 19 local source/test/script Git blob IDs below match the tested revision. The real transport, profile parser, INI adapter and fused owner were compiled together. Test steps of test_modern_controller.py were executed individually rather than invoking the complete wrapper.

## Results

| Gate | Result |
|---|---|
| mc_host | PASS: 65,536 axis values, eight native vtable range calls, bounds, effect failure, legacy virtual slots, focus/reconnect and release |
| ca_host | PASS: 16 action masks, Start/L3/R3, 65,536 axis values, neutral rearm and edges |
| ca_lifecycle | PASS: native fallback, actual profile parser, fused overlap, serial/GUID inheritance, new-ID reconnect, rumble routing, canaries and cleanup |
| ca_fusion | PASS: 10,000 randomized full-read comparisons, three contributors, hotplug, allocation/open failures, polling counts, focus, lease cancellation, recency, slow motion, jitter and tie |
| mc_slots | PASS: 64 failed-open masks, retry wrap, immediate detach, stable slots, list failure |
| mc_startup | PASS: Unicode root path, success, six failure paths, one diagnostic per init |
| ca_x86, mc_x86, profiles_x86 | PASS: actual repository source compiled as Intel i386 COFF |
| native source/evidence consistency | PASS: 28 read-only guard spans equal checked JSON |
| native executable comparison | PASS: 28 guards and 5 original CALL sites, 33 spans total |
| test_sdl_package.py | PASS: root staging, idempotence, conflict and x64 rejection, valid ZIP, 10 invalid ZIP cases |

## Reproduce

From a complete checkout of the tested revision:

```sh
python test_modern_controller.py /path/to/PsuIlluminusOff.exe
```

Executed host commands:

```sh
for test in mc_host ca_host ca_lifecycle ca_fusion mc_slots mc_startup; do
    clang -O1 -g -fsanitize=address,undefined tests/$test.c -o /tmp/$test
    /tmp/$test
done
for test in ca_x86 mc_x86 profiles_x86; do
    clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl tests/$test.c /Fo/tmp/$test.obj
done
python test_sdl_package.py
```

Guard consistency checked from the exact GitHub source/evidence blobs, followed by PE section/RVA lookup on the supplied original executable for all 33 spans. The object inspection of ca_x86 showed only the expected Win32 imports, `__fltused`, `ca_allocate`, `ca_release`, `input_has_focus` undefined; no new CRT helper references.

## Hash-matched files

```
326028aa45a18c8e6c599412b2d0972937c93643 core/controller_actions.h
9d34d8adcc149334661fb3f327dd02e6e088cce0 core/controller_profiles.h
be01912cf6d1be523bfd08d258ae62801ab81238 core/controller_rumble.h
0ed7b20bd9a66fc11c3233b6f3db72caf0a4358c core/ini_reader.h
2b6c6a28332957755e18d62c465ff04a378cb51d modules/controller_direct.inc
dac41948216dbb6bcac505a3edb9c059f918ad4f modules/controller_slots.inc
9ff01d60193606ac07ef2e9b9d649915970b181d modules/modern_controller.inc
8017d10e5b56057b61ceac9770ce7062bd7e378a tests/ca_fusion.c
b04d35d416d83f615bcba42050e5050de7cdaec7 tests/ca_host.c
30bc6b67e274654181dc6f44c27493b16f4a75b6 tests/ca_lifecycle.c
cb8bf28ebd26bdf278e735ed1a850751a43eb98d tests/ca_x86.c
d8e06bf1e223d33a9d2acfc29ae6eea3dfe74722 tests/mc_host.c
25445e824d4831cd382087dc18bda40fd69cff48 tests/mc_slots.c
f6db1557bde083578028a4bb893f8f5e0aa17e43 tests/mc_startup.c
3533031b9014768da6fbb008f0eb61310c12f2b7 tests/mc_x86.c
8fb5400fb9b4297c6c3e7e5091c0e2b19b09add0 tests/profiles_x86.c
3df2afa2a2f28ec2286e2d21ba4e234044ee179d third_party/inih/psu_memory.inc
fa514c7a472fdd75c779a055aea8c6bf047d674d prepare-sdl-runtime.py
4b938c47721152cdc51837a841be489c7a674597 test_sdl_package.py
```

GitHub-side inputs to guard consistency:
`fe35a8023c993ec5f16b47125fb137fc3fc0c9e8 features/input_install.inc`;
`4b715a29989152cd48dd9e27a6ddffde1ff5b349 evidence/input-direct-aoti-offline.json`.

## Remaining gates

Full proxy and settings app link, full framework and combined mapped-image transaction gates, final combined release using genuine pinned SDL runtime, physical Windows SDL gameplay. The packaging test uses generated PE/ZIP fixtures, not a real DLL. No standalone test package and no runtime changes in D23. Do not confuse native byte checks with live execution. Fusion is default; no exclusive-device selection. Track E owns integration and combined release.
