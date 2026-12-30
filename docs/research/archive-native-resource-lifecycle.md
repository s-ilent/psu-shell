# Native named-resource manager and archive callback lifecycle

Archive recovery pass 13, 2026-12-16. Companion to [the resource-slot catalogue](archive-native-resource-slots.tsv), [resource identity manifest](archive-aoti-resource-identities.tsv), [historical resource filename inventory](archive-resource-filenames.txt), and [resource task topology](archive-resource-creation-vehicle-room-topology.md).

Read-only recheck on the original PsuIlluminusOff.exe recovered from graphics0826.zip. SHA256 verified as 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. All VAs are preferred-image addresses of that profile. Existing FONT.md and SETTINGS-LANGUAGE-ASSETS.md document the font index and language-specific resolver. Main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 and the YPD notes in PRs #170/#210 were checked for overlapping evidence. This pass extends the historical index with fresh static analysis, not a recovered original source file or a native execution.

## Catalogue provenance

- 0x500BD0 takes the resource index in ESI, unsigned bound 0x68 (104). Calls 0x4B5710 at 0x500BFD with a temporary 32-byte name destination. When the resolver returns false, 0x500C09 reads the default name pointer at 0x96A9F0+4*index and copies up to 32 bytes via 0x7E8350. It then allocates 0xC4 bytes via 0x7579C0 and constructs an archive object via 0x755AE0, returning its pointer or zero. This is an object construction path, not a decoded archive container format.
- Read all 104 pointers and null-terminated names from the pinned PE; the catalogue's names agree, including the empty string at index 0 (non-null pointer). The previously recorded 78 exact inventory matches, 25 unlisted names and one empty name describe the historical filename index, not a disk scan or file-existence test.
- Registration table 0x887FA0 through exclusive 0x8881B8, stride 8: DWORD resource ID followed by pointer to two function pointers. All 67 registrations have distinct IDs; their two target VAs agree with the catalogue; 24 distinct target pairs. Registration ordering is not strictly ascending: 0x4F precedes 0x4E. Multiple registrations can share the same pair record; others point to distinct records with identical targets.
- 0x5E9310 is a plain RET, not a null pointer. Six IDs have this as their second target (0x23, 0x2E, 0x3E–0x41); only 0x2E has it in both positions. A blank callback cell means no registration in this particular table, not no other processing path.

## Recovered named AOTI archive identities

The original indexed Library artifact psu_asset_manifest.tsv (118,623 bytes, 2,024 rendered lines) was recovered in full. Its 2,023 data rows are now preserved in [archive-aoti-resource-identities.tsv](archive-aoti-resource-identities.tsv), Git blob 6340b4f275c4e2265c9677708b3b4ffad27f01a2. The header was clarified to identify historical evidence flags; every data row was compared after commit against the original indexed text, in order, and matches exactly. All filenames and 32-digit identifiers are distinct. The archive identifiers are reported in the source as aoti_md5; they are lookup identities, not independently verified hashes of archive contents or proof of a hash algorithm. The original raw-byte export was denied; no claim of original file-byte hash equivalence.

The separately recovered filelist.txt (2,032 rendered lines) has 2,024 distinct nonblank values. All 2,023 names already survive in archive-resource-filenames.txt, with the non-filename placeholder UNKNOWN??? intentionally excluded. The restored identity manifest has exactly that same filename set. It comprises 1,484 NBL, 375 AFS and 164 ADX names (case-insensitive suffixes). The manifest reports 651 literal names in the offline executable (614 ordinary, 37 initial boot candidates) and 1,372 nonliteral names. These flags are original analyst classifications, not a fresh exhaustive executable scan, install inventory or runtime requirement.

Joining the manifest to the 104-slot native default-name table yields 78 exact matches, 25 unmatched defaults and one empty slot. Of the 78, 58 have registrations in the retained callback table. No case-only matches. Nine of the 37 historical boot candidates appear as exact defaults in that table. Do not silently equate unlisted defaults (including Lensflare.nbl, ypdEvent.nbl and CommonModel.nbl) with similarly named archives; dynamic resolver and load paths remain distinct.

