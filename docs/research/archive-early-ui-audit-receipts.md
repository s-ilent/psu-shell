# Recovered early UI geometry groups and coordinate-domain evidence

Archive recovery follow-up, 2026-12-16. Based on main 67389ba9bb03a126723fca46cc575a7290f0b727 after merge of #213. Complement [early native control reference](archive-native-control-ui-reference.md), [historical UI runtime owners](archive-ui-runtime-owners.md) and [native CSD coordinates](../../research/aoti-offline/CSD-CAST-COORDINATES.md). These are earlier instrumented captures, not a current game or gallery acceptance test.

## Five original grouped audits

Source: psu-track-b-b23-vertex-reset.zip, SHA256 0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de, member evidence/coverage/summary.json and run-01.csv through run-05.csv. The original five CSVs were retained unchanged in the available B16, B20, B21, B22 and B23 ZIPs. Current main contains different v0.26 run-01/run-02 tables and no run-03 through run-05. Preserve the old counts separately rather than replacing current coverage evidence.

| Run | Historical profile / raster | Groups | Samples | Scaled | Unscaled | Unclassified |
|---|---|---:|---:|---:|---:|---:|
| 1 | v0.16 world-refinement, 3840x2160 | 77 | 579 | 430 | 149 | 0 |
| 2 | v0.17 dialogue-refinement, 3840x2160 | 134 | 1259 | 991 | 268 | 0 |
| 3 | v0.6 anchor-vertices, 3840x2160 | 38 | 110 | 44 | 24 | 42 |
| 4 | v0.6 native-control, 3840x2160 | 40 | 119 | 0 | 80 | 39 |
| 5 | v0.6 native-control, 1280x720 | 42 | 126 | 0 | 84 | 42 |
| Total | Not independent samples of the same scene | 331 | 2193 | 1465 | 605 | 123 |

Runs 1 and 2 originate in Pasted text(20261210-205228).txt; runs 3–5 in Pasted text(20261210-181511).txt. The latter are the same profile comparison investigated in archive-native-control-ui-reference.md; this table is a derived grouped audit, not three extra independent captures. The raw source captures' identities and actual geometry observations remain distinct from sampled/filtered audit rows.

| Run | SHA256 of original CSV |
|---:|---|
| 1 | 444ddbce78b7c57f30e261bd53144b8102ea870845d55be703d165af9a5f4224 |
| 2 | 5c33d5c93be58078a2d2e8ec8a0e965fcf45aac6ee63b320620c6e9d1fa1b195 |
| 3 | 1a84c998ce5dc20f6da8001813fffd8c83a8e9e3ebe0bc11d422497b6c7004d5 |
| 4 | 9ee6856f42edd3f96ab6d556a1d4100a2151743c3c7235f94a6207f64bcaa3cd |
| 5 | 38b4fc34f7a782fac11262deffd28c6f827cbcda09d18a42ba8e1c61a8ed7010 |

The [normalized count matrix](archive-early-ui-groups.tsv) preserves all 142 distinct keys, including 54 CSD, 55 glyph and 33 raw-vertex keys, with each of the 331 original per-run numeric records. SHA256 6b75a0e3410d9d20aa3088b4f7b287ed399c7c05d7c6951d20c7d5d20adabea0; exact locally generated and committed Git blob 8626e5d2c8429ef707d7ad2acec6e32b7c5cce99. Keys consist of kind (C/F/R), site, update, flags, origin, outer, primitive and format, preserving empty fields as "-". Addresses and flags are hexadecimal without prefix; primitive/format are original strings. Run cells are "-" when no record exists, otherwise seven comma-separated original integer fields, in this order:

```
samples,scaled,unscaled,small_visible_unscaled,transformed_offscreen,native_same_extent_candidates,native_scaled_extent_candidates
```

Do not equate an absent row with a native owner that does not exist or a count of zero samples. Extent-candidate counts use the historical heuristic, not a guaranteed primitive correspondence. Example bounds, source line numbers and free-text status strings remain in the source CSVs. The earlier [archive audit](../../research/aoti-offline/audit_archived_field_captures.py) independently summarizes the same sources, including unclassified counts.

## Correct a historical classification ambiguity

In the archived audit_ui.py, lines 67 and 83 form scaled/unscaled lists by checking explicit scaled=1/0 tokens, then default the textual status to "transformed samples only" when the unscaled list is empty. When old raw-vertex records lack a scaled field, neither list contains them. The older v0.6 audit therefore labels all 41 raw-vertex group records (14/13/14) as transformed-only despite 123 unclassified samples and zero explicit transformed samples in those rows. Retain the actual numeric counts and classify them as unknown, not transformed. This is a defect in the archived reporter, not evidence of a game UI regression or current audit behavior.

