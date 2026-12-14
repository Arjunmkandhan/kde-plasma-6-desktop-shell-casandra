# Casandra · resume here

**14 December 2026 · Phase 1 preview on main.** T01–T08 implemented with local evidence. Target acceptance open. T09–T48 untouched. The owner wants commits directly on `main` for all phases and **no CI until after T48**. Do not start Phase 2 on the Phase 1 authorization.

## Resume in order

1. Check branch, status and upstream. Read [Phase 1 results](docs/PHASE1.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The original private CONTEXT brief remains primary. Nexus in the brief maps to Casandra. Later owner directions take precedence.
2. Next run [read-only preflight](docs/PREFLIGHT.md) on the actual laptop. Recheck dependencies, owners, conflicts and native baseline. Use the [windowed preview](README.md) before any unused-edge test. Record missing acceptance evidence in the Phase 1 table. Preserve both customizations. No installation or migration was performed.
3. Local baseline used Debian 13, KWin 6.3.6 virtual Wayland and Qt 6.8.2 in isolation. [ADR 0001](docs/adr/0001-bridge.md) selects a dedicated Qt Quick host with LayerShellQt and Rust static library. Tests include Rust, both tray builds, four edges, a private SNI fixture and 20 crash cycles. Preliminary offscreen PSS was about 49–51 MiB. Physical results remain unknown.
4. First Phase 2 item once requested and ready is T09, shortcut conflict detection and editing. Update this handoff, queue and evidence together at each stop. Keep detailed logs private.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
