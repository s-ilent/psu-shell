# Raw B1.5–B1.9 field captures: view submission roles and prediction evidence

Archive recovery pass 30, 2026-12-16. Complements [task execution](archive-task-execution.md), [B14 camera ownership](archive-b14-camera-ownership.md), [B17–B19 derived reports](archive-replay-camera-queue-receipts.md) and [B17 camera geometry](archive-camera-trajectory-receipts.md). Five original owner-uploaded capture binaries newly materialized through Library. No game execution or changes to native runtime.

## Original capture provenance

| Historical build | Library filename | Schema | Events | SHA-256 |
|---|---|---:|---:|---|
| B1.5 | psu-track-b(1).bin | 2 | 80456 | cfdb617df3f3bf7ea6c82a3d4f673dcefd34e6e509580adb79aff3e47e4b874e |
| B1.6 | psu-track-b(2).bin | 3 | 83520 | b134242ededcdab8e3fc85cf5792ae784324da6ba50630e2ef09e2a03a22f374 |
| B1.7 | psu-track-b(3).bin | 4 | 93106 | b03a1940482b7a0c30518c3f8ccbcfee6539558bd34dc3cdfad8b17f08dbdcfb |
| B1.8 | psu-track-b(4).bin | 5 | 93422 | f9467d4d81e3fcb6ba0ed759386f597d74b1461ededf042d83af199de62b0388 |
| B1.9 | psu-track-b(5).bin | 5 | 93343 | 2cc70b262be9c6643ea3761e44d61fd309306d07251d3b47d063a88a950b1195 |

443847 events in total. Original B23 ZIP, SHA-256 0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de, provides the decoder and all five derived reports. Original read-only capture.py SHA-256 daa447fe203200dbb49818f759afc048a0ef66894072c31f4a05acebd94ebeeb; audit.py SHA-256 90b75d92dcd3cd5349dfb849091fbff77736e60d2d18cd68350ac0301a79a91d; burst_audit.py and replay_audit.py as pinned in [B21–B23 recovery](archive-npc-replay-and-allocator-captures.md). All source lengths, versions, QPC ordering and event ranges pass the original decoder; all captures report zero drops and state 5 throughout.

Fresh report reproduction, comparing decoded JSON objects (integer dictionary keys normalized via JSON serialization):
- B15 and B16 complete report objects exactly match archived copies.
- B17 and B18 every shared field, including each of 120 replay reports, exactly matches; the later analyzer adds three top-level keys (queue_mismatches, replay_window, extra_to_next_original_ms).
- B19 complete report exactly matches.
- B17 extracted 894 ordinary camera matrices packed as little-endian float32 are byte-identical to the previously recovered 57,216-byte matrix member, SHA-256 23b281ac78a8509ebdb1b9b9ef428544766f754ed64e6668db7b29e4afea05e6.

## Distinguishing view submission roles

Selected one active-view sample per ordinary or replay half from adjacent events 13/9 with matrix context equal to active-camera context +16. All 4,457 ordinary iterations and 361 replay halves have exactly one qualifying pair. Normal halves contain five view-matrix records in the following order (callback entry/exit records ignored when determining preceding event):

| Order | Preceding trace event | Matrix identity relative to active view |
|---:|---|---|
| 1 | Active camera | Same |
| 2 | Draw coordinator A | Different |
| 3 | Draw group 2 | Same |
| 4 | Draw group 48 | Different |
| 5 | Draw group 51 | Same |

All three active-address submissions contain identical matrix values within each normal half. The other two submissions contain two distinct matrices. The two exceptional B15 frames have additional publications (see below); do not assume five records in all game states. This ordering is consistent with separate shadow/radar view paths but does not by itself establish the full native semantic role or actual draw use of either other matrix. Preserve distinct view identities when studying temporal motion, shadow transforms and UI projection.

All 361 original/replay pairs match active camera identity, full ordered matrix-address sequence, and both other view records' addresses and all 16 values. B16 and B17 (121 replay halves) preserve the active matrix exactly as well. B18/B19 (240 halves) change all three active submissions consistently. No other matrix change recorded in those paired samples. This is stronger evidence than a single camera-status flag, but not a proof of shader constant equality, projection identity or complete GPU state restoration.

In every pair the replay's active-camera event tick is one greater than the corresponding original's. Original active camera occurs before native pace; replay starts after the counter has advanced, and the trace's replay-marker-to-end check observes no further advance inside replay. Thus "same tick during replay" is not the same as "same recorded tick in both render halves." Use native-frame serial, phase and producer identity, not tick alone, for matching these historical observations.

