# Native audio, language and texture setting consumers

Reference: pinned AOTI offline executable (SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). All addresses are preferred-image VAs. These results supersede the corresponding partial consumer boundaries in SETTINGS-CENSUS.md and SETTINGS.md; earlier reader/default and utility research is preserved. Read-only validation:

```sh
python3 research/aoti-offline/verify_settings_audio_language.py /path/to/reference.zip
```

The exact script was run on the supplied archive: 22 byte spans, 22 direct calls, five COM/thunk encoding checks and language tables PASS (Git blob e495d7001ff849f2fe397159e55b643ea75a64ae). Byte checks guard the disassembly receipts, not the semantic interpretation or runtime behavior. DirectSound constants and COM slot definitions were checked in the supplied Zig 0.15.2 toolchain's any-windows-any/dsound.h. No native execution, resource modification or driver tests.

## Audio: buffer modes reach actual DirectSound creation

0x774EA0 initializes the DirectSound root: call 0x774EBE -> 0x7FFCB0 (jmp via IAT 0x853064, dsound.dll ordinal 11) passes NULL, output pointer 0xA711D0, NULL. Then 0x774EF1 calls root slot +0x18 with game HWND and level 2, consistent with SetCooperativeLevel(DSSCL_PRIORITY). The root getter 0x775140 returns the pointer in EAX, plain RET. The primary buffer is independently created at 0x774FB3 (root slot +0xC, CreateSoundBuffer); a zeroed 36-byte DSBUFFERDESC at EBP-0x38 has size 36 and flags 1 (PRIMARYBUFFER). 0x77504D calls the buffer's +0x38 (SetFormat) with PCM 16-bit and 48000 Hz; subsequent +0x14 (GetFormat) checks the returned rate and requests 44100 Hz if it differs. Channel count comes from 0x775160. These are requested primary-buffer formats, not proof of device output rate or of the source assets' formats.

The native audio constructor 0x776310 (ECX object, EAX return, plain RET) copies the root pointer at +0x5E4 via 0x775140, initializes a 28-byte embedded initialization record, loads config STICKY_FOCUS from +0x6F4 to +0x5FC (nonzero -> 1) and BUFFER_TYPE from config +0x6F8 to +0x5F8. It passes &object[0x5E4] to 0x7CD1B0 at 0x7763C1 (one stack argument, caller cleanup), then calls 0x7CEDF0. The middleware identifier near 0x863CF0 contains SNDF; no original full class/function name assigned. 0x7CD1B0 reads the initialization record, publishing backing state at global pointer 0xE94E18, root at state+0x9214, buffer mode at +0xDAC, focus at +0xDB0. Returns status in EAX; not an independent new audio device.

The two secondary-buffer creation routines 0x7CF140 and 0x7D4AC0 (three stack arguments, caller cleanup, plain RET) zero a 36-byte DSBUFFERDESC and set dwSize=0x24. They branch on +0xDAC with **the same mapping**, which does not match the old UI labels:

| INI string | Internal mode | Mode contribution to dwFlags | Actual SDK constant |
|---|---:|---:|---|
| DEFER | 0 | 0x40000 | DSBCAPS_LOCDEFER |
| HARD | 1 | 0x2 | DSBCAPS_STATIC |
| SOFT | 2 | 0x4 | DSBCAPS_LOCHARDWARE |
| DEFAULT or unrecognized | 3 | 0 | No explicit location flag |

In particular, the observed SOFT path does **not** set DSBCAPS_LOCSOFTWARE (0x8). Do not silently swap encodings or infer actual hardware acceleration. The original editor labels and values remain for compatibility; any clarification should say only that these are legacy buffer modes and Default is the normal choice. SDK flags here describe requested capabilities, not what Windows or a replacement driver actually allocates.

Both helpers add 0x8000 (DSBCAPS_GLOBALFOCUS) if state+0xDB0 is nonzero. This resolves the previous STICKY_FOCUS boundary: despite its key name, these two buffer paths use GLOBALFOCUS, not DSBCAPS_STICKYFOCUS (0x4000). 0x7CF1BA tests state byte +0xDA2 and adds either 0x100E0 (GETCURRENTPOSITION2 | CTRLFREQUENCY | CTRLPAN | CTRLVOLUME) or 0x100B0 (GETCURRENTPOSITION2 | CTRLFREQUENCY | CTRL3D | CTRLVOLUME). 0x7D4B3F always adds 0x100E0. Neither of these helpers immediately retries a different location flag on failure. The root COM +0xC CreateSoundBuffer calls are at 0x7CF208 and 0x7D4B6F. They pass the descriptor, output buffer pointer and null outer; the latter returns success from HRESULT >= 0, while the former conditionally queries another interface using GUID at 0x86C75C and returns false if creation fails or the alternate path skips the query. A null queried interface sets +0xDA2 to 1, affecting subsequent descriptor selection. Higher-level retry policy remains unresolved. Buffer A uses output slots state+0x48F0 + 0x2C*index (companion queried interface +0x48EC); B uses state+0x36F4 + 0x30*index. Four direct callers and all these branches are in the verifier receipts.

