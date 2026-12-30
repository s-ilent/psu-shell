# Original path settings and legacy system flags

Scope: #44, pinned offline AOTI only. Preferred-image VAs, read-only disassembly, no game launch or file writes through the original executable.

## Configuration discovery and directory creation

0x761170 calls 0x758510, which zeroes the configuration and calls 0x758540. The latter calls shell-folder helper 0x758790 with CSIDL 0x1C (Local AppData), a stack destination, caller cleanup. The helper uses SHGetMalloc, SHGetSpecialFolderLocation and SHGetPathFromIDListA at IAT 0x8532F4/F0/EC; it returns AL (note that the observed success branch does not test the final path conversion BOOL). 0x758540 appends a backslash, the literal SEGA\PHANTASY STAR UNIVERSE Illuminus\ and PsuIlluminus.ini when the helper reports success. If the helper fails, GetModuleFileNameA is used to replace the executable basename with PsuIlluminus.ini. This is **folder lookup failure fallback**, not a second attempt when the LocalAppData INI is missing. The config path is copied to +0x52C for subsequent keyboard reads.

0x7587E0 constructs a separate base from CSIDL 5 (Documents) and the same SEGA subdirectory when folder lookup reports success. When it fails, the local base remains empty. Each path reader has capacity 260 bytes and uses GetPrivateProfileStringA; media defaults to DVDPC\, movie defaults to the just-read media value, and the three other defaults append BACKUP\, LOG\, SCREENSHOT\ respectively to that Documents base. These are byte strings, not Unicode path guarantees.

After the reader returns, 0x758642/0x75864F/0x75865C call 0x758680 for backup, log and screenshot paths. That helper attempts CreateDirectoryA, accepts ERROR_ALREADY_EXISTS (183), otherwise strips the final character from a temporary copy, finds the last backslash, recursively attempts the parent and retries the original directory. It assumes separator conventions and does not verify an existing object is a directory. AL status is ignored at these three startup sites. No guarantee of successful directory creation. Do not copy this legacy implementation into our editor; retain Unicode path handling and current checked saves without INI backups.

## Path consumers

At 0x75E5F0..0x75E683 inside the startup function 0x75E5C0, the five fields are copied through 0x7E8350 with count 259 into separate 260-byte runtime buffers. These are one-time startup copies, not hot-reloadable settings.

| Key | Config offset | Runtime buffer | Confirmed boundary |
|---|---:|---:|---|
| MEDIA_PATH | 0x18 | 0xA6C068 | 0x75FE50 -> 0x6CA271 path prefix, file existence check |
| BACKUP_PATH | 0x11C | 0xA6C270 | 0x75FE60 -> 0x774C20 default object path |
| LOG_PATH | 0x220 | 0xA6C16C | 0x759D20 uses config directly for activity logs |
| MOVIE_PATH | 0x324 | 0xA6C374 | 0x75FE70 -> 0x761140 -> CDPSU0/1.AFS initialization |
| SCREENSHOT_PATH | 0x428 | 0xA6C478 | 0x550A40 uses config directly for BMP filename |

The downstream identities follow the literal copy offsets and actual getters, not the apparent meaning of the key. 0x75FE60 returns 0xA6C270 (BACKUP_PATH); 0x774C20 copies this to its object when the explicit second argument is null. 0x75FE70 returns 0xA6C374 (MOVIE_PATH), through wrapper 0x761140. 0x6C9A80 uses that path in the startup CDPSU0.AFS/CDPSU1.AFS initialization at 0x6C9B90. Consequently the exact observed mapping is **MOVIE_PATH -> AFS initialization**, **BACKUP_PATH -> default path field of a 0x214-byte allocated object**. The object role and deeper path use still need tracing. Do not relabel these settings based on guesses about movie or save-game behavior.

0x6CA271 gets MEDIA_PATH, copies it to a local buffer, appends a backslash when necessary and concatenates list-entry names. 0x6CA31B calls the runtime fopen-like helper with mode "r"; nonnull is closed and the entry's availability recorded. This is a concrete media-file existence test, not proof every resource loader follows it.

