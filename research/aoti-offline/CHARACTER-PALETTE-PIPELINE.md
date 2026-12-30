# Native character customization pipeline and palette writers

Companion to CHARACTER-TEXTURES.md. Static analysis of SHA-pinned offline PE, same fingerprint. Descriptive names, not recovered symbols. Source resource names below verified from the actual executable, not the file contents. No asset payloads or gameplay trace used.

## Resource semantics

| Group | Flattened bank slots | Resource name prefix | Source start | Entries |
|---|---|---|---:|---:|
| 0 | 0–5 | pal_skin_male/female | 128 | 64 |
| 1 | 6–12 | pal_hair | 96 | 160 |
| 2 | 13–19 | pal_eyebrows | 176 | 16 |
| 3 | 20–26 | pal_eye_mankind_male | 192 | 16 |
| 4 | 27–33 | pal_eye_mankind_female | 192 | 16 |
| 5 | 34–40 | pal_eye_android_male | 192 | 16 |
| 6 | 41–47 | pal_eye_android_female | 192 | 16 |
| 7 | 48–54 | pal_protector | 0 | 16 |
| 8 | 55–57 | pal_skin_android | 160 | 32 |
| 9 | 58–63 | pal_android_sub | 128 | 32 |
| 10 | 64–70 | pal_android_cam | 240 | 16 |
| 11 | 71–77 | pal_moustache | 224 | 16 |

Offsets refer to source palette resource slices; they do not globally assign final texture material semantics. Actual table contains 78 distinct names. The organic stage uses three anchors per flag-defined sex group, choosing pair 0/1 or 1/2 according to (appearance+0x15C & 0x7fff0000) != 0; weight t is bits 8–15, NOT an arbitrary high-word array index. For each of 64 entries and each of four bytes, final value = ((256-t)*p0+t*p1)>>8. Android stage has a separate pair and second blend at 0x540179 (32 entries at 128); not organic. Hair bank overlap is real: 0x540190 uses slots 6 and 12 in one blend of 160 entries to a temporary palette (0x54023B), other stages copy/blend further. Do not assume a universal range-to-surface mapping.

## Incremental pipeline and refresh

0x542CF0 dispatches appearance comparison routines including 0x542DA0. Character current/previous appearance blocks at +0x124/+0xC8 (23 dwords, 92 bytes), not per-frame light values. At 0x543023–543039 compare +0x100/+0x15C and mark task+0x43,+0x48,+0x4D (stages 3,8,13) if different. Other comparison paths have different dependencies (0x543243, 0x543422). 0x542AC3–542AF8 iterates selected stages up to 19 and waits for resource readiness; 0x542D60 executes individual ready stages, advances/skips clean stages. This is a task-driven composition pipeline, not a shader draw loop. Stage indices 0..18. 0x542B0E copies committed appearance block; then 0x542B3E calls texture refresh EAX=-1. Other completion paths 0x542C1A/542CA3 likewise refresh all. Static evidence supports change-driven scheduling, not measured update rates.

Separate timed refresh: 0x541690 walks character records; active byte +0xA8, flag +0x188 bit 0, decrement +0x18C; when negative, call 0x53DB50 with signed byte +0x13F, then refresh texture index 1 at 0x541717. Afterwards commit selector to +0xE3 and clear pending bit/reset timer. Selector 0..6 copies 16 entries from bank slots 48..54 (protector filenames) using 0x5CCA00 at 0x53DB9F, plus 0x60-byte native texture metadata copy. Other branch selects alternate metadata. Do not label this as eye blinking without live evidence.

## Native mutation operations

Direct CALL census in disassembled 0x53D000..0x544A00 (not exhaustive whole-program xrefs, indirect calls or raw stores):

| Target | Direct calls | Semantics |
|---|---:|---|
| 0x5CC790 | 13 | Copy rectangular texture regions from resource, byte strides based on source bpp and dimensions; indexed destination +0x14 or non-indexed backing buffer. RET 24. |
| 0x5CCA00 | 1 | Copy contiguous range between palette descriptors; destination EAX, source EDX; stack destination offset, source offset, count. |
| 0x5CCA50 | 17 | Copy resource palette entries, destination EAX, resource ECX; stack destination offset, source offset, count. |
| 0x5CCAA0 | 1 | Selective high-byte copy: destination EDX, source ECX; EAX count. Preserve low 24 bits of destination, copy high byte from source. RET 8; stack offsets select source/destination entries. |
| 0x5CCBB0 | 14 | General weighted byte blend, scratch accumulation, arithmetic >>8. |
| 0x5CCCB0 | 15 | Two-source wrapper constructing weights 256-t and t, calls 0x5CCBB0. |
| 0x5CC630 | 4 | Refresh all or one texture, CPU expansion then native LockRect/copy/UnlockRect. |

Several calls explicitly copy regions of source index maps; a fixed shared index texture cannot be assumed independent of face/clothing/customization state. Unknown pointer copies and raw palette writes remain to be inventoried. 5CCAA0 preserves destination low-24-bit provenance. At 5CCAE0–5CCAF0 the XOR/AND/XOR sequence computes (dest & 0x00ffffff) | (source & 0xff000000), correcting the earlier reversed interpretation. Track the final low-24-bit writer, retain high-byte semantics separately until format verification, and invalidate unknown/mixed contributors. Byte-order/actual D3D resource format must still be confirmed at upload.

