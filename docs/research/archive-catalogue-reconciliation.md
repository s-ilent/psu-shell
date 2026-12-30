# Historical catalogue reconciliation and remaining capture receipts

Archive recovery pass 15, 2026-12-16. This is an archival coverage audit, not a new native symbol extraction. Main pinned at 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. Use the current topic-level native ledgers and verified profiles as authoritative; old generated catalogues are not patch address authorities.

## E19 native catalogue: no lost semantic/topology rows

Retrieved complete relevant sections of the indexed PSU-AOTI-Native-Catalog-E19.json (3,246,806 bytes, 119530 rendered lines; reference SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). Top-level semantic_ledger lines 116449–119492 and native_topology lines 100727–105218. Reassembled indexed JSON sections and compared each source record against the current TSV file using its actual column order. Trailing line endings normalized only. All 981 historical semantic/topology entries are accounted for: 973 exact rows, eight documented updates with matching identities. The source hashes in the old catalogue are historical; do not require the newer source files to retain old hashes.

| Current file | E19 rows | Main rows | Exact matches | Updated rows |
|---|---:|---:|---:|---:|
| docs/research/aoti-offline-symbols.tsv | 338 | 386 | 334 | 4 |
| research/aoti-offline/calls.tsv | 121 | 270 | 121 | 0 |
| research/aoti-offline/fields.tsv | 97 | 183 | 97 | 0 |
| research/aoti-offline/font-calls.tsv | 28 | 28 | 28 | 0 |
| research/aoti-offline/font-fields.tsv | 28 | 28 | 28 | 0 |
| research/aoti-offline/font-slots.tsv | 9 | 9 | 9 | 0 |
| research/aoti-offline/font-symbols.tsv | 32 | 32 | 32 | 0 |
| research/aoti-offline/input-com-slots.tsv | 16 | 19 | 16 | 0 |
| research/aoti-offline/input-subtitle-calls.tsv | 44 | 44 | 44 | 0 |
| research/aoti-offline/input-subtitle-fields.tsv | 31 | 31 | 31 | 0 |
| research/aoti-offline/input-subtitle-slots.tsv | 6 | 6 | 6 | 0 |
| research/aoti-offline/input-subtitle-symbols.tsv | 33 | 33 | 33 | 0 |
| research/aoti-offline/slots.tsv | 27 | 55 | 25 | 2 |
| research/aoti-offline/symbols.tsv | 171 | 282 | 169 | 2 |

The four semantic row changes are solely relocation of evidence from docs/TRACK-D-D01.md to docs/agents/track-d/D01.md, at 007781B0, 00778210, 00778460, 00A712F8. The two slot-role changes retain class, vtable, offset 0x158 and targets 005B3320 (TStatusDispItem) and 005B0EE0 (TStatusDispEquip), enriching "specialized graphics" to "specialized graphics, including rating strip". The two symbol updates enrich previously unknown ABI fields: SetResolutionMode 0075B330 now one stack argument, caller cleanup; Camera_BuildProjection 00489720 now ESI normalized transform, EDI parameters, three stack args, caller cleanup. None is a removed historical observation. No duplicate old ledger imported.

Scope: semantic_ledger and native_topology only. The catalogue's 701 decoded_call_records, 1213 profile literals, 4356 address-index values, eight historical patch manifests, coverage tables and other generated observations were not individually reconciled in this pass. The earlier complete RTTI audit is independent. Do not extend this result to a claim that every E19 field is retained or that every historical patch is correct.

## Earlier E17 catalogue cross-check

The independently available indexed PSU-AOTI-Native-Catalog-E17.json (3,227,905 bytes, 118780 rendered lines) was checked against current main using the actual archived JSON sections, not inferred to be a subset of E19. Reassembled native_topology (lines 100281–104606), observations (104607–105349), RTTI (112548–115752), and semantic_ledger (115753–118742). The semantic and topology records were compared in current TSV column order, ignoring line endings; JSON observations and RTTI objects were compared after recursive object-key sorting only, retaining array order.

