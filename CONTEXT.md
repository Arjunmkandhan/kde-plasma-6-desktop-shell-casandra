# Casandra · resume here

**Checkpoint 2026-12-14 · planning only · B0 complete · B1 next · T01–T48 untouched.** Work in this repository on `main`. The owner authorized planning commits directly to main. Stop here until explicitly asked to begin development. No implementation, CI, installation, measured baseline or physical validation yet.

## Resume in order

1. Check status, branch and new commits. Read [TASKS.md](TASKS.md), then [requirements](docs/REQUIREMENTS.md) and the documents for the current row. The original private CONTEXT attachment is the primary brief. Its provisional Nexus name maps to Casandra. Later owner directions take precedence.
2. When development is authorized, start **B1** using [preflight](docs/PREFLIGHT.md). Record actual versions, owner state, conflicts, clean recovery route and native metrics. This planning workspace was Debian 13 without a Plasma test session. Never treat it as the target. If only an equivalent session is available label its evidence and leave physical results pending.
3. Complete B2–B5 in isolation before T01. Resolve [ADR 0001](docs/adr/0001-bridge.md) using measured in-process and service prototypes. Do not silently choose Quickshell, grant a shared interpreter window access or change Qt. No remote CI until all tasks finish. Use local checks per slice.
4. At each stop update this file and the queue together. Record last completed ID, evidence or commit, tests and actual metrics, blockers and exact next action. Update compatibility and ADRs when facts change. Keep this short. Never add secrets, raw logs or personal paths.

## Keep these invariants

- Kubuntu 26.04.1 amd64, Plasma 6.6.7 Wayland, KF 6.24.0, Qt 6.10.2. Intel default, NVIDIA on demand, 16 GiB. Preserve KWin, plasmashell, native panel and locking, SDDM, KRunner, Dolphin, tiler, GPU mode and user bindings.
- Rust owns application state, providers and actions. Qt Quick owns visual surfaces. Windowed preview first. Independent settings, leases, cancellation and removal. No login required. No production mocks. Prefer native fallback over unverified control.
- Dynamic Desktops alone owns create/remove/cleanup. Its tests exercise KGlobalAccel delegation. KWin desktop IDs are authoritative. Window protocol access is separately restricted. SKWD alone owns wallpaper and lock behavior. Validate beta.29 theme completion and applied snapshot. Live previews can rewrite the palette cache. Never change either project or installation.
- [Benchmarks](docs/VERIFICATION.md) target incremental idle PSS ≤150 MiB minimal and ≤300 MiB full normal, idle CPU <1% of one logical core, native frame pacing and no needless discrete GPU wakeups. These are goals.
- [Source pins](docs/PROVENANCE.md) and [compatibility](docs/COMPATIBILITY.md) distinguish inspected code from session proof. Branding, distribution license, bridge, local permissions and provider eligibility remain open.
