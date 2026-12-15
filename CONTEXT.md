# Casandra · resume here

**15 December 2026 · Phase 2 preview on main.** T01–T14 implemented, physical acceptance open. T15–T48 untouched. Commit directly on `main` only. No CI until after T48. Stop at the requested phase.

## Resume in order

1. Inspect branch, status and upstream. Read [Phase 2 evidence](docs/PHASE2.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The private CONTEXT brief is primary. Nexus maps to Casandra. Later owner directions take precedence.
2. [db7588b](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/db7588b0c2611c887624a9405747e35077c55d09) adds T09–T14 with schema 2. Previous layouts retain new widgets disabled until chosen. Desktop IDs and outcomes are checked in Rust. KF6 keys activate only in panel mode. Tracking is opt-in. Deletion stays native. No owner files modified.
3. Local evidence includes 14 Rust tests, full and reduced builds, 50 real Dynamic Desktops cycles, 100 rebindings, GIO launch, virtual desktop and output moves in disposable KWin. Do [target preflight](docs/PREFLIGHT.md) separately. Recheck real remaps, owner automation, access, missing app identities, native widgets, normal and crash recovery, battery and frame pacing. No laptop deployment performed.
4. When authorized, Phase 3 begins at T15. Inspect installed SKWD custom launcher and modes read-only before integrating. Preserve picker-local keys and confirm applied state before any palette work. Update the queue, evidence and this compact handoff at every stop. Keep personal details and logs private.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
