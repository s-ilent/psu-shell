# AOTI deferred font rendering and ownership

Track A/F #1/#82. Pinned offline and online executable identities from compare_ui_profiles.py. This is read-only native correspondence, not runtime support. Ten complete paired method bodies match after checking every listed call target and relocated operand and comparing a fixed digest of the normalized bytes. The differing input helper has independent full-body digests rather than a normalized equivalence claim.

| Native component | Offline | Online |
|---|---|---|
| Glyph enqueue | 4B6F10 | 4B6D70 |
| Pool reset | 4B7130 | 4B6F90 |
| Deferred glyph draw | 4B7180 | 4B6FE0 |
| Main layout | 4B8090 | 4B7EF0 |
| Alternate layout B | 4B87C0 | 4B8620 |
| Alternate layout C | 4B8BC0 | 4B8A20 |
| Move text helper | 4B7A60 | 4B78C0 |
| Title text helper | 4B7AA0 | 4B7900 |
| Shared window text wrapper | 5672A0 | 567BC0 |
| TSubTitle text method | 557050 | 557B20 |
| Character input text helper (different ABI) | 4B78A0 | 4B7700 |

## Queue, stack and render identity

The enqueue bodies are byte-identical, ECX queue, ESI list index, 17 stack dwords, RET 44h. Count at +58 is checked against 2000, next pointer +54 advances by 3Ch, remaining bytes +4C reduced by record size +50. Record position/data and linked list assignments match. Pool reset calls native glyph draw and restores the pointer and count; do not infer font asset identity from this alone. Both layout engines pass the queue subobject at manager+13C. In the draw method EDI manager, ESI current glyph record, native 0B8h locals and three saved registers, RET 4. Two cdecl primitive submissions, 4 vertices with original ESI retained: offline 4B73DA/4B75E5 -> online 4B723A/4B7445. This establishes compatible record/queue identity for the existing enqueue/draw adapters (not every producer's owner).

All three enqueue calls: 4B874E -> 4B85AE, 4B8B78 -> 4B89D8, 4B8D82 -> 4B8BE2. Main layout reserves E4h locals, four registers, pushes 44h arguments and the enqueue return address, so caller return offset at enqueue entry = 13Ch. B reserves 80h locals, three registers and the same 44h argument area, return offset D4h. C reserves 1Ch locals, three registers and 44h arguments, return offset 70h. Main, B, C RET 48h/44h/28h respectively. Recursive layout call 4B8463 -> 4B82C3, returns 4B8468/4B82C8; additional 140h frame unchanged. Shared wrapper reserves 48h locals, two registers, 48h layout arguments plus return, hence 9Ch wrapper-parent offset. Layout return 5672EF -> 567C0F. Move/title helper inner returns 4B7A94/4B7AE1 -> 4B78F4/4B7941; 5Ch/60h frame extensions remain. This is static stack arithmetic at verified native calls; the caller-return whitelist and other parent frames still need porting.

TSubTitle primary vtable 8B536C/89E0D4, +8 text method. Full 1E8h body matches, including CSD cast and measured-width arithmetic, local frame layout and final shared wrapper call at 557204/557CD4, return 557209/557CD9. Existing subtitle anchor offsets 20h/24h cast XY, 18h measured width, 28h/2Ch final layout XY correspond. Other subtitle dependencies (asset and font metrics semantics, native timing and full owner state) remain to validate. Twelve matching float constants including 0.5, 2.0, 1/256, 1/16, 640 and 0.01; full 16-dword F000..F00F color table matches at 886D30/86F828. This is not proof all referenced globals or transitive callees have the same semantics.

The character-input helper differs: offline EAX copied to EBX and ECX copied to ESI; online EBX sourced from stack +74h after saving EBX, EAX copied to ESI, later stack reads shifted by 4. Both reserve 50h locals plus four registers; plain RET. Inner layout calls at 4B797F/4B77E1 and 4B7A49/4B78AB are independently checked; inner returns 4B7984/4B77E6 and 4B7A4E/4B78B0. Do not reuse the offline input caller ABI or assume caller cleanup without independently recovering each online caller. All input caller candidates remain unresolved.

## Producer inventory

GNU objdump linear decoding, using the existing conservative context matcher. Not a control-flow census. The 276 sorted offline wrapper return sites agree with the current font_queue.inc inventory (main 483aabb, blob 701dad3545547b926e5bdc693d672be888fb5ef2; FNV-1a of space-joined six-digit lowercase returns 3b7e5971). One extra online wrapper call and one extra input helper call demonstrate why order is unsafe. Eight body-level call receipts across the selected four destinations; the pool reset and deferred renderer bodies are separately verified. Strong candidates are not admitted patch sites.

| Group | Offline direct calls | Online direct calls | Body receipt | Strong context | Unresolved offline |
|---|---:|---:|---:|---:|---:|
| Shared wrapper | 276 | 277 | 1 | 256 | 19 |
| Main layout | 51 | 51 | 4 | 44 | 3 |
| Enqueue | 3 | 3 | 3 | 0 | 0 |
| Input helper | 20 | 21 | 0 | 0 | 20 |

20 online wrapper calls remain unassigned. All 350 offline call sites checked against actual rel32 targets, and each selected online candidate checked; no duplicate selected destinations per group. No assumption that all 51 main-layout or 20 input calls require hooks.

## Reproduction

    python research/compatibility/verify_font_profiles.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --output /local/font-profiles.json
    python research/compatibility/test_font_profiles.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe

Local pinned run: ten paired bodies (5568 bytes per build), 48 explicitly checked direct-call pairs, 79 absolute operand pairs, independent character-input body hashes (438/440 bytes), 12 float constants, 64-byte color table and subtitle slot; all 6135 individual dependency-byte mutation cases rejected (one adjacent-method boundary is counted in both body tests). Clean rerun accepted. Generated JSON local only. No native patch writes, DLL or runtime profile admission. No Windows or combined installer test. Original PSU still missing. Continue by mapping owner-specific wrapper callers, native font asset/metrics and SDF integration dependencies, and input ABI separately. Shared runtime profile selection remains E/F-owned.
