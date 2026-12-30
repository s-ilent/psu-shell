# Track B — Integrated High-FPS status

The original standalone-to-shared migration and subsequent experiments are preserved in [HISTORY.md](HISTORY.md). Do not use its early 120-Hz-only or default-off statements as current configuration guidance.

At E42, the shared framework contains field-only render replay with native simulation retained at 60 Hz, selectable presentation rates 60/90/120/144/165/180/240, automatic visual smoothing and shared live testing controls. The [test INI](../../../psu-fix.ini) requests 120 Hz by default. F9 turbo and capture interactions remain owned by the shared timing/render boundaries. Do not introduce a second proxy, global clock virtualization or speculative simulation updates.

The implementation lives in `modules/highfps.inc`, `modules/highfps/`, `core/timing.inc` and the High-FPS installer. The current native profile and shared owner determine eligibility. A hard failure preserves the native fallback rather than clearing the fault latch.

E35 integrated model/actor lookup and pipeline work; E36 integrated scoped periodic counter-log batching and retained the native pipeline/hotpath checks. See [E35](../../../evidence/e35-integration.md) and [E36](../../../evidence/e36-integration.md) for timing-specific tests and counts. E41 integrated the remaining unarmed group-dispatch fast path and masked LOD comparison; E42 preserved compiled behavior. See [E41](../../../evidence/e41-integration.md) and [E42](../../../evidence/e42-integration.md). Mock parity, ABI and patch-plan validation do not establish smooth gameplay, actual GPU frame time or universal animation coverage.

Current priorities are actual field replay correctness, native animation/material/particle/CSD coverage, measured performance and user gameplay acceptance. Keep scheduler, interpolation, resource lifetime and UI composition independent. Consult the detailed historical ledger before repeating a known experiment or assuming an unverified native path is supported.

For further particle/effect investigations, start with the [shared YPD native reference](../../../research/aoti-offline/YPD-SYSTEM.md). It links the existing clock/draw receipts to Track C's particle storage, texture resource and console screen-effect research. Preserve the existing observer owner.
