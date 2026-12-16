# Requirements and traceability

The supplied 14 December engineering brief is the primary specification. The owner's later directions set the repository, main branch, phase authorization and end-only CI. This public index preserves the feature scope and section references without publishing the private handoff. Casandra is the repository working name for the project called Nexus in that brief.

P0 protects the system and enables the platform. P1 covers daily use. P2 covers richer integration and polish. P3 is optional research. Mixed priorities apply to the basic and extended features in a row. Each task ID links conceptually to its acceptance test and performance workload in [TASKS](../TASKS.md). R01–R06 have [partial Phase 1 evidence](PHASE1.md). R03–R08 have [Phase 2 implementation and isolated evidence](PHASE2.md). R09 and R10 have [Phase 3 implementation and isolated evidence](PHASE3.md). R11–R18 have [Phase 4 implementation and isolated evidence](PHASE4.md) for their T19–T32 scope. R15, R17 and R19–R23 have [Phase 5 evidence](PHASE5.md) for T33–T42. Live authorization, optional client extensions, later tasks and physical acceptance remain open.

| ID | Brief | Priority | Owner and scope | Verification IDs |
|---|---|---|---|---|
| R01 | 0–3, 18 | P0 | Target, existing owners, reference analysis and licenses | B0–B3, T48 |
| R02 | 5–6 | P0 | Rust core, Qt host, measured bridge, no compositor replacement | B4–B5, T01 |
| R03 | 6.1, 13 | P0 | Module registry, optional capabilities, bounded state, permissions, lifecycle and CLI | T02, T04, T43 |
| R04 | 6, 10 | P0 | XDG config, migration, first run, settings search, undo, recovery and profiles | T03, T05, T44 |
| R05 | 7.1 | P0–P2 | Multi-edge bars, clock, zones, overflow, menus, styling and tray host | T06–T07, T17, T46 |
| R06 | 8 | P0–P1 | Native ownership, configurable global, contextual and local actions | T04, T09, T46 |
| R07 | 4.1, 7.4 | P0–P2 | Shared desktop model, lifecycle delegation, style variants, drag, existing tiler and native grid | T10–T13 |
| R08 | 7.1, 7.4 | P1–P2 | App identity, grouped dock, attention, controls, preview, pinning and intelligent hiding | T12–T14 |
| R09 | 4.2, 7.3 | P0–P1 | Custom picker, static/video/scene and lock behavior, palette activation and recovery | T15–T17 |
| R10 | 9, 11.2 | P1–P2 | Visual tokens, animated panels, optional glass and effects, user-adjustable motion | T17–T18, T46 |
| R11 | 7.2 | P1–P2 | Dashboard tabs, calendar, weather, session information, drawers and keyboard focus | T19–T20 |
| R12 | 7.5 | P1–P2 | Real player discovery, preferred player, capabilities, transport, seek, shuffle/repeat, time and art | T21–T22 |
| R13 | 7.5, 7.9 | P1–P2 | Mixer, mic status, spectrum and waveform, optional licensed lyrics | T22–T24 |
| R14 | 7.9 | P1 | Network, pairing, brightness, displays, battery, profiles, inhibition and native session | T25–T28 |
| R15 | 7.9, 13 | P1 | Privacy, capture and native authorization | T29, T31, T33 |
| R16 | 7.10, 11 | P1–P2 | CPU per core, RAM/swap, storage and I/O, network rates, sensors, battery, processes and opt-in active GPU/VRAM/CUDA where available | T30, T47 |
| R17 | 7.6 | P1–P2 | Native notifications, supported group/actions/history, DND, quiet hours, privacy and phone integration | T31, T39 |
| R18 | 7.11 | P1–P2 | Local fuzzy search, categories, recent apps, actions, settings, native utilities, optional Baloo/files, bookmarks, conversion, clipboard and web | T32, T45 |
| R19 | 7.7 | P1 | Accounts UI, secure credential references, permission and expiry states | T33 |
| R20 | 7.7–7.8 | P2 | GitHub reader, developer widgets and selected local Git projects | T34, T40 |
| R21 | 7.6–7.7 | P2 | WhatsApp, Telegram, Discord and explicit limits on external sessions | T35–T37, T39 |
| R22 | 7.5, 7.7 | P2–P3 | Optional Spotify account, calendar, mail and separate grants | T38, T42 |
| R23 | 7.8 | P2–P3 | Codeforces read-only, documented LeetCode access only, focus, streaks, Pomodoro, notes, tasks, configured snippets, containers and SSH launch | T41, T45 |
| R24 | 6.1, 7.12 | P2–P3 | Trusted extensions, declarative widgets, snapping, click-through and profiles | T43–T44 |
| R25 | 7.9, 9–10 | P0–P2 | Keyboard, screen reader, contrast, reduced motion, scaling and settings completeness | T05, T18, T46 |
| R26 | 11, 15 | P0 | Startup, PSS, CPU, frame pacing, power, latency, failure isolation and soak | B1, B4, all rows, T47 |
| R27 | 12–16 | P0 | Reversible install, migration, recovery, user docs, supply chain, packaging and end-only CI | B2, T08, T48, final gate |
| R28 | 14, 16–19 | P0 | Evidence, handoff updates, decision history and no invented compatibility | B0, B5 and every checkpoint |

## Detailed contracts

[Widgets, layouts, launcher providers and access](PHASE6.md) documents the implemented scope of R18, R24 and R25 and remaining target checks.

[Interaction design](EXPERIENCE.md) defines visual variants, settings and shortcuts. [Accounts](ACCOUNTS.md) defines login and privacy. [Compatibility](COMPATIBILITY.md) and [Reference analysis](REFERENCES.md) cover protected dependencies. [Verification](VERIFICATION.md) includes physical acceptance. Update this trace when a scope decision changes.

## Explicitly outside the first release

Retain future options for a KDE-supported greeter visual package only, deeper compositor previews, optional cursors and original art, additional permitted connectors, an independently reviewed extension catalog and a separately benchmarked pure Rust renderer. These require separate evidence and scope decisions. Keep KDE authentication, Dolphin and KRunner. Never emulate independent monitor desktops, replace authentication, expose unsupported account access, install another wallpaper renderer or enable a second automatic desktop manager.
