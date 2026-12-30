# PSU Shell workstreams

## Integrated baseline

The shared architecture baseline on E47 is integrated at `b5161eae`; see [the current integration receipt](../../evidence/g-baseline-integration.md). See [E47](../../evidence/e47-integration.md), [E46](../../evidence/e46-integration.md), [E45](../../evidence/e45-integration.md), [E44](../../evidence/e44-integration.md), [E43](../../evidence/e43-integration.md), [E42](../../evidence/e42-integration.md), [E41](../../evidence/e41-integration.md), [E40](../../evidence/e40-integration.md), [E39](../../evidence/e39-integration.md), [E38](../../evidence/e38-integration.md), [E37](../../evidence/e37-integration.md) and [E36](../../evidence/e36-integration.md) for exact build and validation boundaries. The shared proxy, UI, rendering, HighFPS, modern controller, audio and Settings App implementations are integrated. Remaining Windows acceptance and feature gaps are tracked in the owning issues; historical progress is not a release-completion claim.

| Track | Scope | Near-term delivery |
|---|---|---|
| A — UI | Layout, clipping, fonts, UI coordinate transforms and hit testing | Resolve remaining UI and font/coordinate issues; verify different executable layouts and resolutions |
| B — High FPS | Simulation, animation, physics, scheduler and pacing | Preserve integrated rendering; evaluate native variable-rate timing foundation under #130, with the fixed-120 prototype frozen and separate from production |
| C — Graphics | Scene/UI separation, precision, lighting, shadows, AA and post-processing | [Established renderer design](../../graphics/research/RENDERER-DESIGN.md); [maintainer shader reference](../../graphics/research/native-shaders/README.md); full shader ownership and world/character material GTAO; preserve UI composition and SDR effect semantics |
| D — Input | Controller devices, mappings, dead zones and focus | Validate SDL3 fusion, hotplug and mappings; preserve game action ABI and native fallback |
| E — Framework and integration | Build, patch transactions, shared lifecycle services, diagnostic interface and combined releases | Reconcile reviewed track changes, combined plan/build gates and one maintainer test package |
| F — Compatibility ([#82](https://github.com/s-ilent/psu-shell-dev/issues/82)) | AOTI offline, AOTI online and original PSU executable profiles | Extend shared executable admission and feature-specific native evidence; PSUC limited, online/original not admitted |
| G — Code quality ([#46](https://github.com/s-ilent/psu-shell-dev/issues/46)) | Formatting, static analysis, test resilience, maintainability | Finish verified formatting migration, repo hygiene, test resilience and targeted maintainability work |
| H — Audio ([#49](https://github.com/s-ilent/psu-shell-dev/issues/49)) | Genuine 3D source positioning, modern spatial audio | Validate integrated world-space elevation/persistent positioning and modern backend behavior; existing native volume controls retained |
| I — Settings App ([#60](https://github.com/s-ilent/psu-shell-dev/issues/60)) | Standalone ImGui configuration, launcher, validation and usability | Polish keyboard/controller editing, keep actual settings consumers and no-backup saves; Windows acceptance |

## Shared ownership boundaries

- Native D3D9 device and resource lifetime: shared rendering dispatcher; C owns graphics policy and E coordinates changes. Temporary probe device is not the final gameplay device.
- Frame pacing site 0x775B43: one shared timing owner; B supplies FPS policy, turbo remains integrated. Render cadence is not simulation frequency.
- DirectInput8Create: one system forwarding path; D integrates device backend and focus/input capture with E. A owns inverse UI transforms/hit testing.
- Physical resolution and presentation: C and A agree on one shared settings contract; E resolves ownership. Do not globally virtualize dimensions.
- New fixed-address patches: use the shared checked transaction and profile, with feature-owned claims. Review conflicts before merging.
- ImGui: feature-specific controls are added when needed; E maintains the backend and build.
- Audio: H owns native audio policy and research, B owns simulation/render timing, and E coordinates device/backend lifetime integration, settings and packaging. Preserve one native audio root and the original audio scheduler. The optional backend investigation is not permission to add a second owned proxy or alter ordinary one-DLL test packages. Any separately managed third-party app-local audio dependency must pass compatibility, licensing, and reversible installation checks before distribution. H shares original-setting evidence with #44.

## Delivery

Use main as the common integration baseline, topic branches and PRs. Keep reference executables and test logs local, not in the repository. Each PR should describe actual gameplay change, exact executable/profile scope, test commands, native ABI or patch-site evidence, known limitations, and a small runtime acceptance checklist. Track E integrates coherent batches and packages one proxy DLL + one INI, including the pinned x86 SDL3.dll and its license beside the proxy for modern controller support. A merged observer is not equivalent to a finished feature.

Do not change the established priorities just to increase patch coverage. The next integrated build should advance game functionality. Track F maintains active compatibility research and checked capability admission; it is not permission to enable unverified features.

## Native research (all tracks)

Maintain the shared [AOTI offline native reference](../../research/aoti-offline/README.md) during reverse engineering. Record original game functions, data layouts, call relationships and verified ABI facts independently of hook implementation. Maintain a single current account for each subsystem, including evidence scope and runtime acceptance status. Consolidate unique valid findings from older sources; remove superseded guidance and redundant notes from the working tree, preserving their original versions in Git history. Other executable builds must have separately identified profiles. Each track contributes its subsystem's research as work progresses.

## Compatibility acceptance

AOTI offline, original PSU offline and Clementine compatibility are primary targets; original online builds are reference inputs. Track F maintains binary identities and cross-build evidence with the owning feature tracks; E integrates profile selection and one shared proxy. AOTI offline remains the validated reference, not the only release target. Each executable needs independent ABI, field, call-site and patch-plan validation. A matched RTTI class or relocated vtable is a candidate, not proof of a compatible method or patch. Original PSU executable evidence is still required before native admission. PSUC has limited lifecycle/presentation support, not general gameplay support. See [cross-build evidence](../../research/compatibility/README.md).
