# Casandra · resume here

**16 December 2026 · Phase 6 preview through T46 on main.** T01–T46 implemented for local testing. Physical acceptance remains open. T47–T48 untouched. Commit and push only to `main`. No CI until after T48. Stop at the requested scope.

## Resume in order

1. Inspect status, branch and upstream. Read [Phase 6 evidence](docs/PHASE6.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The private CONTEXT brief is primary. Nexus maps to Casandra. Later owner directions take precedence.
2. Keep schema 2 defaults, fixed colors and unbound keys. [Phase 3](docs/PHASE3.md) covers the picker, applied palette, icons and motion. [Phase 2](docs/PHASE2.md) documents desktop and key ownership. Never publish personal data, profiles or raw logs.
3. Dashboard supports legacy three-tab profiles plus Controls, Performance, Inbox and Launch. Weather requires a saved location. Remote art, local lyrics, output capture, history and sensors/GPU require separate saved grants. Never restore grants from backups. Keep the native notification server and audio session. The optional Pulse client uses pipewire-pulse. No accounts required.
4. Settings → Accounts & Integrations opens the lazy hub. KWallet holds one grant per provider. Separate Google projects for Calendar and Gmail. No unattended account sync. WhatsApp, Telegram and Discord remain external. The private tools file is separate from profile exports. Never publish client files, device codes, account data or local notes.
5. Settings → Desktop widgets and Launcher providers are opt-in. API 1 grants one built-in source or a plain label. Layout exports carry placements and timing only. Keep the desktop click-through, power rules read-only, searches bounded and stale replies discarded. Never export grants. Test output changes, native handoffs, assistive tech and input on real KWin.
6. Rust, full/reduced Qt, isolated D-Bus, simulated HTTP and temporary Git checks cover the preview. Real account consent, KWallet, phone pairing and [target preflight](docs/PREFLIGHT.md) including matched performance remain open. No laptop deployment. **Next when authorized → Phase 7 T47**. Capture matched stock, minimal and full performance measurements and the soak before optimization. Update evidence and queue at each stop.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
