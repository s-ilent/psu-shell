# Original NPC replay and vertex-allocator captures (B2.1–B2.3)

Archive recovery pass 29, 2026-12-16. The previous [character draw and dynamic vertex lifetime](archive-character-draw-and-vertex-lifetime.md) report used derived 008/009 JSON; the raw captures 005, 007, 008, 009 and 010 have now been materialized from the Library and decoded locally. This is historical native render-path evidence, not acceptance of the old replay design or new gameplay execution.

## Input and analysis identity

| Capture | PBS4 version | Bytes | SHA-256 |
|---|---:|---:|---|
| 005 | 7 | 15092464 | 4d86fb776141f2c66b39e89a492fca4a953ccd76a9e002a2539e95259853f370 |
| 007 | 7 | 7850040 | 012548401717952903c0fa068ed4fe5d133f59a240f7afaafcb4f434764b33ec |
| 008 | 8 | 7336220 | 77b6c57021b93bb445f920711859dcf1825109361bc320a5108cd097a2960ee8 |
| 009 | 8 | 970464 | 117ddfdd9ac389f9465f716af9aac76d4c3575445126d911d6b4d30d35de808b |
| 010 | 9 | 13440052 | e088a6aa0692b2ed7b1930ffd819f1beed7afd115522224342183fa77a43865e |

Original analysis scripts recovered from the previously pinned B23 ZIP (SHA-256 0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de). Used only the read/analysis functions, not arm or injection code.

| Original track-b script | SHA-256 |
|---|---|
| capture.py | daa447fe203200dbb49818f759afc048a0ef66894072c31f4a05acebd94ebeeb |
| burst_audit.py | 78215cc36607e8f98a4cf7e60224352f1645101d78e4334fda9c40a29c1eb428 |
| replay_audit.py | 7484dc330e4887e810bd6f0fb4cacf397e695185594e8fd8228a40b155dfb854 |
| character_audit.py | 9a25fd49d0119c21dfb92e45bcecb993391542f42eaca49812a1682a1c3b325e |
| npc_audit.py | bed3dfb425218421057a9e78507bda12dbc35c8625580241a9c9f94d5f259362 |
| vertex_audit.py | 97a6647b726372a0bc05dac92236ce9800cada9587e5eac17733836f58ab7693 |

All headers, record lengths and chronological ordering validated by the original decoder. Zero dropped records reported in each. All four archived 008/009 report objects (burst excluding per-frame reports, NPC report complete) reproduce exactly after JSON normalization of integer dictionary keys. No original capture or process pointer values in Git.

## Sustained replay observations

| Observation | 005 | 007 | 008 | 009 | 010 |
|---|---:|---:|---:|---:|---:|
| Records | 164048 | 85326 | 79741 | 10548 | 146087 |
| Successful replay pairs | 852 | 439 | 353 | 47 | 634 |
| Sampled full callback pairs | 13 | 7 | 5 | 0 | 10 |
| Queue-counter mismatch pairs | 6 | 15 | 0 | 0 | 13 |
| Sampled model-path pairs | 105 | 55 | 44 | 6 | 79 |
| Model-path difference frames | 1 | 3 | 0 | 0 | 5 |
| Median replay CPU ms | 0.89545 | 0.9208 | 0.8857 | 0.8917 | 0.95265 |
| Present-call rate within replay window (Hz) | 119.2190 | 119.2731 | 119.5668 | 120.1809 | 119.2206 |

Totals: 485,750 records, 2,325 observed original/replay pairs. All pairs have matching native tick, group sequence, font counts and recorded single successful Present in each half, with no observed extra update or maintenance. Only 35 pairs have full callback inventory samples; equality on unsampled frames is not evidence of callback equality. Stop reasons: 008 F9 (3), all others focus/field loss (4). Present-call spacing is not displayed-frame cadence.

[Queue counter mismatches](archive-b21-b23-queue-mismatches.tsv) preserves all 34 unequal tuple pairs. [Model-path differences](archive-b21-b23-model-differences.tsv) preserves all 16 individual key-count differences across nine sampled frames; process-specific object keys deliberately omitted, so rows may share the same remaining group/mode identity. All nine observed model-difference frames had camera prediction enabled; this is not a controlled causal comparison (different views, actions and captures; unequal prediction-on/off sample counts). Matching total submissions can conceal different model identities.

### Sampled model-path counts

| Event | 005 original/replay | 007 original/replay | 010 original/replay |
|---|---:|---:|---:|
| Player prepare | 210/105 | 110/55 | 158/79 |
| Player draw | 315/315 | 165/165 | 237/237 |
| Player model | 105/105 | 55/55 | 79/79 |
| NPC prepare | 735/735 | 385/385 | 553/553 |
| NPC draw | 69/69 | 47/48 | 75/75 |
| Model gate | 1099/1098 | 680/681 | 925/926 |
| Model submit | 2955/2955 | 1556/1557 | 4783/4781 |

The original analyzer intentionally excludes prep calls from difference classification. These are native path counts, not GPU draws or proved character coverage.

## Raw NPC attribution, 008/009

All 2,400 sampled per-half callback keys pair across both halves. The two observed adapter/group combinations for both classes are group 12/554190 and group 21/5541C0. Across 50 sample frames, per half: TObjNpc has 350 entries in each combination; TObjLODModelPlayer has 850 in each. Each sampled callback has a matching exit. The original analyzer reports no differing masked post-state or model-gate keys (57 matching model-gate keys in 008; none qualifying in 009). Independently comparing all eight captured state words before and after, not masking 0x100, gives one actual pre-state difference: capture 008 frame 1585, TObjNpc group 12, adapter 554190, task flags 0x100 ordinary and 0x500 replay. This is a difference in 0x400, not 0x100. All raw post-state words match. Do not infer that the input-state difference was erased by a mask.

