# Native spatial audio and optional modern DirectSound backends

Reference: pinned AOTI offline SHA-256 in verify_settings_native.py. Continuation of [SETTINGS-AUDIO-LANGUAGE.md](SETTINGS-AUDIO-LANGUAGE.md). The original embedded middleware identifies itself in the binary as SNDF Ver.2.26b, build Jan 6 2006 14:15:33. All addresses are preferred-image VAs, not recovered symbolic names. This is static investigation, not a Windows audio capture or a replacement backend.

## Proven native API boundary

PE import directory 0xEAC028 identifies dsound.dll with one lookup entry (0x8000000B), ordinal 11, IAT 0x853064. This is DirectSoundCreate8, not the older DirectSoundCreate. Wine's export spec independently identifies ordinal 11 as DirectSoundCreate8: https://raw.githubusercontent.com/wine-mirror/wine/master/dlls/dsound/dsound.spec. Startup 0x760ED9 calls 0x774EA0 (no explicit arguments, AL status, plain RET), which calls thunk 0x7FFCB0 at 0x774EBE with NULL device GUID, output pointer 0xA711D0, NULL outer. The same root is passed to the existing audio systems. Shutdown 0x760FDD calls 0x7750C0, releasing and zeroing optional pointer 0xA711D8, primary buffer 0xA711D4 and root 0xA711D0. Do not introduce competing roots or hot-swap live COM objects. No EAX support asserted.

## Real DirectSound3D path, not just a capability flag

At 0x776346 a 28-byte SNDF initialization record is zeroed, including byte +0xC (object +0x5F0). At 0x7CD228..0x7CD231 that byte is copied to state +0xDA2. The default zero chooses the 3D descriptor contribution 0x100B0 in 0x7CF140. At 0x7CF230 the queried IID at 0x86C75C decodes to 279AFA86-4981-11CE-A521-0020AF0BE560 (IDirectSound3DBuffer), not an EAX property interface. The resulting pointer lives at state+0x48EC+0x2C*index. A null pointer sets the global +0xDA2 byte to 1. The descriptor then selects 0x100E0 (pan rather than 3D); at 0x7CF215 the nonzero flag also takes an error-return path even if CreateSoundBuffer succeeded. The enclosing callers' complete recovery/cleanup semantics still require tracing; do not patch the gate merely to force 3D. Separate 2D buffer storage exists at state+0x36F4+0x30*index.

Two real wrappers enter a critical section at state+0x9234, reject requests while the 3D gate is disabled, and search the 96-entry (0x60) bank by voice identity. Both return status in EAX and use plain RET (caller removes arguments):

| Wrapper | COM call | Verified caller |
|---|---|---|
| 0x7CFDF0 | 0x7CFEA4 slot +0x30 = IDirectSound3DBuffer::SetAllParameters | 0x776680 |
| 0x7CFED0 | 0x7CFFB0 slot +0x4C = IDirectSound3DBuffer::SetPosition | 0x7D0363 and 0x7D0929 |

At 0x7765E6..0x776680 the game builds a 64-byte DS3DBUFFER with computed XYZ, zero velocity, 360-degree inside/outside cones, zero outside-volume adjustment, min/max distance and normal mode; immediate apply (0). The game-side helper returns AL with RET 8 at 0x776692. 0x7D033D..0x7D0363 converts an angle into a unit-circle X/Z position (sine/cosine, Y=0), then calls SetPosition with immediate apply. 0x7CFF71 tests state+0xD97; if zero it substitutes (0,0,1). 0x7D0929 is a separate zero-position reset call. 0x7D3736..0x7D376D selects either a pan reset or SetAllParameters. This confirms genuine spatial source processing but also means some sound locations may already be computed relative to a fixed listener; do not promise arbitrary world-space elevation or new distance acoustics without tracing the game-side coordinate producer.

The 0x2C-stride voice bank initializes 96 entries (loop at 0x7CF09F) and shutdown 0x7CF0E0 releases the ordinary/3D interface pair across all 96 records (0x1080 bytes). That is an embedded bank capacity, not a measurement of simultaneous voices or a hardware limit. The 5-ms multimedia timer at 0x7CEEB7 calls timeSetEvent with delay 5, resolution 0, periodic flag 1, callback 0x7CEDE0, stored handle at state+0x9218. Callback calls 0x7CE5E0 and RET 0x14. Preserve the audio scheduler independently of render and simulation FPS.

