# Xbox 360 screen-effects restoration research (Track C, #3)

2026-12-15. Historical research from the PC DoF pivot and five Xbox 360 screen-effects sprints. This is a research-only reference, not a runtime implementation or a claim of AOTI console parity. The source XEX is original PSU, timestamp 2006-10-02, 7,909,376 bytes, SHA-256 `7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4`. Guest addresses are not PC patch sites. The game executable, extracted original game shaders, raw captures and asset payloads stay outside Git.

## Read in order

- [PC depth of field](pc-dof/README.md): surviving fixed-function draw loop in three PC builds, parameter layout, quality truncation hypothesis.
- [01: Xbox DoF and embedded shader inventory](01-dof/README.md): thirteen source strings, nine registered pairs, depth snapshot, half-resolution blur, cubic alpha. [Portable HLSL reference](01-dof/dof_reference.hlsl), [source hashes and addresses](01-dof/evidence.json).
- [02: Glare, temporal blur and player trails](02-glare-and-blur/README.md): full pass graph, default descriptor, recursive history, geometric trails.
- [03: Controllers and selective blur](03-controllers/README.md): scene-specific DoF activation, one-shot blur overrides, capability dispatch and stencil preparation.
- [04: Surface formats and screen swing](04-surfaces-and-swing/README.md): resolve flags, surface lifetimes, logical resolutions, resource layout and distortion grid.
- [05: Lens flare, screen fog and volume shadows](05-flare-fog-shadow/README.md): mask reduction, element records, fog geometry and limits of shadow wrapper evidence.

- [06: PC comparison](06-pc-comparison/README.md): RTTI owner census, programmable maximum versus additive glare, retained PC effect paths and restoration priorities.

Historical reports retain their original scope and references to the local research packages. Later reports supersede earlier tentative statements. Reference models and recorded validation JSON are included as text; full disassembly and the sprint-specific verification scripts remain in the local research packages, not in this PR. The included hash-pinned extractor can regenerate the original shader strings locally for comparison; keep its output outside Git. The mathematical references are not native instruction emulators.

## Corrections and decisions to carry forward

- Mode **0 enables DoF**, mode 1 selects the alternative profile, negative mode disables. The named console TDepthOfField callback does not render the effect; the independent global draw at 0x8219D558 does. Context 5 and primary target identity are required. Do not hook the PC legacy DoF draw as a substitute for the console scene policy.
- The actual logical effect allocations are 1152x648 widescreen or 1024x768 4:3, with half-resolution scratch. Earlier 1280x720 examples are illustrative only. Scale blur relative to reference render size if restoring screen-relative appearance at high resolution.
- DoF samples resolved hardware depth from an earlier frame boundary, not linear eye distance. The embedded shader overwrites its lower alpha clamp; correcting it is intentional for FP16, not demonstrated bit-exact console parity.
- Glare renders authored group 34 to a separate surface, not thresholded scene colour. Preserve both directional and diagonal contributions, the quantized weights and resolved alpha. Glare.ynr runtime descriptor is known; the original console direction resource contents remain unverified. The supplied [PC authored Glare.xnr and flare/fog resources](../../../research/compatibility/ORIGINAL-SCREEN-EFFECT-RESOURCES.md) are now structurally verified, including eight authored directions and 1.8 spacing in both PC passes. Keep those separate from console defaults.
- Temporal mode 1 feeds back the blended image; history invalidation on mode change and one-shot authored overrides matter. Frame-rate correction is an enhancement, not original behavior. The selective variants are not yet a verified closed-form blend; the separate-target variant is unreachable under the recovered ordinary dispatcher.
- TPlayerBlur is a paired-endpoint geometric trail; no proof of console velocity-buffer equivalence.
- ScreenSwing is destination-alpha masked texture-coordinate distortion; screen fog is camera-oriented geometry, not a fullscreen depth pass. Lens-flare reduction is GPU-side and the ideal 64-tap result is not verified exact sampling or final flare intensity. TVolumeShadow only brackets a draw group; producer behavior is unknown.

## Restoration order and gates

Console groups 27–29 shadow wrapper, 30–32 blur, 33–36 glare, 37–39 swing, then DoF, 41 screen fog and 42 lens flare. These are guest group numbers, not PC admission identifiers. Use the shared Track C renderer ownership, existing depth/colour resources and scene/UI separation; do not introduce a new proxy or duplicate hook owners. Preserve SDR blend semantics before optional HDR improvements. Prioritize authentic DoF, then comparison of existing PC authored glare/blur/flare/swing/fog behavior before replacing anything. Keep modern bloom and motion-vector enhancements independent. No implementation or settings changes in this PR.

Cross-reference [renderer design](../RENDERER-DESIGN.md), [maintainer native shader archive](../native-shaders/README.md), PC POSTEFFECT owners PR #166 and RATE effect-tier research PR #170 (check their integration status), particle lighting PR #205, and Track B for frame-rate-aware history. Original PC DoF quality truncation is a hypothesis for invisibility, not proven launcher behavior.

Outstanding acceptance: independent console GPU trace for depth encoding, sample alignment, surface quantization and selective composition; PC runtime activation and boundary mapping; remaining console authored resource payloads; volume-shadow geometry producers. The supplied PC corpus already confirms [14 authored YPD DoF controls and their cue references](../../../research/compatibility/ORIGINAL-ASSET-CORPUS.md#authored-ypd-depth-of-field-and-lens-flare-controls). No game execution, native HLSL compilation, GPU verification or Windows acceptance has been performed in these sprints. The recorded results are static-byte, branch-model or mathematical comparisons, not independent rendering tests.