The original psu_missing_startup.tsv (14 rendered lines) contains 13 name/identifier pairs, all exactly matching this restored manifest; only xa_SoundAdx.afs and xa_SoundData.afs have the original boot-candidate flag. The other eleven are acquisition targets for broader initialization/gameplay, not verified missing dependencies of every startup. All 13 IDs occur in the independently supplied Archive Explorer index. The member-path counts below were freshly computed from that pinned index, not from the missing-startup report.

| Archive | Indexed member paths | Acquisition purpose / source names |
|---|---:|---|
| xa_SoundAdx.afs | 3394 | ADX members |
| xa_SoundData.afs | 744 | DAT under nested SND archives |
| CDPSU0.AFS / CDPSU1.AFS | 17 / 1 | SFD; second contains gm_dummy.sfd |
| xf_PlyDrawResParts.afs | 11043 | Parts XNR, BIN and file-list REL |
| xf_ItemWeaponAll.afs | 5598 | Weapon model, textures, motions and effects |
| xf_ItemTechAll.afs | 1746 | Technic effect resources |
| xf_ItemShopData.afs | 158 | Price/refine and shop XNR |
| xf_PlyMotActDat.afs | 1129 | NOM |
| xf_obj_npc.afs | 4446 | NPC parameter, model, motion, texture and nested member names |
| xf_ItemExplaneTex_AE/F/G.afs | 4285 each | atk.k in numbered locale directories |

Use the identity table to locate matching samples from an existing authorized game installation. It resolves previously anonymous cohort IDs without implying that an unmatched alternate ID is a specific game revision. Actual asset acquisition, archive content equivalence, native resource dispatch and minimal boot admission remain separate checks. The new topic-specific acquisition notes in [character resources](../../research/compatibility/CHARACTER-RESOURCE-LAYOUTS.md), [item resources](../../research/compatibility/ITEM-RESOURCE-LAYOUTS.md), [UI resources](../../research/compatibility/UI-RESOURCE-LAYOUTS.md), and [mission resources](../../research/compatibility/MISSION-RESOURCE-LAYOUTS.md) distinguish filename relationships from decoded behavior. No asset bytes, old boot patch, missing-file substitution or startup bypass restored.

## Slot ownership and lifecycle

Static storage at 0xD5DA68 consists of 104 eight-byte records; end 0xD5DDA8 exclusive. Word +0 is state/flags (DWORD); +4 is archive-object pointer. The template at 0x887E44 is eight zero bytes. The first flag bit gates notification. The separate DWORD at 0xD5DDA8 is used by TNBLManager construction/destruction as an allocation bitmask; it is not part of the 104th record.

| Native routine | Observed contract |
|---|---|
| 0x500800 | EAX index, AL success. Rejects index >=104. Determines whether both slot words are zero; constructs an archive object. For an empty slot calls 0x756300 with argument zero. Return zero on that call leads to publication of archive pointer and 0x500C70 notification; nonzero leads to 0x500D10 and false return. If slot already occupied, a newly constructed object is released via its virtual +8 with argument 1. |
| 0x500880 | EDI index, ESI nonzero argument; validates range and allocates 0x30-byte task object, calls 0x500950. |
| 0x500950 | TNBLManager constructor installs 0x8B2728, initializes +0x20 and +0x28 to zero, writes +0x24 index for admitted range, invokes 0x500BD0 and, for empty slot and nonnull archive, 0x756A90 with argument zero. Return zero publishes pointer and sets task +0x20=1. |
| 0x500B10 | TNBLManager primary update (ECX complete task). Increments +0x28. Tests task state and archive pointer, queries 0x7573D0. Result zero leaves pending; one calls 0x500C70, sets +0x20=2 and tail-calls 0x554100. Other results release archive via virtual +8, reset slot, set state 3, call 0x500D10, then tail-call 0x554100. Missing-state/pointer branch resets slot, marks task flag bit 1, sets state 3, and walks child tasks calling 0x554100. |
| 0x500C70 | EDI index; if slot bit 0 clear and archive pointer nonzero, walks all 67 registrations, calls matching nonnull first target with stack (index, archive pointer), caller cleanup. Sets bit 0 afterward even if no matching callback. |
| 0x500CD0 | EDI index; if slot bit 0 set, walks same registration table, calls matching nonnull second target with stack (index), caller cleanup. This helper alone does not clear the flag. |
| 0x500D10 | EDI index; walks registrations and calls matching first target with (index, 0), without requiring the slot flag or nonzero pointer. This is the negative/null notification path, not the second callback. |
| 0x5008F0 | EAX index, AL success. Rejects >=104. If archive pointer nonzero, calls 0x500CD0, rereads pointer, releases via virtual +8 if still nonzero, clears pointer. Copies zero template over slot. |
| 0x500D40 | Walks all 104 slot records, releases nonnull archive objects via virtual +8, copies zero template. No call to 0x500CD0 in this body; do not assume the same notification semantics as individual release. |