0x6C9A80 compares MOVIE_PATH against the existing DATA\ path. When equal, it returns an empty prefix. Otherwise it recognizes drive-letter paths by a colon at byte 1, or prefixes the executable directory for the relative case, then ensures a trailing backslash. Its caller 0x6C9B90 is invoked at 0x47705C and combines the prefix with CDPSU0.AFS and CDPSU1.AFS before passing paths to 0x740980. No claim this is the only movie path, nor a save or backup mechanism. The 0x774C20 constructor is reached through 0x75CF80; thiscall, two stack arguments, RET 8; allocates an internal four-entry table and sets its path field from explicit arg 2 or BACKUP_PATH. The resource type and file operations downstream remain unclassified.

LOG_PATH's direct consumer is documented in SETTINGS-GENERAL.md. SCREENSHOT_PATH has an additional direct directory creation at 0x550A20 called from 0x47709D. 0x550A40 (plain RET, returns pointer EAX to static 256-byte filename buffer 0xD6B698) calls date helper 0x759E30 and config getter, formats the literal %s\psu%d%02d%02d_%02d%02d%02d_%03d.bmp, then increments the counter at 0xD5DF1C. Two distinct save paths 0x550CA6 and 0x550D9E call thunk 0x73F0E8 through IAT 0x853468 (D3DXSaveSurfaceToFileA as identified in the PE import listing), both requesting image format 0 (BMP). Do not claim the directory is writable or that files never collide. The exact capture dimensions, keyboard trigger and image contents are separate research.


## Archived startup file-access observation

