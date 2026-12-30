# Tests

Run tests from the repository root so relative reference-executable and archive arguments keep their original meaning.

- `python3 tests/test_components.py`, `python3 tests/test_framework.py`, `python3 tests/test_profile_reader.py`: shared host/framework and source-reader checks.
- `python3 tests/test_log_session.py`, `tests/test_log_batch.c`, `tests/test_startup_banner.py`: per-session log path/rotation, area-tagged bounded sink and startup banner checks.
- `python3 tests/test_modern_controller.py`, `python3 tests/test_highfps.py`, `python3 tests/test_native_pipeline.py`: subsystem harnesses, including mock and x86 ABI checks.
- `python3 tests/test_debug_contract.py`, `test_imgui_panel.py`, `test_debug_socket.py`, `test_safe_memory.py`: debug element contract/providers, real ImGui multi-window/tab panel, loopback socket protocol and safe memory reader. Host fixtures; actual game launch remains a separate Windows gate.
- `python3 tests/test_status_icon_preflight.py --exe /path/to/PsuIlluminusOff.exe`: optional mapped native fixture; other scripts may require a privately held executable/archive as a positional argument.
- The C/C++ files here are host/ABI fixtures and helpers used by Python wrappers or explicit compiler commands. The Settings App console self-test is built by the normal settings build scripts and is not a distributed game binary.

Graphics-specific suites stay in `graphics/`, native research verification stays beside its evidence in `research/`, and tool-specific suites stay beside the tool. Do not copy new tests into the repository root.

No proprietary game executables, reference assets, downloaded toolchains, logs or generated test binaries belong in Git. Host, sanitizer, native object, mapped reference, linked build and actual Windows gameplay results are distinct acceptance levels. See [framework contract](../FRAMEWORK.md) and [workstreams](../docs/agents/WORKSTREAMS.md).

Historical documentation may show the former root test paths; the harness filenames have not changed, only their location under `tests/`.
