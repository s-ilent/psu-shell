PSU Track H - Audio backend comparison H3
=========================================
Standalone Windows x86 diagnostics. No game patch or third-party DLLs bundled.
Run in a fresh folder OUTSIDE the PSU installation.

First: open PowerShell in the extracted folder and run:
  .\PSUAudioAdapterTest.exe
  .\PSUAudioProbe.exe --stress > stock.txt
  .\PSUAudioProbe.exe --modern-speakers --stress > stock-modern.txt
The adapter test must report 21 x86 adapter calls PASS (exit 0). This tests
mock COM calls, not the actual game. The probe retains the primary buffer
throughout, tests 16 flag combinations, and checks playback cursor motion.
--stress adds a silent 32-buffer pressure test and a three-second looping
buffer refill diagnostic. Pressure/refill results are diagnostic, not a
pass/fail guarantee of real-game audio or glitch-free streaming.
Optional audible test: .\PSUAudioProbe.exe --listen
Start with comfortable low listening volume. Source sequence is
-X, +X, -Z, +Y, +Z. Record listening observations and active output layout.
Keep the probe window focused during cursor tests.

For DSOAL or IndirectSound, make separate fresh test folders outside PSU.
Copy PSUAudioProbe.exe into each, along with ONLY the matching x86 wrapper
and its upstream files/notice. Never replace Windows DLLs or an existing
user wrapper. See upstream downloads:
  https://github.com/kcat/dsoal/releases/tag/latest-master
  https://www.indirectsound.com/downloads.html
Previously examined metadata: DSOAL r699-7ce0fbd4 + OpenAL Soft
r11190-95095b69, ZIP SHA256
bd4559f71bdae424512942e638bd93aad5c5bf85feac70dc9b1c975e0ddb6d22.
This rolling tag can change. Record actual versions and hashes of the x86
local dsound.dll and (for DSOAL) matching dsoal-aldrv.dll. IndirectSound v0.20.
From each wrapper folder:
  Get-FileHash .\dsound.dll -Algorithm SHA256
  .\PSUAudioProbe.exe --local --stress > backend.txt
  .\PSUAudioProbe.exe --local --modern-speakers --stress > backend-modern.txt
  .\PSUAudioProbe.exe --local --listen
For DSOAL also hash dsoal-aldrv.dll and optionally set DSOAL_LOGLEVEL=3 and
DSOAL_LOGFILE to a temporary log in that folder before the tests.
Return adapter result, six probe logs, hashes, optional listening notes.

Exit codes: probe 0 = required default-mode API/readback/cursor checks pass;
1 = required failure; 2 = loading, export, usage or window failure. Stress
counts, non-default flag cases and primary format negotiation are separate
observations. Requested/reported primary format does not prove actual output
layout, HRTF, latency, or game compatibility. The backend DLL itself may
read its own configuration or create logs; the probe changes no global
settings and does not modify the game. No backend has yet passed Windows tests.
