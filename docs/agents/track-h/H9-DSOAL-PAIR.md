# H9.2 — matched DSOAL pair supplied and staged

The maintainer supplied the actual DSOAL.zip. It matches the H9 pin exactly: 4,958,983 bytes, SHA256 bd4559f71bdae424512942e638bd93aad5c5bf85feac70dc9b1c975e0ddb6d22. Both nested ZIP variants stage successfully with the existing tool; the Win32 DLLs are byte-identical between variants. Embedded version files match the source commits recorded in H9. Do not substitute the separate OpenAL Soft 1.25.2 driver for this first matched-pair acceptance.

| Member (Win32) | Bytes | SHA256 |
|---|---:|---|
| dsound.dll | 520192 | 9efc210663f22a09a9733f86df53d0dd76950a12de7524848197c2c5682db317 |
| dsoal-aldrv.dll | 1815552 | cf927dc19029c10edba3e30dcb9bcc4c8d4d7bdeb5e520f4771fc95185813dbc |
| headphones alsoft.ini | 74 | 7e1769e20c5b2a50e7ec98bfdb7640b29327c1c6114e77153354060790749e1b |
| speakers alsoft.ini | 29923 | 8178efe3b359325a9230496982e64c4add84a8579a0b1b7b2ef989d944db29ae |

Both DLLs are PE32/i386. Actual wrapper has 13 named exports, including DirectSoundCreate8 ordinal 11. Actual matched driver has 176 named exports, all 20 ALC imports required by pinned DSOAL source and all 75 direct-context lookup name strings, ALC_EXT_direct_context and ALC_SOFT_HRTF strings. These are static checks, not successful runtime proc lookups. Actual PE import census independently agrees with objdump: both import MSVCP140.dll and VCRUNTIME140.dll, driver additionally imports MSVCP140_ATOMIC_WAIT.dll, both use UCRT API sets; remaining direct imports are Windows components. Require a compatible installed x86 Visual C++ runtime. Do not bundle arbitrary runtime DLLs, modify system DLLs or claim that the archive alone resolves dependencies. The separate stable AL driver avoids these extra MSVC imports itself, but DSOAL still requires them.

## Spatial translation

Pinned upstream [buffer.cpp](https://github.com/kcat/dsoal/blob/7ce0fbd4a2f40a8417af0a1e418b44e0c29c7bdf/src/buffer.cpp) maps enabled DS3D position updates and initialization to OpenAL (X,Y,-Z), retaining vertical position; mode NORMAL uses non-relative source and spatialization when supported. Non-3D buffers use a separate panning path, disabled DS3D mode resets position and rolloff. [primarybuffer.cpp](https://github.com/kcat/dsoal/blob/7ce0fbd4a2f40a8417af0a1e418b44e0c29c7bdf/src/primarybuffer.cpp) applies the corresponding coordinate conversion to listener position/orientation. Do not add a second handedness conversion to H8. No evidence that HRTF can recover discarded elevation without H8. Actual output/voice modes and HRTF status remain in-game gates.

## Game acceptance

PR #81 merged; main contains SpatialElevation=1 in test INI, speaker compatibility enabled, effects unity (no gain hooks). The user already has the upstream ZIP; no third-party binary redistribution or new test EXE here. Run:
```sh
python3 tools/audio/verify_dsoal_pair.py DSOAL.zip
python3 tools/audio/stage_dsoal.py DSOAL.zip /path/to/new-staging-dir --mode headphones
```
For headphones use DSOAL+HRTF/Win32 pair and its alsoft.ini, extracted from the nested DSOAL_r699.zip. Actual HRTF config sets channels=stereo, stereo-mode=headphones, stereo-encoding=hrtf under [general]. For speakers use DSOAL/Win32 pair and its unmodified sample config (all option values commented), allowing endpoint/default/user config selection. Retain upstream Documentation including licenses. In an otherwise clean test game directory with game stopped, place just the matching two DLLs and selected alsoft.ini beside PsuIlluminusOff.exe. Refuse to overwrite any preexisting wrapper or OpenAL config; keep existing files and use a separate game copy instead. No registry edits. No need for router, log.cmd, configuration EXE or Win64 files. On rollback remove only the three unchanged, newly added files (compare manifest hashes first) after exit. Existing psu-fix.ini remains the sole PSU config; alsoft.ini is the external backend's own config. No gain work. If redistributing a package, E must satisfy the applicable upstream licenses including corresponding source/build/relink obligations and HRTF data terms; this receipt does not establish distribution compliance.

One integrated gameplay test, not a separate diagnostic EXE: record backend module paths and DSOAL/OpenAL Soft log showing actual output mode, then compare same scene with elevation disabled/enabled on matched HRTF backend; preserve native music/UI, moving sources, loops, camera yaw, startup/exit and native/enhanced FPS. Check stock backend as baseline. DSOAL_LOGLEVEL=3 can be very verbose; use only bounded diagnostic run if necessary. AL extension queries, Windows loading, actual HRTF and surround, latency and audible height are not verified here.

Verification: actual matched-pair script `python3 tools/audio/verify_dsoal_pair.py DSOAL.zip` PASS, 2 real stages, synthetic 2 variants + 9 rejection cases re-passed, previous stable AL verifier re-passed, 27 spatial guard spans/455 mutations/rollback/conflict and 55 frame cases re-passed. Exact tested script blob 128b72426e2a9d0360467db309e9935ea8ebf256. No Windows execution.