## Recommended architectural boundary

Preserve native loading, dirty flags, index composition, exact integer palette arithmetic and timed refreshes. Capture final composed indices and palette at 5CC8D0 (8-bit path), with validated width/height, stride and flags, associate with actual texture at 5CC6E0 upload. Initially observe only; compare output bytes against native expansion. Count palette-only vs index-changing refreshes, unique index content, resident resource formats, mip levels, actual lock/upload bytes and texture lifetimes. Then choose native CPU expansion plus material mask or a change-driven GPU expansion backend. Direct palette sampling is not an automatic win for hardware filtering or mipmaps. No native write bypass until resource consumers, reset/lifetime and upload parity are proven. No shader or patch changes in this research commit.

Validation: local verifier against actual original PE passes all 65 listed direct calls, 17 instruction spans and 78 names. Re-run python research/aoti-offline/verify_palette_pipeline.py EXE. No measured frame timings, asset palette values, active texture formats or in-game classifications. Library searches in prior turn did not obtain character resource payloads; filenames are evidence, not actual texture data.

Maintainer follow-up: organic and CAST skin both get distinct material classes. CAST secondary selector table at 0x8B468C contains pairs (58,59),(60,61),(62,63), verified separately from the skin slots 55–57. Do not classify secondary colour as skin merely because its destination is adjacent. See [dual mask core](../../evidence/skin-mask-core.md).


## Shared scratch palette chains

Pinned PE reinspection: 53CE60 frees/reallocates six descriptors in global array D53560..D53577. At 53CED6–53CEEA stride=4, flags=0x01020000, count=256, backing bytes=1024; publication 53CF01. Teardown 53CF90 frees data/descriptors and zeroes slots at 53CFD6/53CFE2. The first two are used as temporary blend destinations. Never treat these pointers as persistent character owners.

Hair: stage dispatcher 5436F1 -> 540190 (RET 4), 54023B writes scratch0 from bank endpoints 6/12, 5402D0 scratch1 from selector table 8B465C (7,8,9,10,11,7), 540345 blends scratch0/1 into collection record3 palette (+58) at 96 count160. Appearance +164/+168. Brows: 5436F8 -> 5403F0 (EDI character, no args), wrapper calls 540473,5404E4,54052C use same scratch slots, bank endpoints13/19 and 8B4644 (14,15,16,17,18,14); record2 palette (+40), 176 count16. Eyes: 54373D -> 540540 (ESI character), gated branch 540595 -> 5405A0 (RET8), selects endpoint pairs20/26,27/33,34/40,41/47 and respective 6-entry tables at 8B462C,8B4614,8B45FC,8B45E4. 540685/540715 produce scratch0/1; 540789 blends into record2 palette at 192 count16. Appearance +148/+14C. Other 540540 branch tail-jumps 5407A0 (camera resource, existing direct bank path). Eye stage pops EDI before second call, so normalized saved stack cookie subtracts four at 540715/540789. For eyebrow wrapper 5CCCB0 allocates 24 bytes and pushes 12 bytes before call 5CCCF1: original wrapper return is +40 from inner entry ESP. Existing adapter saved-register frame r[20] corresponds to that return. Site is return minus five. No new native hooks.

Candidate provenance now retains scratch snapshots only across these exact three consecutive observed write calls, same normalized frame, matching global descriptor and storage identities, successful full arithmetic verification, and exact source pre-image parity at final call. Unrelated write, expansion, collection lifecycle or reset clears scratch state. Failed proof continues ordinary conservative audit, not a guess based on index. No persistent scratch owner. This is a scoped candidate mechanism, not proof against unobserved same-byte writes or off-thread calls. No runtime capture yet.

Local exact material_scratch_test.c: clang C11 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-variable -fsanitize=address,undefined -fno-sanitize-recover=all -O1 -g; 3084 chains (six groups, all 257 weights, two source orders) and 18 rejection cases pass. Range planner fast path now scans presence and skips adjacency entirely for <=4 families; larger layouts use conditional wrap rather than integer remainder. Recompiled 2054 range cases and sidecar mock (64 corruption cases plus lifecycle/COM failures) pass. Exact standalone i686-pc-windows-msvc freestanding native object compiled without unresolved memcpy/memset/chkstk. Tested source blobs: scratch 5feea60001ee8945353a27a412abef8dc163a908, test 3ae39abb22f8ca528a2362c5db4bb6d13f0e3713, native 9e0552173fb92896680da75931ec34fae3e57f8d, ranges 2852016fc817b4cfc27672bea319477760f9e051. Full proxy build, actual shader compilation, Windows classification and timing not verified.

For independent serialized character part, skeleton, name, texture and NOM motion references, see [character resource layouts](../compatibility/CHARACTER-RESOURCE-LAYOUTS.md). These describe the supplied tool's data reader rather than the runtime palette owner.
