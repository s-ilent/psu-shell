# B1.4 original capture: camera identity changes and nested frame activity

Archive recovery pass 25, 2026-12-16. Source: owner-uploaded `psu-track-b.bin`, 6,221,456 bytes, SHA-256 `157da61b8a7b57c635c19d22b06ea5eda59e6eebd0ecd39280792b5bcdfaae6d`. Recovered the actual binary from the Library and decoded it locally using the original `track-b/capture.py` from `psu-track-b-b23-vertex-reset.zip` (archive SHA-256 `0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de`, decoder SHA-256 `daa447fe203200dbb49818f759afc048a0ef66894072c31f4a05acebd94ebeeb`). This is a v1 PBS4 trace, not the later B17 matrix stream and not a replay recording. The original B14 report in that ZIP agrees with the frame/group/tick/Present counts. No new game execution.

## Capture identity and coverage

The 48-byte header is little-endian `<6I3Q`; the 92-byte event format is `<5IQ16I` (only event 9 interprets its final words as float32). Header: version 1, count 67624, dropped 0, stop reason 1 (time), QPC frequency 10,000,000. File extent is exactly 48 + 67624 * 92. Recorded duration 15.0025885 seconds, frame serials 1081–1946, frame-start native ticks 1162–2045, all records state 5. The historical decoder validates monotonic frame serials and QPC and the supported event range. Event 12 is frame iteration, 13 active camera, 9 view matrix, 20 ordered group, 21 Present HRESULT. In v1 there are no callback identities, sampled queue payloads or replay boundaries.

| Observation | Count / value |
|---|---:|
| Ordinary frame iterations | 866 |
| Primary update / secondary preparation / maintenance / pace entries | 866 each |
| Draw coordinator A / B entries | 866 each |
| Ordered group dispatch entries | 48,496 |
| View matrix records | 4,336 |
| Font flush entries | 900 |
| Present wrapper entries and HRESULT records | 884 each |
| S_OK Present results | 884 |
| Median interval between frame iterations | 16.6342 ms |
| Frame-iteration cadence (first-to-last interval average) | 57.720757 Hz |

All 866 ordinary iterations have the same 56-group ordered sequence (see [replay pass research](../../research/aoti-offline/HIGHFPS-REPLAY-PASSES.md)). Frame-iteration cadence differs from Present frequency and nominal 60 Hz. Neither reports actual display scanout.

## Exceptional updates are not extra-render opportunities

Of 865 adjacent frame-start tick differences, 863 are one and two are ten. There are 864 iterations with one Present and two with ten. The exceptional iterations are:

| Frame ordinal (zero-based) | Frame serial | Entry tick | Next frame-start tick delta | Presents before secondary preparation | Total Presents | View matrix events | Font flushes | First-to-last event ms |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 436 | 1517 | 1598 | 10 | 9 | 10 | 7 | 18 | 229.4600 |
| 737 | 1818 | 1908 | 10 | 9 | 10 | 7 | 18 | 308.8011 |

Both exceptional frames contain a view publication after primary-update entry followed by font flush and nested Present activity before secondary preparation. These observations do not identify the native cause or exact call stack. They show why field state, nominal rate, one outer iteration or a successful Present cannot independently prove ordinary gameplay cadence or render-only eligibility. The active-camera samples themselves occur after preparation; their tick increments are associated with the exceptional update differently from frame-entry tick increments.

## Camera owner continuity, separate from transform continuity

Selected active-camera observations only where event 13 is immediately followed by event 9 in the same frame and the matrix address is camera address + 16. There are 866 such pairs, one per ordinary frame iteration, compared to 4,336 total matrix records. Four distinct recorded owner pointers, anonymized here by first appearance (A–D); pointer identities are capture-local and not native class identities.

| Owner | First ordinal | Last ordinal | Samples |
|---|---:|---:|---:|
| A | 0 | 339 | 340 |
| B | 340 | 435 | 96 |
| C | 436 | 654 | 219 |
| D | 655 | 736 | 82 |
| A | 737 | 865 | 129 |

The 866 selected matrices are finite proper rigid transforms: affine last column (0,0,0,1); maximum absolute element error of R R^T versus identity 4.11706708e-7; maximum absolute determinant deviation from one 4.08268131e-7. There are 798 distinct matrices, 68 adjacent exactly identical matrices. Under the row-vector convention camera position is -t R^T. Adjacent rotation uses atan2 of the skew norm and trace term of the relative rotation; this avoids nonzero angle estimates for identical float32 matrices due to imperfect orthogonality.

| Adjacent ordinal pair | Owner change | Active-camera tick delta | Position delta (game units) | Rotation (degrees) |
|---|---|---:|---:|---:|
| 339 → 340 | A → B | 1 | 0 | 0 |
| 435 → 436 | B → C | 10 | 2080.715259 | 25.798249 |
| 654 → 655 | C → D | 1 | 0.975878 | 0.061321 |
| 736 → 737 | D → A | 10 | 2081.933949 | 10.611421 |

All 861 adjacent same-owner pairs have tick delta one. Linear quantiles at q*(n-1):

| Same-owner adjacent observation | Minimum | Median | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|---:|
| Position delta | 0 | 0.777321 | 2.260743 | 2.414596 | 4.420210 |
| Relative rotation (degrees) | 0 | 0.511649 | 3.180373 | 3.312648 | 3.548305 |

The two >2,000-unit discontinuities are associated with owner changes and ten-tick transitions; the other owner changes are spatially continuous or nearly so. The same owner can also recur after other owners. These are historical observations, not universal camera-cut thresholds or a class/lifetime proof. Compare the [B17 trajectory](archive-camera-trajectory-receipts.md), which lacks owner and tick metadata. No extrapolated or intermediate pose is measured by either capture.

Reproduction: use the original decoder's read/summarize functions, group records by frame serial, count events 21 before event 3 and derive the active-camera pairs above. For camera geometry use float64 calculations on the float32 source matrices, row-vector position and relative-rotation formula. Retain only aggregate data and anonymous owner runs, not raw process pointers, absolute timestamps or matrices. No capture payload or runtime implementation committed.
