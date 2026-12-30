# Historical B17–B19 replay capture receipts

Archive recovery pass 13, 2026-12-16. Recovered from the owner-supplied psu-track-b-b23-vertex-reset.zip, under track-b/. Complement [task execution](archive-task-execution.md), [character draw and vertex lifetime](archive-character-draw-and-vertex-lifetime.md), and existing HIGHFPS-REPLAY-PASSES.md. Main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 checked; these precise capture summaries and four negative queue comparisons were not located in the main timing/history notes.

| Member | SHA256 |
|---|---|
| field-b17-burst.json | 80dbe8bec8faf986da0d04279e15294041e0e0bbae2b4650f55d25a6aedb4833 |
| field-b18-camera.json | cda43936553dcdc4eb29135ca914aa02e263a04f7809bc1e29168ab3b77f2529 |
| field-b19-f9.json | cd1477319fd1e0840ae36b0118bb8505a86467eae12652b5f9ee57a328147b0b |

These are historical derived JSON reports, not original event-stream captures. All three contain 120 paired replay reports, from different QPC capture windows. Do not assume independence of every observation or infer displayed frame cadence from Present calls.

| Observation | B17 | B18 | B19 |
|---|---:|---:|---:|
| Capture schema | 4 | 5 | 5 |
| Reported events | 93106 | 93422 | 93343 |
| Dropped events | 0 | 0 | 0 |
| Capture duration (s, QPC) | 15.0008952 | 15.0057069 | 15.0178031 |
| Replay pairs | 120 | 120 | 120 |
| Full callback sample frames | 2 | 2 | 2 |
| Same callback multiset (sampled) | 2/2 | 2/2 | 2/2 |
| Same group sequence | 120/120 | 120/120 | 120/120 |
| Same font counts | 120/120 | 120/120 | 120/120 |
| Same queue counters | 120/120 | 120/120 | 116/120 |
| Camera changed during replay | Not recorded | 120/120 | 120/120 |
| Median original-to-extra Present (ms) | 8.0617 | 8.02915 | 8.03925 |
| Median replay CPU (ms) | 0.90505 | 0.8771 | 0.8648 |
| Maximum replay CPU (ms) | 2.2223 | 5.3179 | 3.3757 |

In every summary, all 120 pairs report one successful original and one successful replay Present, same native tick during replay, no observed update or maintenance, and font restore status 1. B18/B19 each report camera status 1 in all 120 pairs and zero missing camera frames. B17 has an empty camera-status map; do not treat its zero changed count as proof that the camera was fixed.

B19 recorded 240 successful Present calls over its 1.9961646 s replay window (119.7296 calls/s); native frames spanned 120. The 119 extra-to-next-original intervals have min/median/max 5.7855/8.6223/12.6244 ms. These are recorded call timings, not display scanout or game motion quality.

## Negative queue observation

B19 has four explicit mismatches despite an empty top-level problems list. Preserve these rather than summarizing the run as passing all checks. The archive preserves five-integer tuples; this note does not assign new semantic names to tuple fields.

| Frame | Original tuple | Replay tuple |
|---|---|---|
| 1454 | (1,2,0,0,1) | (1,1,0,0,1) |
| 1467 | (1,1,0,0,1) | (1,2,0,0,1) |
| 1485 | (1,2,0,0,1) | (1,1,0,0,1) |
| 1494 | (1,1,0,0,1) | (2,2,0,0,1) |

All other pairs in that report have matching counters. The measurements establish that unchanged tick, group order, font counts and sampled callbacks did not guarantee queue-count parity. They do not establish which producer caused the differences, whether the differences were visually observable, or whether present-day code has the same problem. Later fixes and current replay architecture should be assessed independently.

No raw event stream, native game run, pixel comparison, build or new replay implementation in this pass. Preserve these derived receipts as historical evidence only.

## Later historical raw evidence

[Pass 29](archive-npc-replay-and-allocator-captures.md) recovered five subsequent actual PBS4 v7–v9 traces, including 34 additional paired queue-counter mismatches and 16 model-path count differences. Do not combine their counts with the earlier B17–B19 reports or infer visual equivalence from matching counters.

## Raw B16–B19 follow-up

[Pass 30](archive-b15-b19-raw-camera-receipts.md) reproduces all common B17/B18 report fields and the complete B16/B19 reports from the original streams. No longer derived-report-only evidence. The single B16 replay has font counts 5 versus 0; all 361 pairs preserve the two non-active view submissions but the 240 B18/B19 pairs change the active view. Replay-phase tick differs from original camera tick by one despite no observed advance inside replay.
