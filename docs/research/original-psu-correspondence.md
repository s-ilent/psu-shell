# F17 — Original PSU reference intake and native class correspondence

Track F [#82](https://github.com/s-ilent/psu-shell-dev/issues/82). This supplements F15–F16 (#162), not the pending runtime adapter reconciliation (#129). All original executables remain unadmitted. No game binaries, raw captures, or patch writes in this change.

## Pinned inputs

| File | SHA-256 | Bytes | Image size | Entry RVA | Timestamp | Sections |
|---|---|---:|---|---|---|---:|
| PsuOff.exe | c933c5759a3290611a0e9bf8e303b5166f3862966ec0a821bd36ec136d4257c8 | 8531968 | 823000 | 36A3C0 | 45067677 | 9 |
| Psu.exe | 9693b0565eb58d851b8350c5155a55e6314f7256d80d0dbfa722cb496a7010c2 | 1944576 | 818000 | 1000 | 44A22C51 | 7 |
| option.exe (original) | 9969ee7a446395a0f9a7e4a283ad667e8a69d8de91eefd62e54ea0b3af46fc77 | 1618944 | 196000 | 13BC | 44961295 | 10 |
| online.exe (original launcher) | eb580ca8f1d21d2c0c9a7a5b264aba591819f6c23856333cf8f0c0f7fc59e67f | 596992 | 9C000 | 1320 | 44E977CB | 8 |

All four are PE32 with preferred base 00400000. Timestamps are header values, not release dates. Original offline first section range 00401000..007D9000; raw/virtual extent 3D8000, byte entropy 6.59. First section of original online has virtual extent 3D3000, raw extent 180A00, byte entropy approximately 8.0; several other sections also have high entropy and raw/virtual disparity. Do not interpret that transformed online image as ordinary native code or infer its address map from offline. Both game import tables name D3D9, D3DX9_27, DirectInput8 and DirectSound. This is API-level evidence only. No protection changes or execution undertaken. AOTI archive references match existing pinned hashes; its two online-named game files remain byte-identical. PSUC is a distinct newer optimized implementation, previously pinned in [PSUC.md](../../research/compatibility/PSUC.md). Its Library item was located but raw-byte access failed for this session; only prior verified PSUC receipts are used.

## RTTI candidate census

Independently reproduced the repository extractor's PE mapping, MSVC type-descriptor/COL/CHD/base-array validation and aligned locator-pointer/first-code-pointer census with a local read-only Python implementation. Pair using exact decorated name, subobject offset and constructor-displacement offset; compare hierarchy attributes and ordered (name, contained bases, mdisp, pdisp, vdisp, attributes). Code ranges for AOTI are the existing pinned research ranges; original offline range above. Reproduced existing AOTI counts 1885/1886.

| Reference | Candidate vtables | Unique pairs with original offline | Identical recorded hierarchies | Original-only keys | Other-only keys |
|---|---:|---:|---:|---:|---:|
| Original offline | 1586 | — | — | — | — |
| AOTI offline | 1885 | 1570 | 1543 | 16 | 315 |
| AOTI online reference | 1886 | 1570 | 1543 | 16 | 316 |
| PSUC | 1978 (prior receipt) | not measured | not measured | not measured | not measured |

Zero ambiguous keys in each of the three measured inputs. 27 matched keys have changed recorded hierarchy relative to AOTI offline. They belong to TAPEffect, TApc, TObjBurstTrap, TObjFixedBattery, TPlayer, TPlayerPad, TPlayerSender, TSubWeaponUnit, and TWindowYesNo. Shared RTTI is not proof of field offsets, vtable extent or method ABI.

### Reproduce with existing repository extractor

From repository root (private local path arguments, no executable committed):

```python
import sys
sys.path[:0] = ['research/aoti-offline', 'research/compatibility']
from extract_rtti import census
from compare_ui_profiles import identity, index, layout, EXPECTED_SHA, ONLINE_SHA
a = index(census(identity('/local/PsuOff.exe',
    'c933c5759a3290611a0e9bf8e303b5166f3862966ec0a821bd36ec136d4257c8',
    0x823000, (0x401000, 0x7d9000)), 0x401000, 0x7d9000))
for path, sha, size, end in [
    ('/local/PsuIlluminusOff.exe', EXPECTED_SHA, 0xab0000, 0x850000),
    ('/local/PsuIlluminus.exe', ONLINE_SHA, 0x8be000, 0x83d000),
]:
    b = index(census(identity(path, sha, size, (0x401000, end)), 0x401000, end))
    pairs = [(a[k][0], b[k][0]) for k in a.keys() & b.keys()
             if len(a[k]) == len(b[k]) == 1]
    print(len(a), len(b), len(pairs), sum(layout(x) == layout(y) for x, y in pairs),
          len(a.keys() - b.keys()), len(b.keys() - a.keys()))
```

This snippet describes the equivalent repository-based reproduction; the actual run used the independently implemented local reader, not a full checkout.

## Slot correspondence: cautionary examples

Preferred-image VAs. The current canonical 34 slots were inspected at the same offsets by matching decorated primary class names: 33 resolved to code-range pointers with matching recorded hierarchies; TCameraCore has no corresponding original-offline RTTI identity. This is an address census, not 33 proven method matches.

| Class / AOTI slot | Original vtable | Original same-offset pointer | AOTI offline method |
|---|---|---|---|
| TWindowSelectSirent +10 | 83316C | 557A50 | 57DF30 |
| TWindowCursor +10 | 832294 | 54F180 | 574F50 |
| TRadarMapFrame +04 | 835EE4 | 575460 | 59E190 |
| TWindowNumber +10 | 835284 | 56CE30 | 595CB0 |
| TQuestUnitTelop +10 | 856F98 | 62A840 | 648410 |
| TCamera +00 | 828140 | 473DE0 | 4885B0 |
| TWindowSelectSirent +C0 | 83316C | 4F1670 (RET stub) | 57DC40 |
| TWindowSelectSirent +E0 | 83316C | 454D60 (zero return, RET 4) | 57E0D0 |

### Status dispatchers establish different native virtual slots

Original shared text dispatcher 584230: CMP byte ptr [ECX+21h],3; conditional return; load vtable; JMP [EAX+144h]. Shared graphics dispatcher 584240 retains the state/field tests and tail-dispatches via +148h (FF A2 48 01 00 00). AOTI corresponding dispatchers 5AEB70/5AEB80 use +154h/+158h; previously verified PSUC dispatchers 5C1040/5C1050 use +160h/+164h. No need to guess offsets from class names.

| Class | Original vtable | Original text +144h | Original graphics +148h | AOTI text +154h | AOTI graphics +158h | PSUC text +160h | PSUC graphics +164h |
|---|---|---|---|---|---|---|---|
| TStatusDispItem | 837EA4 | 5885C0 | 588890 | 5B3020 | 5B3320 | 5C5530 | 5C5830 |
| TStatusDispEquip | 837BA4 | 5862C0 | 5864E0 | 5B0CC0 | 5B0EE0 | 5C31F0 | 5C3410 |

Original item +154h actually returns -1 (83 C8 FF C3); equip +154h reads [ECX+D8h] and returns. Neither is the specialized text method. Original +158h methods also have different entry shapes. Corrected slots come from native dispatcher operands, but full specialized method, callers, queue and object-field semantics remain to be verified independently.

### CProject lifetime

Original CProject vtable 82885C, scalar deleting destructor 47DD80. Read all 34 wrapper bytes; same instruction shape as pinned AOTI offline 4933D0, differing only in the two rel32 operands. Original complete destructor call 47DD83 -> 704750, allocator-provider call 47DD8F -> 702390. Preserves this, tests deletion flag [ESP+8] after saving ESI, optional free dispatch via +10h, returns this, RET 4. Both target addresses lie in original code range. Full complete destructor bodies, allocation/lifetime ownership, callers and native behavior not established by this wrapper.

## Admission and next work

Keep both original IDs zero-capability. Add verified original header classification and negative capability coverage separately in the existing selector; identity is not admission. Use original offline as the third playable-family target. Extend shared graphics/lifecycle and configuration evidence before broad UI, HighFPS, input and audio native bindings; use original dispatcher/field/call evidence, never an AOTI global delta. PSUC remains a distinct comparison column where prior receipts exist. Original online is a secondary transformed reference, not a release prerequisite.

Validation: actual archive bytes, SHA-256, header/section inventory, import table inspection via objdump, three independent RTTI censuses, same-offset pointer inspection, original status dispatcher bytes and deleting-wrapper bytes. No full repository test suite, Windows DLL build, installer changes or game execution. No fresh original-vs-PSUC direct census because raw PSUC bytes were unavailable.

## Follow-up — original layout recognition and renderer lifecycle

The existing shared selector now recognizes the two original header tuples above. Both profiles remain zero-capability; there is no runtime adapter dispatch for them. Launchers/settings apps remain unknown. Original AOTI admission and PSUC feature masks are unchanged. The host test retains its original six-argument CLI and optionally accepts four additional paths in this order: original PsuOff.exe, Psu.exe, online.exe, option.exe.

Tested exact committed identity header (blob 8c4faea427f068c1a16ba0a59f5f5cbb82e59595), host test (c1c4a9bea17998d9d96e9fc5689f0cb3ee185ae7), and fixture (5936477e92b15e79a0fbcdcfc8e950673d3775f1) with clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined, both with and without PSU_PRESENT_PRECISION. Each run: nine actual files plus one synthetic PSUC header, 70 header mutations rejected, every truncated header length rejected, all 32 requested feature bits masked for both original profiles. This is selector testing, not a full installer run.

### Native renderer boundary

Preferred-image VA, actual PsuOff.exe disassembly compared with existing PSUC renderer adapter and receipt:

| Role | Original PSU | PSUC |
|---|---|---|
| Final CreateDevice | 6E7032 | 7753F2 |
| BeginScene | 6F69B8 | 785308 |
| EndScene | 6F69C8 | 785318 |
| Present | 6F69D3 | 785323 |
| Reset | 6F6A0D | 78535D |
| Release | 6E74D9 | 775C99 |

Original factory pointer 9BB090; device pointer 9BB900; present parameters pointer global 9BB914. Factory call at 6E7E4E -> 77D276 (JMP through 7DB41C); file-backed import name at C22330 is Direct3DCreate9. Native IAT contents are resolved at load time; do not use the disk thunk value as a runtime guard. Preliminary creation at 6E6FAB, GetDeviceCaps at 6E6FE1 (device slot +1Ch), preliminary Release at 6E6FEC and final CreateDevice at 6E7036 retain the same basic lifecycle structure. The final creation uses IDirect3D9 +40h, BeginScene/EndScene device +A4h/+A8h, Present +44h with four null arguments, Reset +40h with the already-pushed presentation pointer, Release +08h and clear device global. Original reset additionally checks 9BB9B4 bit 0, 9C0228 latch, and Present result; do not invent a new reset owner.

Run `python research/compatibility/verify_original_renderer.py /local/PsuOff.exe`. Exact verifier blob 532c69cc62c2c1ecdb08d5615822c753806dd6fb ran successfully with an independent local PE reader, eight spans, six candidate boundaries, all 360 individual byte mutations rejected. No original adapter or writes admitted. The rest of the render hook dependency closure, alternate feature requests, mapped plan/rollback, native link and Windows tests remain pending. This batch is separate from the PSUC resolution reconciliation (#167), which also uses F17/F18 numbering.

## F20–F21 — direct PSUC comparison, shared renderer and resolution adapters

The PSUC upload is now mounted and usable. SHA-256 matches the pinned e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda. This supersedes the earlier access limitation, not the earlier evidence.

Independent RTTI census using the same local reader: original offline 1,586 candidates, PSUC 1,978, 1,573 unique pairs, 1,544 identical recorded hierarchies, 29 changed, 13 original-only and 405 PSUC-only keys, zero ambiguous keys. In addition to the nine changed class names against AOTI, PSUC changes TWindowCharaMakeEdit. Original reference vs PSUC is now an actual-file comparison.

### Shared renderer

Both PSUC and original offline use the same `prepare_profile_render` staging routine. PSUC guard/write arrays and native addresses are unchanged. Original offline uses 18 guards and six write sites (338 total checked bytes). The long static receipt spans are divided into at-most-32-byte guards, excluding the six separately verified complete write spans. Exclude the two file-backed import metadata spans from runtime checking: the import slot is resolved at load time. Keep the factory-call and JMP-thunk code guards. Both adapters retain the original argument pushes and redirect to the same six typed stdcall callbacks. No parallel COM owner, no presentation precision on original, no graphics feature admission.

`PSU_ENABLE_ORIGINAL_RENDER` is an explicit integration-only compile definition. With it, original offline has only FEATURE_RENDER (mask 00000008); without it, original offline remains forwarding-only. Original online always remains zero-capability. Original renderer selection is wired to the existing shared installer, not a second transaction. The legacy AOTI banner is suppressed on a successful original profile installation just as for PSUC. No build-script default changed. The new dispatch and proxy log change have not yet been exercised by a complete dispatcher harness or linked Windows DLL. Do not enable the flag in a shipped package before E's combined gates.

### Original resolution binding

The original stock six-pair table is at 007DDD50, slot five at 007DDD78, byte-identical to the native table at PSUC 0086FDD4. Two original readers:

| Role | Original PSU | PSUC |
|---|---|---|
| Device dimensions | 006E7E11 | 007765A1 |
| Window rectangle dimensions | 006E83B6 | 00776B46 |
| Settings resolution index field | +62Ch | +630h |

Both use unsigned six-entry bounds and eight-byte indexing, fall back to 640x480 when index is out of range. Device reader publishes width and height to 9BB8F0/9BB8F4. Window reader writes selected dimensions to stack rectangle. Four reader spans (87 bytes) plus all 48 table bytes checked; only the eight-byte slot-five update is staged. Original accepts stock table only. The exact shared table policy from #167 is reused (blob 8695314e5a86eb09dd9ceca26d9dbfb2036e61a9), not another implementation. The original resolution adapter is tested but intentionally not dispatched/admitted yet: reconcile with #167's shared selection and settings ownership before enabling. No native UI-scale or FOV claim.

### Actual-file host tests

From repository root (Linux host, no game execution):

```sh
clang -O2 -Wall -Wextra -Wno-unused-function -Wno-int-to-pointer-cast \
  -fsanitize=address,undefined tests/render_profiles_host.c -o /tmp/render-profiles
/tmp/render-profiles /local/PsuOff.exe /local/PSUC.exe
```

Results using actual private PE copies mapped from sections:
- Original renderer: 24 checked spans, six staged and committed writes, 338 pre-stage mutations and 338 post-stage stale-byte mutations refused without writes; six missing target cases, six flush fault rollbacks, cross-feature dependency conflict refused.
- PSUC renderer: identical staged hook shape, 24 checked spans, 291 + 291 mutation rejections, six missing target cases, six flush fault rollbacks, cross-feature conflict refused.
- Original resolution: seven valid display sizes (including 1366x768, ultrawide and 8K), eight invalid pairs, 15 checked spans, 135 pre-stage + 135 stale-byte rejections, modified AOTI table rejected. 32 combined renderer/resolution plans across four dimensions, both staging orders and all four enable combinations; 112 injected flush failures restore the complete mapped image exactly. Host tests compare the full private mapped image and validate rel32 destinations and retained pushes. Native hooks and Win32 API operations are mocked.
- Identity host gate reran with ten actual files, no synthetic PSUC. Four modes (both precision flag values crossed with both original integration flag values), each passed 70 header byte mutations, truncated-header refusal, 32 single-bit capability tests. Exact local selector/test blob hashes match the committed versions.

Exact tested source blobs: shared staging fbbb9c3502a56e7a997a65ce4260fc4bfde3fc8b; PSUC binding 1d3a36d87b7990321e08ddfe470321d86ad9d517; original renderer 6377b61d46a1ecef85cd10a1b49ff89ec793210e; original resolution fb883a5d46d80f0a6c8cac3103778fb964c40909; test 4b9a2d9e66356cc3f04ebf369033e1ab52f8ef55; planner d4de4545d9179b951c8b8b09c780a55871ddafd4; journal 73f604b9ba3eb9daec9c286108d587460729ad37; display domain be665e5aa63f26248516373e15aa42704631480f; identity header 5ebafa141f37193e2ac780db9d84d992620371a1; identity test c61438d97a546116ab71037dca75f5b00ff7dc98. Full repository/dispatcher test, native link and Windows runtime remain outstanding. All executable files stay private.
