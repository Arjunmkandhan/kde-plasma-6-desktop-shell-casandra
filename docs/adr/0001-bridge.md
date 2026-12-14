# ADR 0001 · Rust to Qt boundary

**Status** · Selected for Phase 1 on the isolated equivalent. See evidence below. Target validation remains open.

## Decision

Keep Rust models and actions independent of the transport. Evaluate Quickshell with a typed native plugin and Quickshell with a shared Rust service against the same UI. Prefer the service if in-process loading, lifecycle or ABI is fragile. Retain a dedicated Qt Quick and LayerShellQt host when Quickshell cannot satisfy focus, packaging, identity or permission requirements safely. Do not change the system Qt, weaken KWin or grant a shared interpreter new privileges.

| Experiment | Required proof | Cost to measure |
|---|---|---|
| A · CXX-Qt/native QML plugin | Import from a private path in the actual host, deliver Rust changes on the GUI thread, reload and tear down cleanly. Match Qt libraries, build flags, QML module URI, plugin metadata and import paths. | Loader and ABI fragility, shared crash domain, PSS and update latency |
| B · UI plus one Rust service | Demonstrate a real typed client in QML or a minimal Qt adapter. Test version negotiation, authenticated session peers, bounded messages, disconnect, stale IDs and full resync. | Serialization, context switches, extra process PSS, restart time and operational complexity |
| C · Qt Quick host plus LayerShellQt | If A/B host fails, repeat with a dedicated binary, surface configured before first show and its own scoped desktop identity. Reuse core and boundary tests. | Additional native packaging and surface lifecycle code |

For B choose a private Unix socket under the user runtime directory with peer UID checks, or an authenticated session D-Bus interface with sender and owner checks. Same UID alone does not isolate malicious same-user software. Minimize exposed data. Commands require per-action policy. No privileged shell, secrets on the bus or network API. A service process does not resolve a GUI host's restricted Wayland identity on its own.

## Decision procedure

Use one clock, a real current desktop read, a keyboard popup, a 100-row changing model and identical animations. Compare release builds on the same output against stock. Perform cold and warm starts, 100 reloads, 20 service restarts where applicable, a 1,000-update burst, a failed import and native panel recovery. Record startup, latency, frames, PSS, CPU and wakeups under [the common protocol](../VERIFICATION.md).

Reject trapped input, double reservations, unrecoverable crashes, unsafe permission changes and unsupported packaging first. Require a credible path to the minimal resource budget. Among passing candidates choose A only if demonstrably stable and simpler or materially more efficient. Favor B for equivalent results and better fault isolation. Use C when neither Quickshell host passes. If all fail retain windowed research only. A pure Rust renderer requires a later decision backed by profiles.

Before T01 replace the pending status with the selected host and transport, pinned revisions and toolchain, build and rollback commands, measured comparison, known limitations, raw evidence reference and reasons for rejecting the alternatives. Revisit on Qt ABI, KWin protocol or significant workload changes.

## 14 December 2026 · decision and limits

Choose C, a dedicated Qt Quick host and LayerShellQt, with a statically linked Rust core through a narrow C ABI. No new shared-executable permissions. Quickshell was absent from PATH and the signed Debian 13 main package index used here. Testing the original A/B Quickshell plugin options would require another unverified build. The experiment therefore compares the transport costs **inside C**. This is not a CXX-Qt or Quickshell result.

Reproduce from the repository root with Rust 1.94.1, g++, pkg-config, Qt 6.8.2, LayerShellQt 6.3.4, KWin 6.3.6, dbus-run-session, wayland-info and busctl. Run only in a disposable test environment.

~~~bash
tests/bridge/build
tests/isolated tests/bridge/session
for iteration in 1 2 3 4 5; do
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software build-probe/probe
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software build-probe/probe build-probe/service
done
~~~

Both variants delivered 1,000 timestamp/sequence updates to a 100-cell QML view. Local software/offscreen warm runs in alternating order measured these burst times in microseconds.

| Transport | Runs | Median | Median host PSS | Median helper PSS |
|---|---|---|---|---|
| In process | 91134, 75421, 125022, 81491, 79337 | 81491 | 41684 KiB | 0 |
| Anonymous child pipes | 120754, 204771, 144710, 149863, 149591 | 149591 | 41654 KiB | 515 KiB |

The child protocol is a fixed-size synchronous test round trip, not an optimized asynchronous service. Burst time includes view bindings. The show timer ends at show(), not presentation. This comparison favors the simpler single process for small local models. Revisit isolation before running heavier services.

In a networkless disposable QEMU guest with a private bus, KWin virtual output 1280×800 and software rendering, both probes read current desktop. Layer shell v5 acknowledged a 600×48 top surface with keyboard interactivity 0. The maximized test client height changed from 767 to 719 while reserved and recovered to 767 after SIGKILL. KGlobalAccel was present. No plasmashell, custom desktop script, notification server, SKWD or tray watcher was installed in this guest. Those integrations, real keyboard focus, all target frame/power budgets, full reload/restart matrix and the complete Plasma baseline remain unverified. Do not migrate panels on this evidence. Test artifacts stay in build-probe, closing the probe releases the surface. No installation or configuration change is needed.
