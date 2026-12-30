# Native task execution and field rendering — recovered early Track B audits

Archive recovery pass 3, 2026-12-16 (Adelaide). Companion to [field task tree](archive-field-task-tree.md), [archive index](archive-game-systems.md), [native timing](../../research/aoti-offline/TIMING.md), [replay passes](../../research/aoti-offline/HIGHFPS-REPLAY-PASSES.md) and [renderer design](../../graphics/research/RENDERER-DESIGN.md). This restores original engine evidence from early timing work, not old injected code or an alternative architecture.

## Sources and verification

Library files recovered as raw bytes:

| File | SHA-256 |
|---|---|
| psu-track-b-b11.zip | c1f1b4ff6cc76fecd7d72f7489bacc2b24e221d617a3b35883532dfd4fc7dd10 |
| psu-track-b-b12.zip | 04ba12bf6dfc63e707a3948dd46fd1d58a85ce9eaea8884e5bd06bde938abba6 |
| psu-track-b-b16-replay.zip | aa6361e7bb7fb23ee42aba9936f4a6f19e2cd99862d86a73797a1ff54f7e1f85 |
| baseline60.csv | 3c38d4d6e45f7e62d043e67d9cf23ec759cce8776c7b9b1d7fa28948aae01d35 |
| field-vtables.csv | c9034c2467814cd86009ea02959f6c09563cb41e09ddc1499e06728ba85b0e9c |
| tasks-field.json | fb036ca753490ea006ad51f9b5479c33a41ee19dc956affbb1f40b11ea5a5743 |

Also recovered B0 and B1, original passive diagnostic sources and README reports, and the owner-supplied PHANTASY STAR UNIVERSE Illuminus.zip. Extracted PsuIlluminusOff.exe has SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32, matching canonical reference. All native addresses below are preferred-image VAs.

Fresh verification: independent Python PE-section read of the 1,088 distinct (vtable, byte offset, method address) tuples in the five field snapshots: **1,088/1,088 exact match**, 136 vtables, no mismatches. This independently reproduces B1.1 field-audit.json. 0x005E9310 contains C3 (plain RET) in the verified image. GNU objdump inspection of 0x553F60–0x5540B4, 0x554190–0x554215 and 0x5547C0–0x554870 confirms the task flag/dispatch relationships below. This is not a revalidation of every historical claim, task object identity, or Windows execution.

## Task structure and traversal

B1 task walker read the fixed root object at 0x00D61C48, vtable +0, flags WORD +8, sibling +0x10, first child +0x18. The three fields and vtable dispatch are independently visible in the rechecked traversals. B1 also reports state global 0x00D532F8 and callback table 0x0096BD6C, 16-byte records, state index 0–12; see current timing map for upper frame behavior. Original state-5 callback 0x004699B0 calls two update coordinators, draw A/B, conditional late traversal and lifecycle maintenance. Earlier B1.1 report identifies 0x469A85 virtual +0x34, 0x469ACF cleanup and 0x469AE8 -> 0x763850; these latter edges are historical, not freshly verified here.

| Recursive routine | Verified behavior |
|---|---|
| 0x553F60 | Walk children; when flags & 2, call slot +0 with stack argument 1. When bit 1 is set without bit 2, set bit 2 and recurse. Saves next sibling before possible destruction. |
| 0x553FB0 | Primary update +4. If low five bits clear, call then recurse. Otherwise bit 4 causes child bit-1 propagation via 0x553F30 then is cleared; low-byte mask 0x1B gates the alternate call without recursion. |
| 0x554030 | Secondary update +8: clears 0x200 if set, sets 0x100, then low-byte mask 0x83 gates method and recursion. |
| 0x554080 | Late processing +0x1C, skipped with low-byte mask 0x1B. |
| 0x5547C0 | Recursive draw variant A: skips mask 0x223, calls +0xC if 0x100 set and clears it; calls +0x10 if 0x400 clear, then recurses. |
| 0x554820 | Same as A except drawing slot +0x14. |

This resolves prior uncertainty over flags: 0x100 is a preparation condition consumed by drawing; 0x400 suppresses particular draw calls but does not by itself prevent child recursion; 0x200 is cleared in secondary update. Bits 1 and 2 participate in deferred lifecycle cleanup, with +0 used for the destruction path. Do not assign original enum names or generalize semantics of all bits. The 0x223 mask is specifically on the two recursive drawing variants, not all rendering.

