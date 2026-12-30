# Recovered native camera trajectory and replay comparison receipts

Archive recovery follow-up, 2026-12-16. PR #213 is merged (53eee1eef28eb2b219cf48d6e831050db5cc167f); this follow-up is based on main 67389ba9bb03a126723fca46cc575a7290f0b727. Complements [camera and media topology](archive-camera-media-effect-topology.md), [task execution](archive-task-execution.md) and [B17–B19 replay receipts](archive-replay-camera-queue-receipts.md). No new native execution.

## Source and reproduction

Owner archive psu-track-b-b23-vertex-reset.zip, SHA256 0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de. Member track-b/field-b17-view-matrices.bin, 57,216 bytes, SHA256 23b281ac78a8509ebdb1b9b9ef428544766f754ed64e6668db7b29e4afea05e6. The archived README identifies this as 894 original native view matrices extracted from the v4 capture, not injected extra-frame matrices. It also reports 894 native frames and 893 adjacent native tick increments of one. The matrix member itself has no tick, QPC, active camera or projection metadata; do not use it independently as a timing trace.

The [reproducible audit](../../research/aoti-offline/audit_archived_field_captures.py) was already integrated in PR #213; the explanatory receipt had not been committed. This follow-up independently recomputed the matrix geometry, replay distributions and UI audit counts from the available ZIP. No original binary matrix stream or capture logs committed.

```sh
python3 research/aoti-offline/audit_archived_field_captures.py /local/psu-track-b-b23-vertex-reset.zip
```

## Matrix geometry

All 894 records decode as 16 little-endian float32 values, finite, with affine last column (0,0,0,1). Under the row-vector convention, upper-left rotation R and translation row t give camera position p = -t R^T. Maximum absolute element error in R R^T versus identity = 4.23926898e-7; maximum |det(R)-1| = 4.06460641e-7. 741 distinct matrices, 153 adjacent exactly identical matrices (all remaining adjacent pairs differ). The recorded sample is consistent with proper rigid view transforms.

| Per-sample observation | Count | Minimum | Median | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|---:|
| Position delta (game units) | 893 | 0 | 0.700559 | 2.271673 | 2.423270 | 2.814793 |
| Relative rotation (degrees) | 893 | 0 | 0.507865 | 2.888099 | 3.339833 | 3.378443 |
| Midpoint translation residual (game units) | 892 | 0 | 0.004816 | 0.161654 | 0.396559 | 0.700540 |

Quantiles linearly interpolate index q*(n-1) in ascending samples. Relative rotation uses atan2 of half skew magnitude and half (trace-1) of the relative rotation, rather than unstable acos near identity. Total sampled position path length = 718.781309 game units. No adjacent translation exceeds 5 game units and no adjacent rotation exceeds 5 degrees. These are observations from one field recording, not cut thresholds, velocity caps or proof of all native camera types.

Midpoint translation residual compares constant-velocity half-step extrapolation (1.5 current - 0.5 previous) against arithmetic midpoint (0.5 current + 0.5 next). This is a hindsight comparison between sample endpoints, **not** measured intermediate pose or ground truth. It does not establish extrapolated camera quality, rotation predictor accuracy, projection stability, cut handling, motion vectors or subtitle alignment. Current native timing and camera code should not be changed solely from these statistics.

## Complete three-burst comparison

Same archived B17, B18, B19 derived reports as the prior replay receipt. Re-read all 360 report pairs.

| Observation | B17 | B18 | B19 |
|---|---|---|---|
| Inclusive frame range | 1081–1200 | 1021–1140 | 1443–1562 |
| Inclusive native tick range | 1163–1282 | 1103–1222 | 1523–1642 |
| Frames with sampled callback inventories | 1081,1141 | 1021,1081 | 1443,1503 |
| Original/replay font count 5 | 90/90 | 120/120 | 120/120 |
| Original/replay font count 15 | 30/30 | 0/0 | 0/0 |
| Replay CPU minimum (ms) | 0.6774 | 0.6737 | 0.6711 |
| Replay CPU p95 (ms) | 1.250735 | 1.198850 | 1.236615 |
| Replay CPU p99 (ms) | 1.737010 | 2.294764 | 2.576040 |

Only six pairs across the three reports contain sampled callback inventories. The remaining 354 do not supply that evidence. An audit equality flag in an unsampled frame must not be counted as verified callback equality. The 56-group sequence and recorded font counts match in all 360 pairs, but these are counts rather than draw payload or visual equivalence.

| Before-flush tuple | B17 original/replay count | B18 original/replay count | B19 original/replay count |
|---|---:|---:|---:|
| (0,0,0,0,1) | 83/83 | 0/0 | 0/0 |
| (1,1,0,0,1) | 25/25 | 120/120 | 96/96 |
| (1,2,0,0,1) | 0/0 | 0/0 | 21/20 |
| (2,2,0,0,1) | 12/12 | 0/0 | 3/4 |

B19 mismatch frames 1454, 1467, 1485, 1494 rechecked from the individual report records. Aggregate histograms hide some changes because opposite-direction changes cancel. The historical report's empty problems list does not override per-frame mismatches. Tuple fields retained as originally recorded, not given new semantic names.

No native capture, patch, binary, original asset, GPU or displayed-frame acceptance claim. These recovered measurements and their limitations are available without reopening the old conversation.

## Original B17–B19 streams recovered

[Pass 30](archive-b15-b19-raw-camera-receipts.md) verifies the B17 matrix member byte-for-byte against the v4 stream and compares the 240 actual v5 extra-render camera samples to the described predictor and a hindsight midpoint. Distinct matrix publication roles and replay phase/tick identity are recorded separately. These are not measured intermediate ground truth.