TNBLManager primary vtable first eight entries: 0x500A40 (deleting destructor), 0x500B10 (primary update), six entries 0x5E9310. Destructor 0x500A70 checks task state +0x20==1; for that state releases archive pointer, clears the record, calls 0x500D10. Clears allocation bit using stored +0x2C and invokes base teardown 0x553E80. Constructor computes the stored bit index by shifting current mask until zero, then sets one bit; no concurrency/maximum-task contract inferred. Deleting destructor 0x500A40 conditionally frees object. Do not equate task destruction with archive release after successful completion: the state-1 condition matters.

These observations justify describing the two registrations as completion/bind and release/unbind notifications in this manager. They do not establish thread ownership, full error handling, lifetime across every caller or the semantics of the archive virtual function itself. No attempt to exercise malformed archives or change the resource manager.

## Particle-resource ownership

Resource IDs 0x34 and 0x35 (ga_ParticleCommonGa.nbl, su_ParticleCommonSu.nbl) share the exact callback record at 0x887EDC: 0x638ED0 and 0x638F40. The two callbacks map ID 0x34 to array index 0 and ID 0x35 to index 1. Both use a 16-byte-stride record at 0x991634+16*index.

- 0x638ED0 writes its second argument (archive pointer, possibly zero) at record +0. If +4 contains a nonnull pointer and the signed count at +0xC is positive, it clears each eight-byte element in the pointed-to array. Both DWORDs are zeroed; the count is re-read in the loop.
- 0x638F40 clears record +0 and performs the same pair-array reset. Neither callback reallocates the array in these bodies. The semantic identity of its elements, record +8, capacity and downstream use require other evidence.
- This is a concrete separation of the two shared particle archive bindings, not proof that the 16-byte records contain emitters, particle simulation state, or independent rendering passes.

Resource 0x36 (ypdEvent.nbl) uses a different pair record, 0x887EE4: 0x4B3A20 and 0x4B3A50. The first callback, when global 0xD5D07C is null, passes the archive argument in ECX, a pointer from 0x9A0EEC, literal 0x524E58 (little-endian XNR), and zero to 0x755F30, storing its result at 0xD5D07C. The second, if that pointer is nonnull, reads its first DWORD as loop bound and invokes 0x4B3DB0 with EDI as loop index, rereading pointer/count each iteration, then clears 0xD5D07C. This is an observed XNR member lookup and per-entry cleanup boundary, not a proven event record layout or proof of how events are played.

Both callback pairs are independent of the per-object/vehicle particle task classes. Cross-reference existing YPD-SYSTEM.md (PR #210), YPD resource layout (#170), and archive-field-task-tree.md. Preserve the distinction between named common-archive bindings, event-resource state, effect instances and actual particle rendering. No resource payloads or raw executable bytes added.

## Verification scope

Read-only original executable fingerprint, pointer/table readback, 104 name slots, 67 callback pairs, native vtable and the disassembled bounded routines above checked. No freshly executed game, thread-safety check, runtime validation, resource decoder, patch or build.