The ordered render dispatcher uses three common task adapters:

- 0x554190: preparation (+0xC if 0x100, then clear), then +0x10 if 0x400 clear.
- 0x5541C0: same preparation then +0x14.
- 0x5541F0: same preparation then +0x18.
- Each obtains the task from the stack argument, sets ECX for virtual calls and tail-jumps to the selected method when eligible. These adapters do not perform the same 0x223 mask check as the recursive variant.

Of the 136 distinct captured vtables, 26 entries at +4, 106 at +8, 103 at +0xC, 79 at +0x10, 110 at +0x14, 122 at +0x18 and 123 at +0x1C equal the verified RET stub. Counts refer to distinct vtables, not instances. This gives a useful negative indicator for selecting future subsystem investigations but says nothing about indirect method calls or inherited behavior outside those slots.

## Recovered ordered callback census (B1.4 / B1.5)

Sources: track-b/field-b14-audit.json, track-b/field-b15-audit.json and track-b/README.md in B16. These are derived historical runtime summaries, not raw event capture. Both have identical 56-entry ordered group sequences across every complete ordinary frame. B14: 866 complete frames, 864 with one successful Present, two with ten. B15: 874 complete frames, 873 with one successful Present, one with ten; 883 successful Present calls in total. B15 README reports 80,456 events, 5,686 paired callbacks, 93 group/adapter/vtable signatures, no dropped or unmatched events. Callback sampling is first capture frame and every 60th frame, not all draws.

Group order (both captures): 2,4,5,8,9,10,11,12,13,14,15,17,18,24,25,23,19,20,21,22,26,27,28,29,30,31,32,33,35,36,37,38,39,40,41,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63. This is empirical order, not numeric sorting and not a complete static inventory of possible groups.

Joining the B15 audit's vtable identities with the field tree maps 91 of 93 signatures. The two absent vtables were identified afresh using the original PE's MSVC RTTI locator/type descriptor:
- 0x008B4D98: TLandDisplayerHevenTask (literal spelling), COL 0x00917AA4.
- 0x008BEDBC: TStatusDispPlayer, COL 0x0091BAA8.

The table preserves all 93 sampled signatures across 40 groups. A, B, C denote the verified common adapters +0x10/+0x14/+0x18 respectively. Names are captured RTTI labels with MSVC encoding removed. A callback may skip its final virtual method or execute without drawing; this is not proof of visible effect activation, shader use, exclusive render group purpose or runtime timing across all game states.

| Group | Observed class / adapter |
|---:|---|
| 2 | A: TItemManage, TPlayerPad |
| 5 | A: TLandDisplayerHevenTask, TLandDisplayerTask |
| 8 | A: TShadowVolumeDraw |
| 10 | B: TShadowVolumeDraw |
| 11 | A: TItemManage, TPlayerLODModelShader |
| 12 | A: TObjCureMachinePP, TObjDoor, TObjSavePoint, TObjUnbreak, TObjColliBlock, TObjColliChair, TObjColliEvent, TObjColliGoalWithEvent, TObjColliStartWithEvent, TObjNpc, TObjLODModelPlayer, TObjModelShader |
| 13 | A: TPlayerPad |
| 14 | B: TLandDisplayerTask |
| 15 | B: TItemManage |
| 19 | A: TTransparent |
| 20 | B: TPlayerLODModelShader |
| 21 | B: TObjCureMachinePP, TObjDoor, TObjSavePoint, TObjUnbreak, TObjColliBlock, TObjColliChair, TObjColliEvent, TObjColliGoalWithEvent, TObjColliStartWithEvent, TObjNpc, TObjLODModelPlayer, TPlayerPad |
| 22 | B: TTransparent |
| 24 | A: TDynamicEnvMap |
| 26 | A: TVolumeShadow |
| 28 | B: TVolumeShadow |
| 29 | A: TBlur |
| 31 | B: TBlur |
| 32 | A: TGlare |
| 33 | A: TPlayerPad; C: TItemManage, TPlayerPad |
| 35 | B: TGlare |
| 36 | A: TScreenSwing |
| 38 | B: TScreenSwing |
| 39 | A: TDepthOfField |
| 40 | A: TScreenFog |
| 41 | A: TLensflare |
| 46 | A: TCinemaScope |
| 47 | A: TWindowLockOn |
| 48 | A: TWindowFPS, TRadarMapManager |
| 49 | A: TRadarMapMaskDisplayer |
| 50 | B: TRadarMapManager |
| 51 | A: TRadarMapManager; B: TRadarMapPlayerDirection |
| 52 | A: TCutInChatSystemTask |
| 56 | A: TWindowCtrl, TFukidasiCtrl |
| 57 | A: TObjNameBoard, TTextInputTask, TWindowActionPalette, TAPEffect, TWindowAP, TWindowAPSmallHelp, TWindowAPHelp, TWindowCP, TWindowKeyCtrl, TWindowKey, TBroadCast, TStatusIcon, TMainMenu, TVitalGaugeMain, TVitalGaugeParty, TVitalGaugeSub, TWindowLockOnInfo, TStatusDispPlayer; B: TObjNameBoard |
| 58 | A: TInfoIcon, TVitalGaugeDrawManager, TShadowBoard, TIconManager |
| 59 | A: TFontManager |
| 61 | A: TYPDEvent, TWindowScreen, TFadeSystem |
| 62 | A: TQuestEvent |
| 63 | A: TQuestUnitTelop |