A separate raw-trace analysis already compared 45 native-control raw vertex observations using geometry, not those old status labels. The audit count matrix is a different sampling/aggregation level. The 2,193 samples must not be summed with the raw-trace comparison to claim additional independent coverage.

## Earliest coordinate-domain captures recovered from Codex handoff

Three additional members of PSU-Codex-handoff.zip were freshly parsed:

- evidence/logs/v0.1-v0.4.txt: 31,541 bytes, SHA256 3759f9c25d980968ff4c80ba7c9b494acc764d973cbd0623210d2d7f06369452, 383 lines, eight startup headers (one explicit unsupported/signature rejection with no hooks installed).
- evidence/logs/v0.5.txt: 13,304 bytes, SHA256 fc6d9a31246b8572d8283d338cf12f817d78d6e6a5c008f18af681a21dad70af, 121 lines.
- evidence/logs/v0.7.txt: 30,977 bytes, SHA256 8c507b08555f9348771bbfa944ad5f5d58cc16ff9d93cdca7b0c27da3fabeb61, 190 lines.

All successful startups report 3840x2160 physical screen size. v0.1 reports original selected mode 23. v0.2 through v0.5 successful mode records request 23 and report effective 28; v0.7 reports requested/effective 23. These reflect the obsolete test profiles, not any requirement to select a particular resolution mode in the current implementation.

| Historical segment | Canvas 0x18 records (physical to effective) | Other canvas records (640x480 retained) | CSD vertex records (scaled / total) |
|---|---|---:|---:|
| v0.3 logical-csd #1 | 10, 3840x2160 to 1280x720 | 8 | 0/0 |
| v0.3 tables | 11, physical retained | 17 | 0/0 |
| v0.3 logical-csd #2 | 11, 3840x2160 to 1280x720 | 17 | 0/0 |
| v0.4 logical-vertices | 7, 3840x2160 to 1280x720 | 5 | 0/32 |
| v0.4 tables | 10, physical retained | 4 | 0/32 |
| v0.5 logical-vertices | 11, 3840x2160 to 1280x720 | 13 | 32/44 |
| v0.7 reference-hud | 11, physical retained | 21 | 12/84 |

The independent earlier and later captures consistently distinguish 640x480 logical project domains from physical-sized flag-0x18 canvas requests. In v0.4 even the profile named logical-vertices shows zero explicitly scaled vertex records, illustrating why profile name is insufficient evidence that geometry transformation took place. v0.5 records 12 matched project draws; v0.7 records 15, plus 21 raw draws of which 9 are explicitly scaled. v0.2 widescreen reports five offset-helper returns (0,0). Subsequent parsed offsets are approximately (239.99994,125.99997), in counts 4/5/7/3/2/5/8 for the seven rows above. These are instrumented helper observations, not stock all-window anchor rules. No fresh visual comparisons or universal size policy inferred.

## Handoff deduplication

The subsequently supplied psu-modernization-handoff.zip (snapshot 0def1f794cea5eb5a88e4d473e60cdedbf7981b1, SHA-256 c589dbf79f54af1dd9586ad0ee4d9a531b09b0786ce4f2fbcda29a7ea69b9049) also contains the complete v0.23 coverage directory. Rechecked original member bytes from that ZIP against current Git blob identities. The five historical research notes (radar-notes.md, v0.18-notes.md, v0.21-notes.md, v0.22-notes.md, v0.23-notes.md) are byte-identical to their retained evidence/coverage/ counterparts. The five original grouped CSVs are identical to evidence/coverage/historical-v018/run-01..05.csv after CRLF -> LF normalization; summary.json is byte-identical. The 815-row static-callers.csv and historical v0.17 coverage-ledger.csv also match after that same newline normalization, and coverage-ledger.json matches exactly. Thus no duplicate notes, old call inventory or grouped data need restoration.

The older owner-candidates.csv and latest/coverage-ledger.csv are distinct historical revisions of the heuristic owner/coverage reports. Current candidate table retains the same 815-row family/call/return/instrumentation inventory; candidate functions, candidate classes and ownership descriptions have changed. Old 60-row triage is not the current 8-row triage. Neither the old nor new heuristic is an authoritative native owner map. Do not overwrite current reports with old classifications or count removed review candidates as lost native facts. The five grouped source reports and current topology/semantic references remain the appropriate evidence for those observations. No current runtime status inferred from these historical artifacts.

## Reproduction and scope

The exact original grouped CSV data remain owner-local. The normalized matrix retains every key and seven numeric counters, not raw runtime logs. A compact regeneration command is included in the archive audit tool's module documentation in this follow-up. No production UI or runtime changes. No source fonts, screenshots or original assets redistributed.
