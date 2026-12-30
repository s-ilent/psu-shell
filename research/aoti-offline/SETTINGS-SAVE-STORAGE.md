# BACKUP_PATH: native memory-card file storage

Follow-up to SETTINGS-PATHS.md, pinned AOTI offline executable. This establishes the actual save-storage consumer, not a proposed INI-backup feature. All VAs refer to the original PE. The original static analysis did not execute the binary or access save files; the later sandbox-pair structural check below is separate evidence.

## Ownership and path propagation

Config +0x11C (BACKUP_PATH) is copied to 0xA6C270 at 0x75E62D..0x75E645. Getter 0x75FE60 returns that buffer. 0x774C20 (ECX object, two stack arguments, RET 8) uses this default if its second argument is null; otherwise copies the explicit path. The 0x214-byte backing object contains the directory string at +0, filename at +0x104, header size +0x208 (initially four), header buffer +0x20C, and enumeration count +0x210. 0x774CD0 releases the header buffer.

0x75CF80 allocates that object and initializes a 0x28-byte operation wrapper with backing pointer +0, current/requested operation +4/+8, error +0xC, and payload parameters +0x18/+0x1C/+0x20. 0x75D070 and 0x75D0B0 destroy the backing object. 0x76D040 allocates the wrapper when its own mode at +8 is 2, transitions it to 1 and forwards both arguments at 0x76D09E. 0x475ED4 constructs the same wrapper with both arguments zero. 0x5D8610 chooses the local initialization via 0x76D040 at 0x5D8705 when the alternate-storage flag is clear; forwards a resource argument and optional path. The alternate-storage branch at 0x5D86F2 calls 0x76CFA0, which is not mapped here.

Four actual RTTI identities establish why this matters:

| Class | Primary vtable | Boundary |
|---|---|---|
| TMemoryCardSaveTask | 0x8C2FBC | 0x465641 calls common task constructor then installs vtable at 0x465650 |
| TMemoryCardLoadTask | 0x8C2E94 | 0x474D91 calls common task constructor then installs vtable at 0x474D9C |
| TGameMemoryCardResource | 0x8C31C4 | Filename virtual slot +8 -> 0x5DEE90 |
| TPatchMemoryCardResource | 0x8C32F4 | Filename virtual slot +8 -> 0x5DF1D0 |

Both task construction paths reach 0x5DB330 -> 0x5D8610 at 0x5DB476. Resource selection 0x5DAF60 instantiates one of the two resource classes. The game resource filename routine returns illuminusgame when object +8==1, psugame otherwise. Patch resource filename routine returns psu_system. These strings have no appended extension in the observed methods. The game resource size getter 0x5DEF10 returns 0x26240 (156224 bytes) if global 0xD5DEE8 is present; this is the resource payload size, not automatically the complete on-disk size. The complete higher-level payload, authentication fields and any additional integrity layer are not decoded here.

## Local save operations

0x5D89EF calls 0x76D330 -> 0x75D230 to queue initial writes; 0x5D8F2A calls 0x76D480 -> 0x75D320 to queue rewriting an existing file. Each receives a filename from the resource's +8 virtual and payload size/pointer/extra argument. The local setters are thiscall, RET 0x10, and require idle current and requested states (both 1). They copy the filename into backing +0x104 using 0x75D3B0 (unbounded byte copy; known resource names are short). 0x75D0E0 advances requested state and dispatches through the six-entry table at 0x75D16E. The relevant handlers:

| State | Handler | Observed behavior |
|---|---|---|
| 2 | 0x75D410 | Opens path+filename in wb mode, writes header and payload |
| 3 | 0x75D6A0 | Calls 0x7ECE3B on constructed path (removal-like operation; helper identity not pinned here) |
| 4 | 0x75D760 | Opens rb, reads length header and payload |
| 5 | 0x75D8E0 | Copies previous file to filename.bak, then opens original in wb and writes header/payload |
| 6 | 0x75DB20 | Opens r to check file availability |
| 7 | 0x75DBF0 | Counts readable files matching base filename plus two-digit index, 0..127 |

State 2 and state 5 both zero the four-byte header buffer, write it and the caller's payload with 0x7E921B, and then replace the first DWORD with the low DWORD of the complete file length obtained from 0x75D620. That helper saves the stream position, seeks to beginning/end, computes the difference and restores position. The read operation at 0x75D80A reads one four-byte header, at 0x75D837 obtains actual length, and at 0x75D83F compares it with the header; mismatch sets error 8. This is a **length check, not a cryptographic checksum or proof of payload integrity**. If the length matches, 0x75D87A reads the requested payload. Additional higher-level data transformations remain to trace.

