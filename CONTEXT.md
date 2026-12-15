# Casandra · resume here

**15 December 2026 · Phase 4 preview through T32 on main.** T01–T32 implemented for local testing. Physical acceptance remains open. T33–T48 untouched. Commit and push only to `main`. No CI until after T48. Stop at the requested scope.

## Resume in order

1. Inspect status, branch and upstream. Read [T19–T32 evidence](docs/PHASE4.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The private CONTEXT brief is primary. Nexus maps to Casandra. Later owner directions take precedence.
2. Keep schema 2 defaults, fixed colors and unbound keys. [Phase 3](docs/PHASE3.md) covers the picker, applied palette, icons and motion. [Phase 2](docs/PHASE2.md) documents desktop and key ownership. Never publish personal data, profiles or raw logs.
3. Dashboard supports legacy three-tab profiles plus Controls, Performance, Inbox and Launch. Weather requires a saved location. Remote art, local lyrics, output capture, history and sensors/GPU require separate saved grants. Never restore grants from backups. Keep the native notification server and audio session. The optional Pulse client uses pipewire-pulse. No accounts required.
4. Local checks cover Rust, full and reduced Qt builds, private D-Bus fixtures, headless VLC and PulseAudio null sinks. No laptop deployment. Run [target preflight](docs/PREFLIGHT.md) and the [open checks](docs/PHASE4.md) including matched idle impact before accounts. Next planned work, **T33 only when authorized**, starts with [secure storage, consent and revocation](docs/ACCOUNTS.md). Update the handoff, evidence and queue at each stop.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
