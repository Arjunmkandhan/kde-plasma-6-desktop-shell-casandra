# Casandra documentation

| I want to… | Start here |
|---|---|
| See what Casandra does | [Overview and features](../README.md#what-you-get) |
| Install it for the first time | [Choose your Linux distribution](../README.md#install-the-tools) → [Download and build](../README.md#download) → [Add it to the app menu](INSTALL.md#install-for-your-user) |
| Customize the desktop | [Everyday use](USAGE.md) · [Panel and startup](USAGE.md#try-panel-mode) · [Wallpaper controls](USAGE.md#wallpaper-and-colors) |
| Connect an account | [Account setup and removal](PHASE5.md) |
| Get the latest changes | [Back up settings](INSTALL.md#before-updating) → [Update from GitHub](../README.md#update-from-github) |
| Fix a problem or remove Casandra | [Troubleshooting](INSTALL.md#troubleshooting) · [Recovery and removal](INSTALL.md#recovery-and-removal) |

## Developer reference

[Bar](PHASE1.md) · [Desktops and dock](PHASE2.md) · [Appearance](PHASE3.md) · [Services](PHASE4.md) · [Accounts](PHASE5.md) · [Widgets and accessibility](PHASE6.md) · [Performance, packages and CI](PHASE7.md)

For the local test suite, follow the [build guide](../README.md#build-for-local-preview) with `-DCASANDRA_TESTS=ON` added to the CMake configuration command. Then run `ctest --test-dir build --output-on-failure`. Reserve compositor tests for a disposable desktop session.

| Start here | What it answers |
|---|---|
| [Current handoff](../CONTEXT.md) | What is settled, what remains open and where to resume |
| [Work queue](../TASKS.md) | Prerequisites, task order, acceptance tests and benchmark workloads |
| [Requirements](REQUIREMENTS.md) | Scope, priorities and traceability to the brief |
| [Architecture](ARCHITECTURE.md) · [Bridge decision](adr/0001-bridge.md) | Ownership, contracts and why the Qt host was chosen |
| [Compatibility](COMPATIBILITY.md) · [Preflight](PREFLIGHT.md) | Evidence from source and checks that still need a Kubuntu session |
| [Reference analysis](REFERENCES.md) · [Source manifest](PROVENANCE.md) · [Notices](../THIRD_PARTY_NOTICES.md) | Pinned revisions, implementation lessons and reuse limits |
| [Implementation plan](IMPLEMENTATION_PLAN.md) · [Verification](VERIFICATION.md) | Delivery gates, rollback, physical tests and performance targets |
| [Interaction design](EXPERIENCE.md) · [Accounts](ACCOUNTS.md) | Keyboard behavior, settings, visual language and provider consent |