For state 5, 0x75D988 calls CopyFileA (IAT 0x853124), with source original file, destination original+.bak, bFailIfExists=false. Return is not checked before opening the original with wb at 0x75D99A. Thus this particular native save path can overwrite an existing .bak and is not an atomic or guaranteed safe transaction. Do not replace it with a live patch based on static evidence alone. The user's instruction against persistent INI backups applies to our settings editor, not this existing native gameplay-save behavior.

0x75DD30 maps GetLastError 2/3 to native error 9, 112 to 7, others to 8; read/write errors and close handling are not fully robust. Some early failures branch past close; no claim of crash-consistency. Local read/write handlers return their wrapper to state 1 and set status +0xC; higher-level recovery/backup restoration not yet traced.

## Consequence for the settings research

BACKUP_PATH is the default **game save-storage directory** for the local memory-card implementation, including game and patch-resource paths, not merely a directory of optional backup copies. Do not redirect it on a user's existing installation. Preserve the setting and do not introduce save migration or an additional settings-app backup policy. Explicit alternate paths and alternate-storage routing remain distinct. This supersedes the partial resource-owner classification in SETTINGS-PATHS.md. Actual on-disk payload schema, backup restoration behavior, mode-dependent storage routing and the exact SERVERSAVE link are still open. This is one resolved consumer, not completion of the remaining native-settings investigation.

## Verification

`python3 research/aoti-offline/verify_save_storage.py /path/to/reference.zip`

Local PASS: 13 instruction spans, 23 direct calls, four RTTI identities, seven strings, resource filename slots, CopyFileA call encoding and dispatch table. Exact verifier Git blob a3062e3a027994ebda9feb67981f0141257c3a05. No Windows execution, real save inspection, UI/INI or DLL changes.

## Original sandbox save-pair structural receipt

Source: owner-supplied psu-modernization-handoff.zip, snapshot 0def1f794cea5eb5a88e4d473e60cdedbf7981b1, SHA-256 c589dbf79f54af1dd9586ad0ee4d9a531b09b0786ce4f2fbcda29a7ea69b9049. Members psu-modern-src/saves-sandbox/BACKUP/illuminusgame and illuminusgame.bak. Read-only structural examination, not a native save/load operation or a gameplay-state decoder.

Both members have exactly 156,228 bytes (0x26244); their first LE DWORD is 156,228, exactly the full member length, leaving a 156,224-byte payload. This directly corroborates the native state-2/5 length-header contract above on two actual archived files. It is not a statement about every save type, slot, revision or payload size. The two headers are equal, but only 8 corresponding payload byte positions are equal (156,216 differ). The files are not identical copies. No inference of character changes or payload integrity from that comparison. Aggregate byte frequencies are highly nonuniform (empirical marginal entropy approximately 3.79 and 3.75 bits/byte); these statistics and widespread differences do not identify a transformation, cipher, checksum, compression scheme or save-record layout. Do not treat the 4-byte length word as a data-integrity check or the pair as plaintext.

Reproduce the non-content receipt with [verify_archived_save_envelope.py](verify_archived_save_envelope.py) on the original handoff ZIP. It checks the exact archive identity, member lengths, both length headers and aggregate positional equality. It never emits payload bytes, character information, save identifiers beyond the fixed filenames, or changes files. No real save or backup committed, decoded, edited, migrated or restored. This closes the original file-envelope check only; higher-level serialization and backup-restoration policy remain open.

## Alternate backend follow-up

[SETTINGS-NETWORK-STORAGE.md](SETTINGS-NETWORK-STORAGE.md) maps the alternate network backend, TMemoryCardNetworkStorageEvent lifecycle, and separate storage selector in both supplied executable identities. SERVERSAVE's actual connection to selection remains unresolved.

The recovered [named quest resource identities](../compatibility/MISSION-RESOURCE-LAYOUTS.md#recovered-named-quest-resource-identities) separately identify de_saveworkflag.nbl / CharaSaveWorkFlag.xnr as an authored resource acquisition lead. It has not been decoded; do not conflate its format with the native storage envelope or infer saved field offsets from the filename.
