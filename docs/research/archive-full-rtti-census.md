# Full native RTTI census recovery and task-subobject coverage

Archive recovery pass 8, 2026-12-16. Supplements the [field task tree](archive-field-task-tree.md), [task execution](archive-task-execution.md) and subsequent game-system topology notes.

## Complete archived index validation

The indexed Library PSU-AOTI-RTTI-Census.json was scanned with an anchored search for every top-level name field, paginated at 100 records, extracting the complete-object locator, hierarchy/type descriptor, first method, constructor displacement, subobject offset and vtable VA. All 1885 records were parsed successfully, with unique vtable VAs. 1168 distinct decorated type names, 1168 primary and 717 secondary vtables. All 439 selected vtable records in main evidence/coverage/rtti-vtables.json (219 class keys) matched by vtable VA, locator, first method and subobject offset; no missing or conflicting records. Main ref 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54.

The subsequent bulk export to GitHub was blocked by tool failures, so the archived TSV itself is **not** claimed committed. Instead, independently regenerated the full original census from the actual pinned PsuIlluminusOff.exe extracted from graphics0826.zip using the existing repository extractor. The archived copy of extract_rtti.py from psu-shell-dev-4797b386da72bbad016be9d2172ed4bd40fc4935.zip has Git blob 94eb7b1894ef8fae7cb644f6d7f38522f7f8cb8f, identical to main's current extractor; SHA256 9c31d8328c9d106e8912eb0ecd6848f8d77f82324f27657bd9bac67f044a68fe. This is a fresh read-only execution, not a second hand-built RTTI parser. Executable SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32.

Regenerated census JSON: 3,390,456 bytes (same size as indexed original), SHA256 c1a17c94bd5e364649fb6178a9375c231205e89d046e5619d2f2ca9ca70d8c0b. Exact archived JSON raw hash unavailable; do not claim byte-for-byte equality based on size and aggregate counts. Fresh extraction exactly reproduces all aggregate counts above. 1168 distinct type descriptors and 1168 distinct hierarchy descriptors; one primary table per distinct type. All 4472 base descriptors in primary records have pdisp=-1; 1885 candidates have constructor displacement zero. Hierarchy attribute distribution across candidates: 0=773, 1=1109, 5=3. All three attribute-5 records are TCounterSequence. Do not interpret flags as evidence of a unique cast without checking the requested base.

Reproduce complete JSON on any machine with the original pinned executable:

```sh
python3 research/aoti-offline/extract_rtti.py /path/to/PsuIlluminusOff.exe /tmp/psu-rtti.json
python3 research/aoti-offline/export_rtti_index.py /tmp/psu-rtti.json /tmp/psu-rtti.tsv
```

The existing extractor is canonical. The companion exporter is a derived table, not a new reverse-engineering or patch tool. Original bytes and regenerated full JSON remain outside Git; no source dependence on Library access after supplying the reference executable.

## All displaced TTask base subobjects

Fresh extraction identifies 604 distinct types whose primary hierarchy contains TTask, including TTask itself. 572 have TTask at zero; the remaining 32 are listed below. Each nonzero task displacement has exactly one matching secondary vtable candidate with that offset and same type descriptor. These are static RTTI results, not a list of live task instances. Do not substitute a primary vtable for the task subobject vtable when interpreting a native task tree. Address adjustments are complete-object offsets for this pinned build, not cross-profile constants.

| Type | TTask offset | Primary vtable | Task vtable |
|---|---:|---:|---:|
| TJointCamera | 0x10 | 008ACF3C | 008ACF0C |
| TFontDispManager | 0x13C | 008AEF98 | 008AEF68 |
| TFontManager | 0x13C | 008AEFF0 | 008AEFC0 |
| TFontSeekManager | 0x13C | 008AF044 | 008AF014 |
| TObjPartyWaitManager | 0x08 | 008B2FD4 | 008B2F7C |
| TObjEventSceneChange | 0x04 | 008B353C | 008B350C |
| TVehicleManagerClient | 0x04 | 008B58CC | 008B589C |
| TWindowAP | 0x20 | 008B644C | 008B6374 |
| TWindowAPHelp | 0x20 | 008B6754 | 008B667C |
| TWindowCP | 0x20 | 008B68AC | 008B67D4 |
| TQuestScriptVM | 0x2B8 | 008C3390 | 008C3360 |
| TQuestScriptVMBase | 0x2B8 | 008C33F8 | 008C33C8 |
| TQuestApc | 0x18 | 008C4D28 | 008C4CF8 |
| TQuestCamera | 0x18 | 008C4D70 | 008C4D40 |
| TQuestCollision | 0x18 | 008C4DBC | 008C4D8C |
| TQuestDialogWindow | 0x18 | 008C4E30 | 008C4E00 |
| TQuestEvent | 0x28 | 008C4E8C | 008C4E50 |
| TQuestFukidasi | 0x18 | 008C524C | 008C521C |
| TQuestMovie | 0x18 | 008C5298 | 008C5268 |
| TQuestObject | 0x18 | 008C530C | 008C52DC |
| TQuestParty | 0x18 | 008C5358 | 008C5328 |
| TQuestPlayer | 0x18 | 008C53A0 | 008C5370 |
| TQuestRealEvent | 0x18 | 008C53EC | 008C53BC |
| TQuestRender | 0x18 | 008C5438 | 008C5408 |
| TQuestSequence | 0x18 | 008C5484 | 008C5454 |
| TQuestShop | 0x18 | 008C54D0 | 008C54A0 |
| TQuestSubTitle | 0x18 | 008C5518 | 008C54E8 |
| TQuestSystemWindow | 0x18 | 008C5564 | 008C5534 |
| TQuestVoice | 0x18 | 008C55B4 | 008C5584 |
| TQuestCameraBase | 0x18 | 008C5644 | 008C5614 |
| TQuestManager | 0x04 | 008C580C | 008C57D8 |
| TCounterSequence | 0x9550 | 008EBD84 | 008EBD20 |

This also independently confirms the previously archived TQuestSequence task vtable which was initially inferred from its primary hierarchy. Font manager and three window task addresses agree with the recorded renderer bucket ownership anchors in graphics/research/runtime-render-buckets-0812.json. TCounterSequence is a substantial outlier (38224-byte task displacement); no inference about object size, complete layout or casting behavior from that offset alone.

No runtime changes, executable bytes, raw class-census dump, or captured pointer values committed. No gameplay or build validation claimed. Fresh static extractor run and previous 439-row coverage reconciliation are separate verification receipts.

Exporter verification: locally generated TSV contained 1885 data rows (1886 including header), SHA256 1d9f95631eabe149fbf9bed74d18cdd87d918b21063c384174ef13a85be57453. Checked primary/secondary totals, 604 task-derived names, 32 displaced primary task bases, and rejection of an incorrect reference SHA before output creation. Tested script Git blob 7c782b0dde0b9f16d1e54755903e7e8b5d976c3e.
