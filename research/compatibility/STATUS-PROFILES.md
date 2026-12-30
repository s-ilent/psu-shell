# Item/equipment status ownership — all three available builds

Track A/F #1/#82. Compare pinned offline, earlier AOTI online and supplied PSUC.exe. Existing status icon sidecar (#67) is the reference policy. These are static native receipts and a machine-readable mapping, not runtime profile admission.

| Component | Offline | Online | PSUC |
|---|---|---|---|
| Item vtable | 8BDCFC | 8A6AB4 | 8D99CC |
| Equip vtable | 8BDB54 | 8A690C | 8D968C |
| Specialized text slot | +154 | +154 | +160 |
| Specialized graphics slot | +158 | +158 | +164 |
| Item graphics | 5B3320 | 5B3E20 | 5C5830 |
| Equip graphics | 5B0EE0 | 5B19E0 | 5C3410 |
| Common update | 5B3CC0 | 5B47C0 | 5C6160 |
| CSD update return | 5B3D7C | 5B487C | 5C621C |
| Queue pointer global | D5E8B8 | B64AD8 | B9E4D0 |
| Template | 5C0BA0 | 5C1670 | 5D36C0 |
| Append | 5C0B60 | 5C1630 | 5D3680 |
| Rating strip | 5C0EE0 | 5C19B0 | 5D3A00 |
| Geometry builder | 5C1A00 | 5C2500 | 5D4550 |
| Low geometry call | 5C19AF | 5C24A9 | 5D44F9 |
| Low raw draw call | 5C19C5 | 5C24BF | 5D450F |
| Normal-path flush call | 5C19D8 | 5C24D2 | 5D4522 |

## Common policy and ABI distinctions

Eight complete bodies compare exactly after checking each explicitly listed operand and then normalizing it: template, append, rarity stars, star color selection, geometry, shared status update, text dispatcher, graphics dispatcher. 1589 bytes per build, 16 absolute, 15 rel32 call and 4 virtual displacement triples. Other 16 spans are independently hashed, including item/equip methods with switch tables, raw loop tails and cast accessor; no body equivalence claimed for those. All six owner vtables' five relevant slots checked (30 pointers). Shared update retains control at +88, project at +90, cast at +A8, cached origin +CC/+D0 and tint +D4; PSUC virtual calls at +148/+16C replace +13C/+160. Its CSD update call at 5C6217 and cast accessor at 5C625B establish producer identity. The cast accessor loads +2C, forwards output pointer and RET 4. These receipts do not validate every transitive native callee or the full owner_list_scope policy on online builds.

Template uses 12 words with native scale 1, default clip 0,0,9999,9999 and depth -1. Append takes one stack record pointer, caller cleanup, uses queue count +24, data +28, cap 255, 48-byte stride. Star helper EBX template, one stack rating argument, plain RET, sets ID 89 and appends up to 15 records; pitch 14 and Y offset 108 verified across all three. Original color branches preserved (including use of queue +30); seven float constant triples checked. Geometry ABI identical: EAX atlas record, EDX icon record, ECX output, ESI viewport, one stack atlas dimension, RET 4. Low atlas uses ID 0..999, high atlas 1000..1999 with +2C flag test. No queue mutation required by our shared sidecar.

**Caller register difference**: at the low geometry call offline EBX contains queue and EBP is loop index. In online and PSUC EBP contains queue and EBX is loop index. EDI remains byte offset and EDX record in all three. Existing naked hook uses PUSHAD saved EBX [frame+10h]; online adapters must read saved EBP [frame+8h] instead. Do not read the adapter's newly assigned EBP as the queue. Profile map exports the saved offset, along with exact call sites. Flush clears queue count only after normal completion; early exit remains untouched. The current runtime adapter is offline-only. Do not claim the PSUC raw renderer and full resolution/owner dependencies are admitted solely from these loop receipts.

## PSUC additional rating graphic

Item/equip defaults now converge on shared helper 5C7F10 (calls 5C58D9 / 5C3538). Template EAX, owner ESI, plain RET. It computes Y from +D0 plus 108, reads flag byte +1EF bit 0. If set, it calls owner virtual +50 with local output pointer, adds cached +CC to its X, subtracts 18 then 4, sets ID 1163 at 5C7F46, and appends at 5C7F5B via 5D3680. Then native rating starts again at cached +CC, with signed byte +1EC incremented, calling 5D3A00 at 5C7F75. In the older builds the item/equip fallback calls the rating-strip helper directly. The new icon's art/semantic meaning is not inferred. It belongs to the high-atlas branch, not the 34-ID low-atlas status filter. No blanket ID-based rule or high-atlas expansion; need separate ownership proof for it and other PSUC-specific producer variants. The older 34-ID set is not yet verified exhaustively for the two non-reference clients.

## Validation

Run from repository root:

    python research/compatibility/verify_status_profiles.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --psuc /local/PSUC.exe --output /local/status-profiles.json --mutate

Pinned run passed. 7458 individual method/loop byte mutations across the three images rejected, then clean retry passed. The mutation sweep covers body and independent span bytes; it does not separately mutate all table slots and constants. 23 additional direct call edges independently checked. The generated JSON exports 17 native values per build plus the extra PSUC high-atlas ID and common body receipts; kept local. No runtime code, new hooks, full DLL, mapped combined installer or Windows game tests. Original PSU remains unavailable. Coordinate #89 and Track E's shared selector; don't duplicate the proxy. Next port requires full 34-ID producer census, PSUC raw rendering and owner-list admission receipts, and appropriate register adapters.
