# Casandra · resume here

**18 December 2026 · Phase 7 developer candidate through T48.** Main only. All five [final CI jobs](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892) passed on `a22a6fd`. Physical acceptance and stable release remain open.

[User setup and updates](README.md) · [Distro packages and recovery](docs/INSTALL.md) · [Daily use](docs/USAGE.md) · [Developer index](docs/README.md)

## Resume in order

1. Inspect status, branch and upstream. Read [Phase 7 evidence](docs/PHASE7.md), [TASKS](TASKS.md) and [requirements](docs/REQUIREMENTS.md). The private CONTEXT brief is primary. Nexus maps to Casandra. Later owner directions take precedence.
2. Keep schema 2 defaults, fixed colors and unbound keys. [Phase 3](docs/PHASE3.md) covers the picker, applied palette, icons and motion. [Phase 2](docs/PHASE2.md) documents desktop and key ownership. Never publish personal data, profiles or raw logs.
3. Dashboard supports legacy three-tab profiles plus Controls, Performance, Inbox and Launch. Weather requires a saved location. Remote art, local lyrics, output capture, history and sensors/GPU require separate saved grants. Never restore grants from backups. Keep the native notification server and audio session. The optional Pulse client uses pipewire-pulse. No accounts required.
4. Settings → Accounts & Integrations opens the lazy hub. KWallet holds one grant per provider. Separate Google projects for Calendar and Gmail. No unattended account sync. WhatsApp, Telegram and Discord remain external. The private tools file is separate from profile exports. Never publish client files, device codes, account data or local notes.
5. Settings → Desktop widgets and Launcher providers are opt-in. API 1 grants one built-in source or a plain label. Layout exports carry placements and timing only. Keep the desktop click-through, power rules read-only, searches bounded and stale replies discarded. Never export grants. Test output changes, native handoffs, assistive tech and input on real KWin.
6. Next, start with the [read-only target preflight](docs/PREFLIGHT.md). Use [the test contract](docs/VERIFICATION.md) for open target work including paired native/minimal/full measurements and the eight-hour soak. Keep account consent and owner checks separate. No laptop deployment, official key or distribution license. Never treat offscreen results as physical proof.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, local permissions and provider eligibility remain open.
