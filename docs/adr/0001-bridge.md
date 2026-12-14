# ADR 0001 · Rust to Qt boundary

**Status** · Architectural boundary accepted. Runtime selection pending prerequisites B2–B5. No builds or timing data exist.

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