All **950** historical semantic/topology rows are accounted for: 942 exact, eight with the same updated identities documented for E19 above. The historical semantic ledger contains 332 entries (328 exact); native topology contains 618 entries (614 exact) across 13 tables. The four changed evidence paths, two specialized graphics descriptions and two refined ABI fields are the identical changes already described above. No missing row or new semantic correction was found.

| E17 topology source | Archived rows | Exact retained |
|---|---:|---:|
| calls.tsv | 107 | 107 |
| fields.tsv | 92 | 92 |
| font-calls.tsv | 28 | 28 |
| font-fields.tsv | 28 | 28 |
| font-slots.tsv | 9 | 9 |
| font-symbols.tsv | 32 | 32 |
| input-com-slots.tsv | 16 | 16 |
| input-subtitle-calls.tsv | 44 | 44 |
| input-subtitle-fields.tsv | 31 | 31 |
| input-subtitle-slots.tsv | 6 | 6 |
| input-subtitle-symbols.tsv | 33 | 33 |
| slots.tsv | 27 | 25 |
| symbols.tsv | 165 | 163 |

All six E17 observation objects and both RTTI objects are structurally identical to current main (same current blobs listed in the E19 comparisons below). The settings reference in the supplied handoff is also byte-identical to the retained 74-row settings/settings.tsv (blob e7cb17c87a7ad74befff2feb76fc5f9a63d62daf); see [native-control reference](archive-native-control-ui-reference.md). The complete E17 profile_literals array (lines 105351–112546; 1199 records) was independently parsed in two contiguous batches. All 1199 numeric name/value pairs are present unchanged in the current offline profile, status/window-class and audio site/spatial/persistence headers. This checks literal membership, not preprocessing of every build mode or ABI validity. No reason to restore the E17 generated catalogue or its earlier implementations. This independent E17 check did not compare its historical claim manifests, address-index references or coverage tables; the E19 reconciliation remains the broader verified catalogue reference. No fresh executable inspection or runtime evidence.

## Initial, E14, E15, E16 and E18 catalogue cross-check

Independent reads of all five earlier indexed catalogue exports, with complete semantic sections, all present native-topology sections and six observation objects in each. Compared against the retained current TSV column order and recursively key-normalized JSON (array order preserved), not against an assumed subset of E19.

| Catalogue | Semantic section lines | Historical / exact semantic rows | Native topology section lines | Historical / exact topology rows |
|---|---|---:|---|---:|
| PSU-AOTI-Native-Catalog.json | 104674–106655 | 220 / 219 | Not present | — |
| E14 | 105622–108152 | 281 / 276 | Not present | — |
| E15 | 113106–115789 | 298 / 293 | 98677–102079 | 485 / 480 |
| E16 | 113295–115987 | 299 / 295 | 98775–102214 | 490 / 486 |
| E18 | 115817–118806 | 332 / 328 | 100345–104670 | 618 / 614 |

All 3,023 semantic/topology row occurrences across the five exports are accounted for (2,991 exact, 32 superseded, repeated across snapshots). Besides the four moved Track D evidence paths and four topology refinements described above, the two distinct earlier candidate interpretations have been superseded by positively documented material research:

- Initial catalogue, 0x004FF098: "Material evaluator anchor", entry unproven, became the four-argument material evaluator callsite to 0x72C990. Current semantic ledger uses kind callsite, with the native evaluation ABI and [MATERIALS.md](../../research/aoti-offline/MATERIALS.md) evidence; the historical instruction label is not a function start.
- E14/E15, 0x0073DD10: "Curve TimeSolvedScalarCandidate", formula incomplete, became "Curve TimeSolvedScalar" with 24-byte scalar Bézier keys, time solver 0x73D950 and the original span retained. The earlier E15 topology label Curve_TimeSolvedScalarCandidate is likewise superseded by Curve_TimeSolvedScalar in the current symbols.tsv. Do not restore the old candidate labels as parallel symbols.

