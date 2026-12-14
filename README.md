# Casandra

A planned Rust-first companion shell for KDE Plasma 6 on Wayland. The goal is a keyboard-driven bar, dock and dashboard that can follow SKWD colors and show the desktops managed by Dynamic Desktops. Plasma stays running. KWin keeps control of windows and the desktop grid.

**Planning only · 14 December 2026.** There is no installable shell, package or benchmark result. Task 1 has not started. The next step after authorization is a read-only baseline on the target session.

## Project map

| Start here | What it answers |
|---|---|
| [Current handoff](CONTEXT.md) | What is settled, what remains open and where to resume |
| [Work queue](TASKS.md) | Prerequisites, task order, acceptance tests and benchmark workloads |
| [Requirements](docs/REQUIREMENTS.md) | Scope, priorities and traceability to the brief |
| [Architecture](docs/ARCHITECTURE.md) · [Bridge decision](docs/adr/0001-bridge.md) | Ownership, contracts and how the renderer will be chosen |
| [Compatibility](docs/COMPATIBILITY.md) · [Preflight](docs/PREFLIGHT.md) | Evidence from source and checks that still need a Kubuntu session |
| [Reference analysis](docs/REFERENCES.md) · [Source manifest](docs/PROVENANCE.md) · [Notices](THIRD_PARTY_NOTICES.md) | Pinned revisions, implementation lessons and reuse limits |
| [Implementation plan](docs/IMPLEMENTATION_PLAN.md) · [Verification](docs/VERIFICATION.md) | Delivery gates, rollback, physical tests and performance targets |
| [Interaction design](docs/EXPERIENCE.md) · [Accounts](docs/ACCOUNTS.md) | Keyboard behavior, settings, visual language and provider consent |

The first runnable experiment will be an isolated preview. Keep the existing panel, native lock screen, KRunner, shortcuts, tiling settings and both customizations usable throughout. No reference installer is required.