Critical attribution limitation newly recovered from original event ordering: 008 contains 2,680 model_submit events per sampled half, but only 36 occur within the recorded TObjNpc callback entry/exit intervals. The corresponding nested model_gate and model_gate_alt counts are 36 each. There are no model_submit events nested in the traced TObjLODModelPlayer callbacks. 009 contains 366 model_submit events per sampled half and no nested submissions in either traced class. Thus the previously reported 3,046 submissions per half are an aggregate sampled model-path census, not 3,046 attributed NPC submissions; only 36 are nested in the observed NPC callbacks. Even these 36 are call observations, not proof of vertex/pixel identity or attribution of deferred rendering.

## B2.3 dynamic vertex reset capture 010

The actual v9 trace is now recovered, superseding the previous "no v9 live result" limitation. The original probe source records the dynamic vertex allocator cursor before entry to reset 71F400 (event 39), at begin (1) and post (5), and records only negative Lock results on the instrumented return route (40). The v9 event 41 records a group word plus ten selected raw deferred-batch words, sampled every eighth frame.

- 637 ordinary reset observations and 634 replay resets; all 634 pairs have exactly one reset before post in both halves.
- One buffer identity and 1,048,576-byte capacity in all paired reset records. Both cursor fields are zero in **every** begin, pre-reset and post record, including all three unpaired ordinary frames. No over-capacity observations or negative Lock event.
- This is not evidence of a nonzero cursor being reset successfully in this scene. The sampled boundaries never observe nonzero usage; intra-frame allocator activity may be unobserved or a different rendering path. No conclusion about GPU buffer contents, all Lock calls, or whether allocator reset cured the flicker.
- 71 sampled paired frames contain deferred-batch records. Each half has 143 records total; 68 paired multisets match, three differ (frames 1290, 1394, 1426), with equal record counts but one unmatched tuple per side in each. Two of those three frames also have queue-counter differences (1290,1426); all three have model-path differences. These are raw sampled words, not interpreted draw identity or proof of a missing draw.
- Capture 010 also contains 79 NPC samples with 3,792 per-half callback keys, 225 qualifying model-gate keys and zero reported differences/issues in that restricted audit, despite the broader five model-difference frames and three deferred-batch differences.

The later B2.5 historical user report of resolved walking-NPC flicker remains separate; no B2.5 raw capture or controlled pixel comparison recovered in this pass. Do not treat the 010 allocator result or any of the matching counters as proof of that resolution.

## Reproduction

Use the original B23 scripts with their read/summarize functions on the pinned binaries. To repeat the independent NPC attribution, partition each frame at the single 25/26 replay markers, follow 34/35 nesting in each sampled half, count event 33 only while a traced class's callback is active. Compare all eight state payload words (3..10) directly without the historical mask. For vertex evidence inspect payload words 0..4 in events 1/5/39/40, compare event 41 words 0..10 as multisets. The two TSVs retain the original derived mismatch tuples/counts without pointers. No current runtime modifications or new visual acceptance.

## Pass 32 — recovered intervening raw capture 006

Owner Library psu-track-b-006.bin, 1,362,016 bytes, SHA-256 b6e91d9d536b3eb373319e9b2073c494d9964f84e8c27ebbb8efe57aec7e6925. The original B23 decoder accepts the complete PBS4 v7 stream: 14,804 records, zero drops, reason 3 (F9), 1.2646145 seconds; 75 ordinary iterations and 73 replay pairs. Both Presents succeed, tick stable within replay, 56 groups and font counts match in all 73 pairs. Only one pair has full callback inventory; it matches. All camera status values 1 and 73 changed active submissions. Median replay CPU 0.8873 ms; original-to-extra median 7.937 ms, 146 Present calls across 1.2210429 seconds (118.750946 calls/s by first-to-last intervals).

Character audit has nine paired model samples, all prediction enabled, no classified model differences. Original/replay: model gate 120/120, model submit 274/274, NPC draw 5/5, NPC prepare 63/63, player draw 27/27, player model 9/9, player prepare 18/9 (prep excluded from difference classification by original analyzer). The broader queue audit nevertheless has nine mismatches; only 64/73 match, despite an empty top-level problems list.

| Frame | Ordinary tuple | Replay tuple |
|---|---|---|
| 6326 | 4,9,0,0,1 | 4,10,0,0,1 |
| 6329 | 4,11,0,0,1 | 4,10,0,0,1 |
| 6332 | 4,10,0,0,1 | 4,11,0,0,1 |
| 6335 | 4,10,0,0,1 | 4,9,0,0,1 |
| 6340 | 3,7,0,0,1 | 3,6,0,0,1 |
| 6357 | 3,6,0,0,1 | 3,4,0,0,1 |
| 6362 | 3,4,0,0,1 | 2,3,0,0,1 |
| 6364 | 2,2,0,0,1 | 1,1,0,0,1 |
| 6372 | 1,1,0,0,1 | 0,0,0,0,1 |

Keep these nine additional mismatches distinct from the previous 34-row table (which covers 005/007/010). Earlier five-stream denominators remain unchanged. No proof of visual cause, native current behavior or complete character coverage. No raw capture committed.