The [recovered AOTI resource identity manifest and historical acquisition list](../../docs/research/archive-native-resource-lifecycle.md#recovered-named-aoti-archive-identities) preserve the original 37 candidate flags and 13 missing-asset names. These are historical selection/acquisition observations, not a verified minimal boot dependency set or permission to substitute fabricated payloads. The actual file-access error and readable-asset control below remain the stronger native startup evidence.

Source: owner-supplied `psu-modernization-handoff.zip`, snapshot `0def1f794cea5eb5a88e4d473e60cdedbf7981b1`, `docs/input-layer-notes.md` sections "The administrator requirement is asset permissions, not the game" and "Resolution: the game runs unelevated". The report identifies the same pinned offline executable SHA-256 as this research. This is a historical local Windows observation, not a fresh runtime test or a universal installation requirement.

- At that installation, a medium-integrity process could enumerate hash-named DATA files and read attributes, but failed to open the first asset for data access. The reported in-process CreateFileA returned INVALID_HANDLE_VALUE / error 5 immediately before game exit. A corresponding readable DATA_Hashed copy was present.
- A sandbox run with its DATA path referring to the readable existing asset copy reached the 1280x720 title screen unelevated, with no observed WM_QUIT/error record. This separates the recorded startup failure from the input proxy and from an intrinsic elevation requirement of the game.
- The observation concerns an installation-specific asset lookup. It does not establish that MEDIA_PATH is ignored by every loader; the statically verified consumer above remains valid. No changes to the actual installation or new permission policy are implied. Do not infer a generic boot/input defect from an inaccessible asset, or import the historical test harness, ACL-change proposal or old DLL architecture.

The archive also reports a keyboard Enter transition to a black screen in that sandbox; subsequent title-screen behavior was unresolved. It was not a gameplay/input acceptance test.

### Archived boot, message-pump and error-record boundaries

The same handoff's input-layer-notes.md records a series of early experiments. Preserve the final corrected call-chain interpretation, not the earlier guess that a jump table arbitrarily chooses to quit during startup. These are historical disassembly/trace observations from the pinned offline build; no new PE verification or game launch in this recovery pass.

| Anchor | Recovered historical role |
|---|---|
| 0x477B91 | Calls game-main routine 0x4C3CC0. |
| 0x477B96 | Calls 0x75E400 after game-main returns. |
| 0x75E400 -> 0x7611A0 -> 0x75FEC0 | Teardown path eventually calls DestroyWindow with native HWND from 0xA6C76C. |
| 0x75EC10 / 0x75ED33 | Window procedure and WM_DESTROY handler; clears window identity and calls PostQuitMessage at 0x75ED3F (return 0x75ED45). |
| 0x477BA0 -> 0x75FF10 | Message-pump loop, AL false terminates. Already-quitting byte 0xA6C787; dequeues PeekMessage with PM_REMOVE, handles WM_QUIT (0x12) by setting that byte and returning false; otherwise translates/dispatches messages until queue empty. |
| 0x75FF70 | Historical report-and-quit helper; error-record globals 0xA6BED0 (already-reported flag), 0xA6BED4 (code), 0xA6BED8 (message pointer), 0xA6BEDC and 0xA6BEE0 (two unclassified words). |

The early archived stack ended in the normal destroy-window/message-pump sequence. The initial absence of an engine error record was therefore not evidence of a focus gate. The notes report that standalone Direct3D9 creation succeeded at both 1280x720 and 3840x2160; observed CreateProcessA was never called in the failing boot; attempts to change focus-related observations did not prevent shutdown (actual foreground acquisition failed in the background harness). These negative results apply only to those experiments, not proof that every initialization or focus path is safe. The later DATA access failure and readable-asset control above supersede the unverified privilege/launcher/focus hypotheses.

The standalone DirectInput8Create failures were also installation/session-specific: both 32- and 64-bit probes returned E_FAIL (0x80004005), null output, including with genuine system DLL; Direct3DCreate9 succeeded in the same probe. Unloading Windhawk did not change that observation. A later fallback input layer reached the game title after the DATA issue was resolved, but did not establish full gameplay acceptance. See [native input ownership](INPUT.md). Do not restore the obsolete fallback DLL, fake window focus, suppress shutdown, or infer that the original game universally requires elevation. Original trace logs and old harness remain owner-local.

## Undocumented system/server values

PASSWORD and SERVERSAVE normalize to boolean values. Startup copy 0x5CB744..0x5CB760 maps them to runtime bytes +4 and +6 at base 0x9A3AEC. Two routines at 0x6CB898 and 0x6CB9B6 call the shared config getter and require PASSWORD==1 before entering the legacy ACCOUNT-related read/write helpers. Other observed consumers of runtime +4 participate in this account-related path. This confirms a persistence gate, not a password validation/security setting or any guarantee about confidentiality. Do not expose it as an ordinary offline option, inspect real credentials, or modify account storage.

SERVERSAVE is copied to runtime +6 (0x9A3AF2). There are no absolute literal occurrences of that destination in the file-backed .text; indirect access remains possible. VER has three literal base-address occurrences (config zeroing, getter, reader destination); the getter returns the entire structure, so this is not proof of no relative access. No further confirmed consumers. The four server address/port fields are read by the original configuration routine; their absolute destinations each occur only once in file-backed .text, at the read/store site. Ports default to 12000/12099; no network consumer or live endpoint validation was performed. Keep all these keys round-trippable, do not add server connection UI or contact legacy services based on this evidence.

## Remaining acceptance

All five path readers and their defaults now have verified propagation to concrete consumers or runtime fields. None should be exposed indiscriminately: the existing settings app can eventually offer screenshot/log folder selection if requested; keep resource/backup paths and server/account fields advanced or unexposed until actual need and runtime behavior are established.

Reproduce: python3 research/aoti-offline/verify_settings_paths.py /path/to/reference.zip

Local PASS: 17 instruction spans, 29 call edges, 11 string constants, two pointer/thunk checks, six bounded literal scans. Exact verifier blob 2291e9a2e74b9522a0f3446a35f0e8fcf5a62da4. Native API names checked against objdump -p. Static scans are not exhaustive pointer-flow proofs. No settings UI, INI, DLL, original executable or save changes; no Windows test.

## Save-storage follow-up

[SETTINGS-SAVE-STORAGE.md](SETTINGS-SAVE-STORAGE.md) establishes the missing BACKUP_PATH consumer: local memory-card game/patch resource save and load tasks, actual binary file operations, length header, and native .bak rewrite. Earlier partial owner classification is superseded. This does not change the no-INI-backups policy.