All six observation objects in each of the five exports match the retained current JSON exactly after object-key normalization, i.e. 30 observation-object occurrences (six distinct source datasets). The five observation sections start at rendered lines 93960, 94692, 102080, 102215 and 104671, each 743 lines. No duplicate observations or old generated catalogue imported. This comparison did not individually reconcile the older profile literals, RTTI, claim manifests or address-index inventories. E17/E19 already have the broader comparisons elsewhere in this reference. No fresh native execution or assumption that old candidate addresses are current patch authority.

## Early ordinary frame timing and first replay failure

Recovered from psu-track-b-b23-vertex-reset.zip. Existing [task execution](archive-task-execution.md) records the B14/B15 callback sequence and counts. These additional derived summaries preserve the original timing distribution and the first explicit deferred-font failure, preceding the later [B17–B19 receipts](archive-replay-camera-queue-receipts.md).

- track-b/field-b14-audit.json SHA256 605e9abed50594a14dbd05ebb75c2ab75f64ac501dc5338d0ca415a59dbcb24a.
- track-b/field-b16-replay.json SHA256 5cf14c4085b866f9460d7dbd9b10f204669924804dad96067bc9458756206860.

B14 reports 866 complete frames and one invariant 56-group dispatch sequence. 863 adjacent native tick differences of one, two differences of ten; 864 frames with one successful Present and two with ten. Entry-to-entry intervals (milliseconds, n=866 each), not exclusive durations or GPU timings:

| Historical label | Median | p95 | Max |
|---|---:|---:|---:|
| primary_update | 0.14685 | 1.1125 | 308.0553 |
| secondary_prepare | 0.0185 | 0.0279 | 0.0574 |
| draw_a | 0.5168 | 0.8134 | 12.3368 |
| draw_b | 0.04325 | 0.0935 | 2.2453 |
| both_draws | 0.577 | 0.9008 | 12.4089 |
| pre_pace | 1.19395 | 2.6428 | 308.8011 |

The long primary-entry interval is a measured outlier, not classified loading, simulation, synchronization or GPU stall. No callback, queue or font payload samples in this B14 summary.

B16 reports one experimental replay at frame 1201, native tick 1284, elapsed 0.9481 ms. One successful Present in each half, unchanged native tick during replay, no observed update or maintenance in replay, identical 56-group sequences and sampled callback multisets (400 entry/400 exit observations per half), one observed pre-flush queue tuple (1,1,0,0,1) per half. Five camera submissions in each half, matching recorded active camera identity, not a verified equal pose. **Font count original 5, replay 0**; same_font_counts explicitly false. No additional or missing sampled callback invocations, no forbidden events. This negative result shows that identical render group/callback inventories and queue counters were insufficient for deferred font continuity. It predates the later reported font restore status; do not infer a current replay defect or equate counters with pixels.

Only derived receipts available, no new gameplay or raw stream analysis. Attempted materialization of psu-track-b-001.bin, -019.bin, -020.bin, -021.bin and psu-track-b-b28-render-rates.zip all failed for lack of authorized raw export path. No claim about their contents.

## Recovered SDF source handoff disposition

track-c-sdf-handoff.txt successfully recovered (108319 bytes). All 13 chunk groups reconstructed by index and their Git blob hashes recomputed, exactly matching the declared hashes. No old implementation imported. The historical evidence/sdf-font.md blob bc475e75b139f4ea8af45465c51bf38e74215792 is superseded by main blob 6b93302a1559302321af270f3f0e4d9e198893f0. Compared both texts: original native font atlas dimensions, glyph writer, two-bit coverage levels and historical verification receipts preserved. The old size-based fallback threshold was intentionally superseded by nondegenerate-quad admission and then the outline-baked asset direction. Main adds the explicit history and successor link. Do not resurrect the prototype based on the older handoff. This audit verified chunk identities and the evidence note; it does not claim every old source blob is present unchanged on main.

No production changes, original assets, raw logs or duplicate generated native catalogue committed.

## Follow-up — E19 observation payloads

