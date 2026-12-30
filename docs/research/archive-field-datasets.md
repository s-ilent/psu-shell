# Complete historical field task and callback datasets

Archive recovery pass 16, 2026-12-16. Extends [field task tree](archive-field-task-tree.md), [task execution](archive-task-execution.md) and [RTTI census](archive-full-rtti-census.md). These are normalized historical observations, not a fresh runtime capture.

## Preserved datasets and verification

| File | Rows | SHA256 |
|---|---:|---|
| [archive-field-task-nodes.tsv](archive-field-task-nodes.tsv) | 346 | 7eff9ee1f8053f7bacedcd6fe099ae71ee1cf8c26b17e0c6bdb47509a5ca1423 |
| [archive-field-task-vtables.tsv](archive-field-task-vtables.tsv) | 136 | 274777c08e55e0df0123ee39d3db71efad8c588a960081c92b73faee435647c6 |
| [archive-field-b15-callbacks.tsv](archive-field-b15-callbacks.tsv) | 93 | 78e9f4c63e4294cc1ad326e4b7d717a7fa8939610c7d80762afe9d5dc8aa967d |

Source task capture tasks-field.json SHA256 fb036ca753490ea006ad51f9b5479c33a41ee19dc956affbb1f40b11ea5a5743. Callback source track-b/field-b15-audit.json from psu-track-b-b23-vertex-reset.zip SHA256 69b62cb97a57faaff45f809f0537184a68da559346d0b5ba8e545514a4e41223. All three committed blob hashes exactly match independent regeneration from the recovered local sources: 88ca72ad04af79baae04c0645259bae9a4d2d54a, 739d4f6a245be166a22d9c2fab9bbe6b2af1357f, cff2155509755e94bd597cb0db01da4cd8ff0b22 respectively.

Node IDs are one-based capture traversal ordinals, not native IDs or heap addresses. Zero denotes the synthetic root in parent_id and null in sibling/child fields. All original relationships and ordering were checked by recursively following the linked child/sibling chain; 346 distinct nodes visited in exactly the recorded order. All five snapshots have identical topology and class/slot identities. Preserve each flag word separately. The vtable table is sorted by preferred-image VA and joins to the node table on task_vtable_va. Each row records the exact decorated class name, number of instances in the capture, and eight virtual entry VAs. All 136 identities match the regenerated RTTI census. Fresh read-only check of all 1,088 entries in the pinned offline executable yielded zero mismatches.

## Additional derived observations

27 of the 136 observed task-class identities use displaced task-subobject vtables (109 zero offset). Nonzero complete-object offsets: +4 three, +8 one, +0x10 one, +0x18 sixteen, +0x20 three, +0x28 one, +0x13C one, +0x2B8 one. This further confirms that primary RTTI vtable alone is insufficient to join a live scheduler task. The complete executable census has additional displaced task classes not present in this field.

| Flags over five snapshots | Nodes |
|---|---:|
| 0100 in all five | 98 |
| 0400 in all five | 92 |
| 0000 in all five | 77 |
| 0400,0500,0400,0400,0400 | 38 |
| 0108 in all five | 17 |
| 0100,0000,0000,0000,0000 | 15 |
| 0000,0100,0000,0000,0000 | 5 |
| 0520 in all five | 4 |

58 nodes have a changing flag word. Snapshot 2 has 38 instances with 0x0500, absent in the other four. 15 post-effect/radar tasks transition from 0x0100 to zero. Flags in the last three samples agree. These are observed state patterns, not atomic transitions or a complete lifecycle.

Distinct target VAs across the eight observed task slots: 329, including common RET 005E9310. Non-RET entries per slot across distinct class vtables are 136,110,30,33,57,26,14,13 respectively. Counts of corresponding captured task instances are 346,306,76,202,222,175,141,140. Non-RET is not an assertion of activity, purity, successful execution or distinct function ownership.

## B15 callback table

Each row is the archived group/adapter/task-vtable signature, reported instance count, sample count, median/p95/maximum duration (milliseconds formatted to six decimals), observed flags and identity source. This preserves the entire summarized inventory without the original runtime pointer records. 93 rows, 40 groups, 64 task-class identities, 5,686 sampled callback pairs. 91 rows join directly to the separately recovered field task vtables; two (TLandDisplayerHevenTask and TStatusDispPlayer) join via static RTTI. The captures need not describe the same scene or same task instances.

67 signatures use 00554190, 24 use 005541C0, two use 005541F0. Groups 12 and 21 each contain 1,719 samples; group 57 contains 879; groups 5 and 14 have 334 and 330 respectively. Samples do not establish total frame cost or GPU time. Reported instance counts are historical audit fields, not inferred unique simultaneous objects.

874 before and 874 after queue observations: after removing the two captured pointer-position words (indices 0 and 3), all after tuples are (0,0,0,0,0). 17 distinct before tuples, all ending in 1, with second queue counter words zero. 50 before tuples have all four preceding numeric words zero. Do not treat these observations as proof of an empty queue on every frame or assign unverified meanings to tuple fields.

891 font samples all share one recorded context identity. Observed word 12 is consistently 60 and word 11 plus 60 times word 14 equals 120000 in the recorded samples. Word 14 ranges 0–161. This is a relationship among recorded words, consistent with the existing 60-byte deferred glyph record research; it is not evidence that every possible font object has that layout or capacity.

## Remaining archive access

The newly located psu_file_unobfuscator.zip, ga_window.zip, PSUC_360_UI_extracted.zip, gems-main.zip and psu_dof_implementation.zip all explicitly failed raw materialization for lack of an authorized path. Their contents were not inferred from filenames. No original game asset, raw capture, runtime pointers, new patch or build committed.