## B15 exceptional camera publications

Three active owner identities, anonymized A/B/C in source order. Their ordinary sample runs are 841–1379 (539), 1380–1480 (101), 1481–1714 (234). Two frames have more than five view events:
- Frame 1380, entry/active tick 1461, six view records. One additional active-address view follows primary-update entry before the normal active-camera sample. Owner change A→B; no extra Present burst.
- Frame 1481, entry tick 1562, active-camera tick 1571, seven view records. One additional different-address view follows primary-update entry and one active-address view follows a nested Present result; owner changes B→C. Ten Presents in the ordinary outer iteration. Native pace tick is entry+10.

This separates camera identity changes from the exceptional ten-tick update. B16–B19 each retain one active owner throughout their respective capture; they do not exercise these owner transitions during replay. No object lifetime or type assigned from pointer identity alone.

## B16 negative evidence, B17 restoration

The single original B16 replay exactly matches its archived report: frame 1201, 56 groups, same sampled callback multiset and transient queue counters, both Presents successful; native font count 5, extra font count 0. B17's following three-frame-family replay evidence does not erase this earlier missing-font observation. A repeated draw pass can preserve the camera and callback count while losing queue-backed UI output. B17 has 120 matching font counts; B18/B19 also match, but these are observed counts, not actual text geometry or pixels.

## Actual predicted view samples, not just the synthetic predictor

Fresh numerical audit on all 240 B18/B19 active camera pairs with same owner and consecutive **ordinary** sample ticks before/current/after the replayed frame. Decode position by row-vector p = -t R^T. Rotation distance uses atan2 of half-skew norm and half(trace-1). Reconstruct historical small-angle predictor from B23 modules/b_camera_predict.h (position = current + 0.5*(current-previous), rotation rows 1.5 current - 0.5 previous, normalize first, orthogonalize/normalize second, third cross product). For the reconstructed orientation use exact normalization in float64, not the original five-iteration approximation; no bit-exact predictor claim.

| Observation | B18 median | B18 maximum | B19 median | B19 maximum |
|---|---:|---:|---:|---:|
| Observed extra-view displacement (game units) | 0.499785 | 1.551799 | 0.854988 | 1.204077 |
| Observed extra-view rotation (degrees) | 0.012426 | 1.030153 | 0.494722 | 1.686305 |
| Actual vs reconstructed prediction, position error | 0.000033 | 0.000098 | 0.000033 | 0.000100 |
| Actual vs reconstructed prediction, angular error (degrees) | 0.000000153 | 0.000000730 | 0.000000141 | 0.000001093 |

This verifies the historical capture's actual submitted matrix geometry agrees very closely with the described half-step extrapolation, not merely that a portable math test passed.

### Hindsight comparison against a held view

The next ordinary pose is available only in the recording, not at the time of replay. Use arithmetic positional midpoint and shortest-arc rotational midpoint (SciPy Rotation/Slerp after float64 conversion) of current/next ordinary matrices as a **proxy target**, not measured real mid-tick ground truth. Compare the actual recorded replay with holding the current ordinary view. Quantiles linearly interpolate sorted samples at q*(n-1).

| Proxy error | B18 median / p95 / max | B19 median / p95 / max |
|---|---|---|
| Replay position | 0.000498 / 0.151234 / 0.367829 | 0.069511 / 0.347383 / 0.781778 |
| Held position | 0.499817 / 1.168723 / 1.551801 | 0.854992 / 1.140415 / 1.204074 |
| Replay rotation (degrees) | 0.001297 / 0.051452 / 0.294967 | 0.047633 / 0.281901 / 0.835783 |
| Held rotation (degrees) | 0.012426 / 0.773219 / 1.030808 | 0.494842 / 1.667163 / 1.689240 |

Replay is strictly closer than holding current in 113/120 and 97/120 positional comparisons, and 120/120 and 93/120 angular comparisons respectively. Ties and floating-point near-equality are not separated by a materiality threshold, so do not read the counts as perceptible improvements. Not a randomized comparison, no actual mid-tick pose, no validation of object/skeletal motion, occlusion, shadow consistency, UI alignment, displayed cadence, camera cuts or pixel equivalence. Four B19 queue mismatches remain verified; better proxy pose error cannot explain or waive them.

No proprietary capture, raw process pointer, original binary or replacement runtime committed. The underlying original reports remain available in the pinned B23 ZIP. The old source is consulted for interpretation, not reinstated.