Of particular cross-track interest: YPD event dispatch occurs after the ordinary font group in this capture, not necessarily in the same order as particle simulation. Quest Event and Unit Telop occupy the last two groups. TDepthOfField is registered in group 39 but whether the final draw ran or produced pixels remains unresolved. TPlayerPad and TItemManage appear in multiple phases. These are task class/group relationships, not authoritative semantics for particular item/combat systems.

B15 captures 1,748 queue samples (before/after on each frame). The two transient lists are empty after flush in all 874 frames; second queue empty before each flush. Earlier report identifies 0x4F3496 -> 0x555500, with 0x555650 clearing both counts and linkage after consumption. Font flush 0x4B7130 resets queue bookkeeping; existing FONT.md and replay notes take precedence for exact validated fields. No pointer-only queue restoration or repeated callbacks justified by this record.

## Native 60 Hz baseline

Recomputed from raw baseline60.csv (8,073 asynchronous read samples), both configured engine and device rate 60 throughout:
- 19.9646821 s elapsed by host QPC.
- 1,124 engine tick advances and 1,124 observed native limiter QPC advances, 56.30 Hz mean.
- Median observed limiter interval 16.76675 ms; 17 intervals >25 ms, four >100 ms.
- These are historical observations of the counter and limiter, not actual Present count or monitor scanout. Missed polls may hide limiter executions, and no baseline30.csv was recovered in this pass.

## Camera audit (B1.2)

Recovered B12 camera-audit.json and README; the original camera-field.jsonl was not found, so these are reported derived results, not a fresh reanalysis of raw matrices. 4,266 samples, 4,258 valid, 14.9991926 s, 896 tick advances (897 distinct ticks), 790 successive matrix changes, one camera object and one projection variant. **102 tick groups contain multiple matrices**, so simulation-tick identity alone cannot establish immutable camera state. Reported row-vector view convention p = -t R^T, forward = -third column of R; maximum orthogonality error 3.751e-7, determinant error 3.654e-7, forward-vector error 2.981e-7. Historical camera reconstruction tests report max absolute round-trip error 0.000179 including translation. This does not establish all camera modes or cut behavior; current TIMING.md describes separate native camera and light refresh ownership.

## Disposition

Add this as a companion historical reference, not a replacement for the current renderer design or timing ledger. No runtime code, raw capture, proprietary assets, executable, or old injection source committed. Main tree 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 has no field-audit or field-vtables source artifact in its path listing. Relevant main timing, replay, font, renderer and Track B narrative pages inspected; some wrapper facts already present, so this document records the missing census, provenance, flag details and cross-system connections together. Pending feature PRs may contain overlapping observations. No Windows test or build run. B30/B31 archives, native-research ZIP and modernization handoff remain blocked by Library raw-byte materialization; do not claim their contents.

## Raw B15 follow-up

[Pass 30](archive-b15-b19-raw-camera-receipts.md) recovered the original v2 B15 stream and reproduced the full archived audit object exactly. It also distinguishes the two exceptional camera publication frames and their three camera owner runs. The earlier report-only limitation for B15 is superseded.