## Language: OS fallback, explicit override, and resource selection

At startup 0x476E11 calls 0x5CB560 with ESI=0x9A3AEC. In the final block at 0x5CB790, runtime +0x30 (0x9A3B1C) is initialized to 1. 0x5CB793 calls GetUserDefaultLangID via IAT 0x853110, masks the result to 10 bits (primary language ID), and looks up four pairs at 0x8C0154:

| Primary language ID | Native index | Suffix |
|---|---:|---|
| 0x11 (Japanese) | 0 | _J |
| 0x09 (English) | 1 | _AE |
| 0x0C (French) | 3 | _F |
| 0x07 (German) | 4 | _G |
| Other | 1 (initial value) | _AE |

Then at 0x5CB7BE..0x5CB81D the routine gets the original configuration pointer, copies four bytes starting at +0x10 (LANGUAGE) into a local string, terminates it at first space/tab (0x8C0150) or end of string, and compares the result against each lowercase suffix with the leading underscore skipped, using bounded case-insensitive comparison helper 0x7EAB76. Explicit recognized input overrides the OS-derived index. Missing or unrecognized value retains the OS result. Thus empty is not a fixed language; the fallback is English only when the OS primary ID does not select Japanese/French/German.

Ten 8-byte records at 0x896B80 consist of paired four-byte uppercase/lowercase suffix strings. In index order: _J/_j, _AE/_ae, _BE/_be, _F/_f, _G/_g, _S/_s, _I/_i, _K/_k, _CS/_cs, _CT/_ct. These are **recognized parser tokens**, not proof of complete localization or installed resources. The existing six UI language choices are unchanged.

0x476F7C calls 0x4F1950, which maps runtime index 3->3, 4->4, all others->1 in global 0xD5D9DC, initializes related state and attempts a four-byte allocation at 0x4F19D8. On success pointer 0xD5D990 points to a copy of the selected index; byte 0xD5D9D8 is set in either allocation outcome. This is a separate initial resource-selection state, not a rewrite of LANGUAGE. In the path at 0x60BC71..0x60BD12, the resource index is read from that state when enabled/non-null, bounded to 0..9 for suffix lookup at 0x60BC9A, and combined with a base-name pointer using format "%s%s.nbl" at 0x8C6A04 and helper 0x75CD40. 0x60BCE1 passes the constructed name to 0x755AE0. Another path at 0x4AD190 iterates the ten records and formats "%s%s.bin" (0x8AE014) before calling 0x4A6D30. This establishes actual suffix-based resource paths and an important secondary defaulting policy. It does not establish that every UI, voice, mission or subtitle file uses the same language selection. Trace subsequent writers to the resource index and compare installed assets before expanding the visible list.

## Texture flags: a real consumer, but not a sampler-state claim

The startup settings conversion at 0x5CB760..0x5CB781 copies MIPMAP/ANISOTROPIC_FILTER to runtime bytes +8/+9 (0x9A3AF4/F5). In the path at 0x54CF84..0x54CFF3, MIPMAP true saves LOW_TEX (0x9A3B00) into 0x9A3B20 and replaces it with internal mode 3. Otherwise, ANISOTROPIC_FILTER true saves LOW_TEX and replaces it with mode 5. After a load call (0x54CFCF -> 0x755F30) and processing call (0x54CFD8 -> 0x4F7A20), the MIPMAP branch restores the old mode; the AF-only branch does not restore it at this particular site. Do not claim persistent global corruption or a mode-5 lifetime without tracing the outer owner. 0x4F7BC2 loads the current LOW_TEX mode and 0x4F7BD3 forwards it to 0x75CEF0. Existing mode receipts at 0x77411C..0x77416B confirm only modes 1 and 2 set 0x8000 at that downstream loader, before the known D3DX format selection.

These are texture/resource-load mode observations. They do not establish any D3DSAMP_MINFILTER, MAGFILTER, MIPFILTER or MAXANISOTROPY value attributable to these settings. The actual sampler-policy investigation remains open. The existing plugin's anisotropic override is independent and should not be conflated with these original flags. WORDWRAP also remains unresolved: direct absolute references in the current disassembly are limited to its reader and normalizer, and a search near calls to the shared configuration getter found no confirmed +0x640 consumer. Indirect/aliased references remain possible. No evidence warrants removing the setting or calling it unused.

No UI/schema/INI changes in this research batch. Additional per-key evidence is in settings-coverage.tsv; static receipts are in the verifier. Next: track language resource-state writers and actual file availability, sampler dispatch, WORDWRAP indirect consumers, and native keyboard/online utility writes.
