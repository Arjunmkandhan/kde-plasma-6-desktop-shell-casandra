# Transport probe

This is a developer test. For normal installation, follow the [Casandra setup guide](../../README.md#install-the-tools).

Run `tests/bridge/build` from the repository root with Rust 1.94.1, g++, pkg-config, Qt 6 and LayerShellQt headers. Then run `tests/isolated tests/bridge/session` only in a throwaway user or VM. It starts its own KWin and session bus. It intentionally terminates **its own** test surface and prints window sizes before, during and after reservation. Matching results are described in [the decision record](../../docs/adr/0001-bridge.md). The synchronous process comparison is test instrumentation. The application ships neither child nor fixture.