A bounded whole-file byte search found no literal IDirectSound3DListener IID, IKsPropertySet IID or six EAX1/2/3 listener/buffer GUIDs. This is negative evidence only, not proof no code can synthesize GUIDs or load more middleware dynamically. EAX usage is unproven. Do not enable pretend EAX or advertise restored original EAX acoustics without API evidence.

## Speaker-count compatibility

0x774F4D calls root slot +0x20 (GetSpeakerConfig), then 0x774F64 -> 0x775160 translates its result to the primary PCM channel count. The helper subtracts one from the entire DWORD and indexes a seven-entry jump table at 0x7751C3, without masking geometry bits. Plain RET; AX is the count. Standard numeric values 1..7 map to 2,1,4,2,5,6,8 channels. Other values fall back to 2. This includes the later 7.1-surround (8) and 5.1-surround (9) identifiers; encoded geometry bits can also cause the fallback. This is a verified primary-format mapping issue, not proof that modern Windows or a wrapper always outputs stereo. SDK definitions checked against the extracted Zig Windows dsound.h. A targeted correction should mask DSSPEAKER_CONFIG and map modern identifiers correctly, preserving all unrelated format and lifecycle logic. Test with actual backend return values first.

## Backend evaluation (proposal, not implemented)

- IndirectSound: https://www.indirectsound.com/downloads.html (official version 0.20 dated 2019-09-21; permissive MIT-style notice permits redistribution); https://www.indirectsound.com/knownIssues.html (EAX capability emulation but no actual EAX DSP). XAudio2-based positional surround; public source not identified.
- DSOAL: https://github.com/kcat/dsoal (LGPL-2.1 project; DirectSound-to-OpenAL, EAX through v4 according to README). OpenAL Soft https://openal-soft.org/ is LGPL, supplies HRTF, surround and WASAPI. Prefer evaluating DSOAL for its source availability and headphone HRTF. Verify pinned versions, exact license notices, corresponding source and distribution obligations, including bundled HRTF dataset notices, before redistribution.
- Microsoft's DirectSound remains the reference. No claim of wrapper performance, audio quality or game compatibility before native A/B. No third-party binaries retrieved or installed in this batch.

The existing project's one-dinput8.dll/one-INI policy remains the core release contract. Propose a separately managed optional audio dependency, subject to approval, rather than silently changing all release packages. An app-local x86 dsound.dll must export DirectSoundCreate8 at ordinal 11 and preserve the required COM semantics. DSOAL additionally needs a matching x86 dsoal-aldrv.dll. Check actual loaded module path, bitness, import/export compatibility and hashes. Do not replace system DLLs, change global registry, modify machine speaker settings, overwrite existing user wrappers, or hot-switch devices. Use reversible staging, restart-only selection, native fallback on next launch, and the existing settings app to coordinate installation. Do not invent a second PSU configuration format or proxy owner; backend-specific config is a managed third-party dependency if eventually needed.

Test with Default BUFFER_TYPE first, retaining all original encodings; compare 3D interface queries, buffer allocation success and HRESULTs, 2D UI, BGM, looping/streaming sounds, voice pressure, positional camera turns, focus changes, sleep/device changes, exit/relaunch, stereo/HRTF and 5.1/7.1. Use DSOAL_LOGLEVEL=3 and a temporary DSOAL_LOGFILE for API traces; avoid distributing raw recordings. Test separately at native and enhanced FPS. Establish speaker mapping and sound coordinates before proposing extra reverb or altered voice budgets. User-facing choices should be concise: Original audio / Enhanced audio, with headphone spatial audio only when supported and verified. No EAX toggle based solely on wrapper availability.

## Verification

`python3 research/aoti-offline/verify_settings_spatial_audio.py /path/to/reference.zip` passed on the supplied archive: 16 instruction spans, 10 direct call edges, import ordinal, IID/COM slots, speaker table and eight bounded negative GUID searches. Exact local verifier Git blob fa1fb73ef927e06068280c391f91b2e9653fc234. Previous 22-span/22-call audio/language verifier also re-passed. No Windows execution or integration build; this is research only.

## Recovered listener and grouped-voice research

See [listener publication and grouped audio](../../docs/research/archive-listener-and-grouped-audio.md) for five native listener publication routes, the full affine camera producer, grouped descriptor initialization/consumption and the original H19–H27 historical receipts. This evidence does not make the opt-in camera candidate a current feature or imply world-space coordinates for grouped voices.