Re-read the complete E19 observations object (indexed lines 105219–105961), and compared each embedded JSON object with main 67389ba9bb03a126723fca46cc575a7290f0b727. Recursive object-key normalization only; array order and values preserved. All six objects are structurally identical, so no historical observation payload was lost from this part of the catalogue.

| Existing source | Current Git blob |
|---|---|
| evidence/input-aoti-offline.json | 67277dbcb30dfd23315c6d770e86a7383fb2eada |
| evidence/lifecycle-aoti-offline.json | d9392bc8b3f5d7f51213901e9f1558f6a60dd012 |
| evidence/timing-aoti-offline.json | c1bf4fbdb5f9f0744d2645a650067df571625992 |
| graphics/research/runtime-render-buckets-0812.json | 2d2b4dd4ebaf729ba4e3f3bda87cdb2244fece95 |
| graphics/research/shader-manager-table.json | 4085577c6630f79cd4c441c5bf31fdb5bcb7f1c6 |
| graphics/research/skin-palette-anchors.json | 9724439fe2bc354dc552a849533f937e93c93891 |

In addition, the later portion of the archived Scope PSU Graphics Overhaul.md was checked for the ordered-render callback discovery and early depth experiments (lines 4193–4522). The v0.8.11 report's bucket classification, the v0.8.12 report's 31 late pre-transformed UI depth writes and v0.8.13 numerical GTAO comparison (mean raw error 9.659 codes, p99 98, bilateral error approximately 0.021) are already represented by the retained runtime-render-buckets-0812.json and RENDERER-DESIGN.md. That JSON also retains exact per-method draw counts, unlike the rounded per-frame narrative. Do not merge distinct capture stages or assume the rounded earlier bucket counts reproduce that JSON exactly. Earlier task traversal and material packet history is already preserved in archive-task-execution.md and material-packet-snapshot.md. No duplicate import. The v0.8.10 earlier accumulated AO report separately recorded 401 replay draws, four accumulation phases, 2,060 total draws over four frames, zero draw attribution under the four recursive callbacks, and CPU/GPU mean error 8.181 codes versus bilateral 0.021. These are historical conversation observations, not newly reproduced GPU measurements. The earlier diagnostic was not validated simply because execution succeeded.

This extends the previous semantic and topology reconciliation; it does not cover every historical manifest, decoded-call record, address-index value or profile literal.

## Pass 22 — E19 coverage tables and retired native receipts

The indexed E19 catalogue was retrieved by its Library identity despite raw export failure. Reassembled the complete coverage_tables (rendered lines 70338–87676), decoded_calls (87677–93286) and historical_patch_manifests (93287–100725), checking returned line intervals and parsing the reconstructed JSON. Main 2f81fe2f171470770aa2f463ab58e44323e4be45. Compared the historical coverage objects with parsed current CSVs, including column names, values, duplicate counts and row order. All **1,638** rows match exactly and in order:

| Source | Historical/current rows | Exact matches |
|---|---:|---:|
| owner-candidates.csv | 815/815 | 815 |
| owner-triage.csv | 8/8 | 8 |
| static-callers.csv | 815/815 | 815 |

All 701 decoded-call records resolve to their original manifest row and decoded rel32 target/return address; they represent 354 distinct site/target pairs, not 701 independent calls. Of those, 169 are absent from the current eight corresponding claim manifests, and 167 of those sites are still represented in static-callers.csv (which does not retain target bytes).

| Historical claim table | Historical | Current | Exact complete row matches | Same native bytes, changed label | Historical native byte identity absent |
|---|---:|---:|---:|---:|---:|
| aoti-offline-all | 396 | 311 | 202 | 23 | 171 |
| aoti-offline | 379 | 294 | 185 | 23 | 171 |
| controller-direct | 3 | 5 | 3 | 0 | 0 |
| graphics-port | 143 | 143 | 143 | 0 | 0 |
| large-map-scale | 1 | 1 | 1 | 0 | 0 |
| mesh-filter | 2 | 2 | 2 | 0 | 0 |
| resolution | 1 | 1 | 1 | 0 | 0 |
| scene-precision | 3 | 3 | 3 | 0 | 0 |

