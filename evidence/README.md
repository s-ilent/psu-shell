# Integration and validation evidence

This directory contains reproducible receipts and observed results, not current configuration instructions.

## Integrated revisions

[E44](e44-integration.md) is the latest integration: AF/SDF/spatial correctness and supplemental formatting. [E43](e43-integration.md), reorganizes development files and historical evidence without changing runtime behavior. [E42](e42-integration.md) records mechanical formatting and equivalent compiled code. [E41](e41-integration.md) records the compact Settings theme and HighFPS hot paths; [E40](e40-integration.md) audio and profile admission; [E39](e39-integration.md) graphics; [E38](e38-integration.md) camera/aspect and editor workflows; [E37](e37-integration.md) fog/transparency/AO and landscape UI. Windows runtime acceptance remains outstanding.

Earlier integration records: [E36](e36-integration.md), [E35](e35-integration.md), [E34](e34-integration.md), [E33](e33-integration.md), [E32](e32-integration.md), [E31](e31-integration.md), [E30](e30-integration.md), [E28](e28-integration.md).

## Find evidence by purpose

| Area | Entry points |
|---|---|
| Native patch ownership | [Combined patch claims](patch-claims-aoti-offline-all.csv), [base UI claims](patch-claims-aoti-offline.csv), subsystem claim tables |
| UI | [Coverage reports](coverage/README.md), [UI affine policy](ui-affine.md), [arbitrary aspect](ui-arbitrary-aspect.md), [large map projection](large-map-projection.md) |
| Graphics | [Graphics port](graphics-port.md), [GTAO performance audit](gtao-performance-audit.md), [E36 GTAO notes](gtao-performance-e36.md), [transparency continuity](transparency-depth-continuity.md), [SDF activation](sdf-runtime-activation.md) |
| Timing | [Timing profile](timing-aoti-offline.json), [CSD sampling](csd-trace-sampling.md), [Track B](../docs/agents/track-b/INTEGRATION.md) |
| Input | [Controller fusion](controller-fusion-d23.md), [E26 integration](controller-integration-e26.md), [input receipts](input-aoti-offline.json) |
| Native reference | [Original engine research](../research/aoti-offline/README.md), [semantic catalog](../docs/research/README.md) |
| Older release verification | [Versioned receipts](historical/README.md) |

Feature evidence is intentionally kept at its existing stable paths: native catalogs, tests and prior PRs refer to it. Do not move or delete a unique receipt without checking consumers. Preserve exact old claims and provenance. Keep raw captures, game binaries/assets and generated test outputs outside Git.

For current development instructions see [README](../README.md), [FRAMEWORK](../FRAMEWORK.md) and [workstreams](../docs/agents/WORKSTREAMS.md). Add dated integration receipts as main advances; avoid rewriting old validation counts.

[E45](e45-integration.md) integrates the live scene-camera FOV control with E44's existing runtime fixes.

[E46](e46-integration.md) integrates the row, comparison, Job and auxiliary status window scaling with E45 live FOV.

[E47](e47-integration.md) adds compact Settings controls, safer departure and display previews; the E46 gameplay proxy is unchanged.
