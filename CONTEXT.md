# Casandra · resume here

**15 December 2026 · Phase 3 developer preview on main.** T01–T18 implemented. Target acceptance open. T19–T48 untouched. Commit and push only to `main`. No CI until after T48. Stop at the requested scope.

## Resume in order

1. Inspect branch, status and upstream. Read [Phase 3 evidence](docs/PHASE3.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The private CONTEXT brief is primary. Nexus maps to Casandra. Later owner directions take precedence.
2. [8385dad](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/8385dad41bce7815df13f786e8ad1166057e4c16) includes T15–T18 and profile checks. Keep schema 2 defaults, custom picker and version-gated Helm, optional applied palette subscription, style presets, app icon overrides and motion modes. Fixed colors and unbound keys by default. [Phase 2](docs/PHASE2.md) documents desktop and key ownership.
3. Local release checks passed 19 Rust tests and three native suites in full and reduced builds. Offscreen timing and socket tests have limits. Do [target preflight](docs/PREFLIGHT.md), the picker shortcut matrix, live SKWD event and reconnect checks, mixed-DPI, dual-output, frame and power measurements separately. No laptop deployment performed.
4. When authorized, Phase 4 starts at T19 with the dashboard, calendar and session cards. Use existing style and motion controls. Verify focus return, click-away and resize. Update the queue, evidence and this handoff at each stop. Keep personal details and logs private.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