The two changed UI tables duplicate the same 171 retired native byte identities. Preserved one record per identity in [archive-e19-retired-native-receipts.tsv](archive-e19-retired-native-receipts.tsv), retaining both source row indices (zero-based), the historical hook label, original bytes, decoded call target or original pointer value, and whether the site occurs in the retained static caller inventory. This is **not an installation manifest**, and no old write or hook is reintroduced. Do not infer current admission, original function names, or verified owner semantics from historical hook labels. The old 23 relabelled rows are not reimported.

Fresh verification: recovered the actual owner-provided PHANTASY STAR UNIVERSE Illuminus.zip through Library raw materialization; extracted PsuIlluminusOff.exe (6,051,328 bytes) has the canonical SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32, image base 0x00400000. Independent PE-section reader compared all 171 original byte spans at the recorded VAs: **171/171 exact**. Of these, 169 E8 rel32 calls in executable sections resolve to 00761150 (18), 00753BD0 (109), 005645C0 (40), 00782420 (2). The two four-byte records are original pointers 008BDE50 -> 005B3020 and 008BDCA8 -> 005B0CC0. This checks bytes and target arithmetic, not ABI or transitive ownership. Canonical local verification input (uppercase eight-digit VA, space, hex bytes, LF per row in retained source order) SHA-256 e2494b46e5f1978b865b5136e3622edf7e3bb77ca92cc31e0bb2712be839938b. No executable or raw original log added.

Profile-literal and address-index sections remain distinct generated historical inventories; no claim of their complete reconciliation in this pass. Prior observations/semantic/topology/RTTI reconciliation remains separate. B32–B34 and raw E19 exports still failed materialization, though indexed text is accessible for E19.

## Pass 24 — profile literals, RTTI payloads and catalogue navigation

Reassembled complete indexed E19 profile_literals (lines 105963–113242) and rtti (113244–116448), verifying line counts and parsing the objects. All 1,213 original macro names are distinct, and all **1,213 name/numeric-value pairs** match current AOTI profile definitions, including the split status/window-class and related audio profile headers. Zero missing names or differing values. The original 1,180 possible_image_address flags were range-based search conveniences, not verified addresses. Current source-line numbers may differ and are not semantic changes.

Both archived RTTI payloads match the corresponding current JSON objects structurally, using sorted object keys only (array ordering and values unchanged):

| Source | Archived/current top-level keys | Current Git blob |
|---|---:|---|
| evidence/coverage/rtti-vtables.json | 219/219 | 753cd48a32ff736f3d75c04eb76145a1779178b1 |
| graphics/research/native-renderer-anchors.json | 2/2 | 86342e5ca0ce9c8cc2d53f074d1073154aab9225 |

This complements the earlier full RTTI census and source observation verification, not a new class-layout extraction.

The E19 catalogue's substantive source sections (coverage, decoded historical calls, claim manifests, native topology, observations, profile literals, RTTI and semantic ledger) have now been individually reconciled in the archive recovery work. Earlier source-row changes, current labels, and the separate retired-native-receipt inventory are documented above. The 4,356-value address_index is a mechanically generated search index built from those source sections, not an independent recovered symbol database. Its individual key/row-reference pairs were not re-read or compared. Do not infer that every old source line, hook name, generated index row, or installed patch is current.

Verified the restored archive source files on main after upload: all eleven native-rate research tools, all four camera/UI recovery files (including the additive archive auditor), and all eleven cross-version research files match their pinned Git blobs. The retired-native-receipt table has 171 unique VAs and eight columns; the historical UI count matrix has 142 distinct grouped rows. Checked relative link targets in the two main research indexes and the archive recovery inventories. The only missing target was the moved catalogue exporter; corrected the reference to tools/export_native_catalog.py. No runtime implementation, original binaries, asset payloads, or raw captures committed in this follow-up. No Windows gameplay validation.
