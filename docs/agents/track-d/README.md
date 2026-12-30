# Track D — Controller history and current status

Track D owns the shared SDL3 controller backend, native action ABI, fusion, device selection and input lifecycle (#4). See [E37](../../../evidence/e37-integration.md) for current combined acceptance, including always-radial movement and retained legacy key compatibility. SDL3 is requested by the test INI, uses the root x86 runtime, and falls back to the native backend when unavailable. Current behavior and profile support are defined by the runtime source, not the older D01–D13 milestone defaults.

- [D01](D01.md)–[D10](D10.md): initial native and SDL3 mapping, lifecycle and configuration milestones.
- [D11](D11.md), [D12](D12.md): overlay capture changes; D12 supersedes the controller capture portions of D11.
- [D13 / D14](D13.md): root SDL3 staging and final package identity gate.
- [Controller fusion evidence](../../../evidence/controller-fusion-d23.md) and [E26 integration](../../../evidence/controller-integration-e26.md): later fusion and integration receipts.
- [Compatibility controller records](../../../research/compatibility/CONTROLLERS.md): executable-specific research, not universal runtime support.

The numbered notes are historical contributor receipts. Use the current [workstream](../WORKSTREAMS.md), [framework contract](../../../FRAMEWORK.md) and integrated source for new changes. Windows physical device behavior remains a separate gate.
