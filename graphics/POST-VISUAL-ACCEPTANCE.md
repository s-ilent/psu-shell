# Track C — post-processing visual acceptance

Single implementation target: PR #238. Use a matching x86 ImGui build with the default optical path. Verify the build and runtime acceptance gates in POST-PROCESSING-INTEGRATION.md before evaluating pixels. The reference is original 2006 Xbox 360 PSU static evidence, not a recovered AOTI console screenshot or a guarantee of native PC depth equivalence.

## Capture protocol

Use stable camera, same scene/load, character/effect state, resolution, MSAA and exposure; pause scripted motion where possible. Disable external driver post-processing, OS HDR conversion, overlays and screenshot scaling. Use lossless screenshots from the same capture point; retain originals. Record exact Git commit and native build hash, game profile, display mode and relevant post receipt. Do not use the existing capture override to judge normal post effects, because it can deliberately gate the new scheduler. Use ordinary scene screenshots and log receipts instead. Verify completed masks and actual DoF mode before interpreting a missing effect. Match frame/generation when possible; receipts are emitted on changes and periodically, not a screenshot sync primitive. A raw-glow image is a diagnostic, not the final rendered scene.

## Scene and comparison matrix

| Scene | Captures | Inspect |
|---|---|---|
| Deep outdoor view, fixed camera and foreground character | Native, console-style ordinary/strong, disk and HQ | Background-only blur, silhouette bleed, depth-ramp ordering, aperture footprint |
| Cutscene with active authored depth effect | Native vs console-style and HQ | Admission, native suppression, depth snapshot, camera cuts |
| Daylight/high contrast and dark interior | Native, bloom only, grade only, combined | Highlight shoulder, saturated colour stability, shadow detail |
| Photon effects or emissive fixtures | Raw glow, isolated bloom, final composite | Snapshot actually present, thin-emitter retention, shaped streaks, native glare overlap |
| UI-heavy menu, name/dialogue and mission transitions | Effects off/on, MSAA off/4/8 | UI remains unaffected, no late retry, no stale resources or ghost capture |

Start at native resolution and 1280x720 for console footprint; repeat at 1920x1080 and 3840x2160 with matching aspect. The console-style mode deliberately scales a 720p footprint rather than using literal two output pixels at 4K. Enhanced radius is still its established PC-reference setting. Strong profile has a later threshold but higher cap; do not infer physical focus distance from sampled depth.

## Tuning sequence

1. Set DoF to native; bloom and grade off. Capture baseline.
2. Enable only DoF and step its modes and profiles. Keep modern radius fixed initially (12 reference pixels). Record actual mode, not requested only.
3. Enable bloom and select Raw glow. Status 1 means captured; 2 missing same-frame capture; 3 host-only legacy fixture; 4 rejected. Black with status 2/3 is not proof that the emitter itself is black. Confirm source format/dimensions and frame. Return to Composite before comparing intensity.
4. Keep authored glow gain 160% and shape 70% for baseline. Compare gain 0,100,160,250% and shape 0,35,70,100% one at a time. These are *modern* parameters, not recovered Xbox defaults. Record native glare remains in place; avoid accidentally counting its light twice when evaluating. Do not tune based on a single stage.
5. Enable grade only, then combined with bloom; verify display_map=1 or 2 (3 legacy fallback). Keep gamma 235 and saturation 100 initially. Compare near-white saturated highlights, dark colours and neutral ramps. Leave raw/isolated ungraded intentionally.
6. Repeat toggles, resize/reset, mode changes, absent depth and emitter, and optional failure paths. Check state-restoration quarantine and frame-level completion. Collect stage timings from matching mode and scene; combined mapping is included in bloom timing.

Record chosen calibration values and rationale only after matched images and actual receipts exist. No unverified runtime image parity, calibrated intensity, performance result or physical HDR claim. The user approved the LogC-encoded 33³ approximation after the initial LUT study. Inspect saturated highlights in LUT mode (gt7_lut_used=1); analytic GT7 remains the fallback. Inputs above linear 16 per channel clamp in LUT mode.

## Submission

For each comparison, keep paired screenshots named by scene, resolution, mode and settings, plus the log excerpt and any observed mismatch. Store proprietary screenshots/assets outside Git; record reproducible evidence and reviewed findings in repository documentation. Prioritize actual native build, SM3 compilation and runtime order/depth admission before further tuning. Do not merge prototype PRs independently.

PR #239 consolidation: use the Bloom floating preview Stage dropdown (Glow RGB/alpha/RGB×alpha, Shaped level, Bloom result), and AO preview (raw/filtered/normals/depth/coverage). Preview may be unavailable on the first frame after switching; next-frame request pins the chosen resource. Verify no stale view after toggle/reset. Test native glare bypass versus filtered exits and compare grade off/on: direct glow should appear only on bypass in Composite, before the GT7/LUT map in the linear route. Test peak/spread/coarse across grade modes; coarse 100 is the reference. Owner-verified #239 captures do not replace combined build validation.
