# Casandra work queue

**Phase 7 developer candidate through T48 on main.** [T01–T08](docs/PHASE1.md), [T09–T14](docs/PHASE2.md), [T15–T18](docs/PHASE3.md), [T19–T32](docs/PHASE4.md), [T33–T42](docs/PHASE5.md) and [T43–T46](docs/PHASE6.md) have local evidence. Target sign-off remains open. See [T47–T48](docs/PHASE7.md) for benchmark limits, installation and remaining target gates. Keep all work on `main`. Keep [CONTEXT.md](CONTEXT.md) current at each stop. Use local checks during development. The [final CI run](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892) passed all five jobs on `a22a6fd`.

[Requirements](docs/REQUIREMENTS.md) · [Delivery rules](docs/IMPLEMENTATION_PLAN.md) · [Test and benchmark protocol](docs/VERIFICATION.md)

## Prerequisites outside the task count

| ID | State | Work and exit evidence |
|---|---|---|
| B0 | Complete | Read the full brief, establish the empty-repository baseline, review sources and licenses, document contracts, risks, task order and tests. Source evidence only. |
| B1 | Equivalent only | Run [read-only preflight](docs/PREFLIGHT.md) on target. Record versions, shortcuts, owners, screens, native PSS/CPU/power, available tools and isolation path. Resolve mismatches before dependent tests. |
| B2 | Isolated KWin | Prepare a disposable Plasma session with its own user bus, backed-up state and no real credentials. Verify safe exit, preview-only paths, dry-run manifest and independent rollback before any mutation. Record reproducible toolchain candidates and package simulations. |
| B3 | Partial | In isolation probe KWin model and permitted window protocol, KGlobalAccel delegation, tray/notification ownership, SKWD applied state versus previews and permission denial. Save sanitized traces and fallback decisions. Do not edit owner projects. |
| B4 | Transport comparison in C | Compare A and B, plus C if required, under [ADR 0001](docs/adr/0001-bridge.md). Exercise real windowed and unused-edge previews, focus, reservation, reconnect, crash exit and independent recovery. Measure matched release workloads. |
| B5 | Host selected, target open | Record chosen host, versions, measured results, install and rollback commands, limitations and supported fallback matrix. Demonstrate native lock, picker and desktop behavior unchanged. No T01 until the bridge and recovery are evidenced on target or a clearly identified equivalent with physical gaps tracked. |

## Reading a task

Each row is one independently testable change. The dependency column lists direct prerequisites for that slice. Respect phase exits even when a dependency is earlier. These are development dependencies, not runtime requirements to keep optional modules enabled. A numbered task remains open until its acceptance and benchmark evidence are recorded. The benchmark column names a workload and the [common gates](docs/VERIFICATION.md) to apply. Every row also requires isolation test **I**. Paths are proposed, relative to the [architecture](docs/ARCHITECTURE.md).

### Phase 1 · First usable bar

The preview implements the eight slices below. [Per-task results](docs/PHASE1.md) include the exact workloads run, deviations and remaining work. Keep the original acceptance criteria open until measured. The four built-in widgets currently have one placement each. Storage tests use a separate 100-ID catalog for the scale workload.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T01 | B5 | `app`, `crates/core`, `native/qt`. Pin builds and render local clock through selected bridge. | Clean offline runtime shows real time, exits without touching Plasma and handles host restart. | S + R, 10 warm launches and 5 cold starts |
| T02 | T01 | `core/registry`. Manifest validation, provider leases, ordered snapshots, resync and cancellation. | Swap clock provider, reject cycles, missing capability and stale epoch. Last lease stops work. | E, 1,000 changes to 20 consumers |
| T03 | T02 | `config`. Versioned TOML, profile validation, atomic save, migration backup and recovery. | Interrupt a migration, import an invalid and a newer schema, retain last working profile. | D, 100 save/load cycles with 100 widgets |
| T04 | T02 | `platform` and `cli`. Capabilities, action registry, diagnostics and safe-mode exit without QML. | UI and CLI reject the same bad ID, unauthorized arguments and stale state. Recover with broken UI. | E, 1,000 actions and 20 owner changes |
| T05 | T03, T04 | `ui/settings`. Onboarding, search, preview, undo, module switches and safe defaults. | Keyboard-only user edits, cancels and persists a setting offline. Disable a view without losing config. | F + D, 100 edit/cancel cycles |
| T06 | T05 | `ui/modules/bar` and surface coordinator. Edge layout, clock, zones, reorder and overflow. | Test four edges, small screen, fullscreen, click-through gaps, native panel coexistence and time change. | F + R, 100 reveals and 60 minutes idle without seconds |
| T07 | T06 | `system/tray`. SNI host and menu adapter with native fallback. | Existing watcher remains owner. Exercise attention, nested menus, disappearing app and watcher restart. | E + F, 25 items and 100 menu cycles |
| T08 | T06 | `scripts` and `cli/recovery`. Local preview, dry-run, single instance and safe disable. | Preview crash leaves native desktop usable. Dry-run writes nothing. CLI works without renderer. | S + D, 20 crash/recover cycles |

### Phase 2 · Keyboard, desktops and dock

T09–T14 landed in [db7588b](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/db7588b0c2611c887624a9405747e35077c55d09). [Per-task evidence and outstanding acceptance](docs/PHASE2.md) cover the tested variants and native fallbacks. Removal stays on the owner's shortcut because the remote API lacks a conditional target. Keep physical tests open.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T09 | T04, T05 | `platform/shortcuts` and shortcut editor. Register only owned keys, detect conflicts, restore and export. | Reject remapped and secondary collisions. Roll back a partial apply. Picker keys stay local. | E, 500 actions and 100 rebind cycles |
| T10 | T04, T06 | `workspaces/model`. Subscribe to KWin desktops and render stable-ID indicators. | Rename, reorder, remove, restart and resume with no stale selection. All outputs agree. | E + F, 25 desks and 200 switches |
| T11 | T09, T10 | `workspaces/actions`. Delegate existing actions, ordinary switch and editor/Overview/Grid access. | Run the protected desktop matrix. Reject stale deletion, ambiguous result and missing registration. | E, 50 isolated create/navigate/remove sequences, zero retries |
| T12 | T04 | `platform/windows`. Permission-aware app, window, state and output model. | Exercise native, Flatpak and Snap identities where installed, lost owner and denied interface. No invented occupancy. | E, 200 window records and 1,000 focus/title changes |
| T13 | T10, T12 | `ui/modules/workspaces`. Style picker, names, occupancy, drag and optional verified tiler actions. | All indicator styles reflect real IDs. Move a window or hand off to Grid. Preserve floating behavior. | F, 100 style switches and 50 moves across outputs |
| T14 | T06, T12 | `ui/modules/dock`. Pin, group, reorder, launch, focus, minimize, intelligently hide and expose window controls. | Relaunch pinned app, validate Wayland activation, attention and custom actions. Denied controls fall back to native tasks. | F + R, 50 pins, 100 windows, 100 hover/hide cycles |

### Phase 3 · Wallpaper, appearance and motion

All four implementations are available. [Local results and remaining acceptance checks](docs/PHASE3.md) distinguish isolated tests from live SKWD, dual-display and performance verification. No owner software was installed or modified.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T15 | T04, T09 | `wallpaper/picker`. Discover custom launcher, expose settings and supported commands. | Both install modes and missing executable handled. Complete lock and desktop shortcut matrix. | S, 20 launches, compare dispatch and picker cost separately |
| T16 | T15 | `wallpaper/palette`. Validate applied snapshot, event order, deduplication and fixed override. | Preview/cancel, lock-only, failed apply, stale source, color-only edit and restart produce correct theme. | E, 100 event bursts including malformed and duplicate data |
| T17 | T05, T16 | `ui/design`. Semantic tokens, presets, icon overrides, accessible colors and live preview. | All surfaces follow fixed or dynamic palette. Bad preset restores previous contrast-safe theme. | F + D, 100 palette switches on two outputs |
| T18 | T17 | `ui/animations` and effects editor. Shared motion tokens, morphs, reduced motion and quality modes. | Interrupt and reverse each transition. No stuck input surface. Unsupported blur falls back to opaque or translucent. | F + R, 100 transitions per profile, zero idle animation ticks |

### Phase 4 · Daily desktop services

T19–T32 are implemented for local preview. [Evidence and remaining checks](docs/PHASE4.md) separate local tests, isolated services and pending physical acceptance. The tests and benchmarks below remain the release criteria. Measure matched idle impact before starting accounts.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T19 | T18 | `dashboard`. Tabs, drawers, calendar, user/session cards and focus return. | Keyboard, click-away and resize work on small and mixed-scale screens. Date rolls over correctly. | F, 100 tab/open/close cycles |
| T20 | T19 | `system/weather`. Optional manual-location provider with attribution, cache and retry. | No location request by default. Test revoked consent, stale weather and missing network. | N, 20 opens per cache period |
| T21 | T19 | `media/mpris`. Discover, select and control players, track progress and seek. | Spotify plus another player, disappearing player, missing browser capabilities and external seek all reconcile. | E + F, 5 players and 100 track/seek changes |
| T22 | T21 | `media/art`. Bounded art pipeline, local accent, optional licensed lyrics and original mascot. | Oversized and late art rejected. Missing rights or lyrics hide feature. No unrelated color changes. | D + F, 200 unique covers and rapid track skips |
| T23 | T19 | `system/audio`. PipeWire/WirePlumber mixer, stream routing, mute and native fallback. | Hotplug, default sink changes, per-app volume, mic state and denied control match actual state. | E, 32 streams and 100 changes |
| T24 | T21, T23 | `media/spectrum`. Optional consented output visualizer, linear, circular and waveform modes. | Confirm source is output. Pause, hide, lock or disable stops capture and worker. | F + R, active then hidden for 5 minutes each |
| T25 | T19 | `system/network`. NetworkManager wired, Wi-Fi, VPN and hotspot actions. | Pending and rejected auth never show success. Native agent handles secrets and reconnect. | E, 100 access points, 20 reconnects, no repeated idle scans |
| T26 | T19 | `system/bluetooth`. BlueZ status and native pairing route. | Distinguish paired, connected and partial profile. Handle removal and denied pairing. | E, 30 devices and 50 state transitions |
| T27 | T19 | `system/display`. Brightness, display settings, night color and optional OSD. | Hardware changes reconcile per output. No duplicate OSD, unsafe writes or unsupported DDC control. | E + F, 100 slider changes and 10 hotplugs |
| T28 | T19 | `system/power`. UPower, available profiles, inhibitors and confirmed native session actions. | Battery absent, lock, cancel, sleep/resume and denied requests preserve KDE authority. | E + R, 100 battery changes and 10 resume cycles |
| T29 | T19 | `system/privacy`. Verified mic/camera/share indicators, Spectacle and portal requests. | Deny screen capture and revoke source. Unknown indicator never implies privacy assurance. | E, 50 request/cancel cycles, zero idle capture |
| T30 | T19 | `system/metrics`. Shared visible-only resource sampler, optional sensor and active-GPU tiers. | Missing sensors show unavailable. Hidden sampling stops. No RTX wake for telemetry. | R + F, 5 minutes per profile under idle and compile load |
| T31 | T19 | `notifications`. Native coexistence, supported events, history policy, actions, grouping and DND. | Keep server ownership. Validate replacement, expiry, search, clear, lock privacy and native-only mode. | E + D, 1,000 events, bounded retained data and expiry |
| T32 | T09, T19 | `launcher`. Desktop-entry search, favorites, KRunner, action palette and native utilities. | Keyboard launch handles quoted paths safely. Existing KRunner plugins, Klipper and shortcuts work. | F + E, 5,000 entries and 100 queries |

### Phase 5 · Accounts and productivity

T33–T42 are implemented for local preview. [Phase 5 evidence](docs/PHASE5.md) distinguishes local and private-bus checks from live account, phone and hardware tests. Telegram and Discord use official external clients. Optional TDLib and Discord OAuth are excluded. Keep the following release checks open until observed.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T33 | T05, T04 | `accounts`. Secure store, consent, cancellation, identity states, retention and revocation. | Run the [account matrix](docs/ACCOUNTS.md). Locked keyring fails closed. No secrets in exports. | N, 100 cancelled flows and 20 expired sessions |
| T34 | T33 | `integrations/github`. Read-only auth, identity, contributions, repositories, PRs, issues, reviews, notifications, Actions and releases. | Verify real identity and allowed data, no writes, private scope denial and conditional refresh. | N + D, 10 pinned repos, 5 widgets, one shared fetch per key |
| T35 | T33 | `integrations/whatsapp`. Official Web pairing and external-session management. | Phone pairing and logout remain in official clients. Opening, cancel and expiry never set verified identity. | N, 20 opens, no resident browser engine in shell |
| T36 | T33 | `integrations/telegram`. Official client handoff and optional independent TDLib adapter. | Verify external label. If opted in, test supported auth, 2FA, encrypted session, logout and cache deletion. | N + R, 20 reconnects, separate TDLib PSS |
| T37 | T33 | `integrations/discord`. Official client or browser handoff and approved identity scopes only. | Disabled client and denied OAuth do not expose chats or false unread state. | N, 20 cancel/retry cycles |
| T38 | T33, T21 | `integrations/spotify`. Optional PKCE, approved library and playback capabilities. | Declining scopes or losing eligibility leaves MPRIS controls intact. | N, 50 page requests under quota and expiry |
| T39 | T31 | `communications` and KDE Connect adapter. Group available events and provide paired-device actions. | Unpair, lock and disable phone integration. Counts remain source-labeled. No automatic send or forwarding. | E, 2 devices and 500 mixed events |
| T40 | T34 | `developer-hub`. Repository widgets and opt-in local Git state with IDE launch. | Offline local view works with GitHub disabled. Inspect selected paths only. No implicit writes. | D + E, 20 selected repos and 100 change bursts |
| T41 | T19 | `productivity`. Independent study timer, notes, tasks, deadlines and permitted coding profiles. | Timers survive sleep, local notes work offline, rate limits honored and unsupported services absent. | D + N, 1,000 tasks and 100 timer transitions |
| T42 | T33 | `integrations/calendar` and `mail`. Separate optional OAuth permissions and agenda links. | Deny mail while using calendar, revoke one account, verify timezone and retention. | N + D, 500 events and 20 offline refreshes |

### Phase 6 · Extension and accessibility

T43–T46 are implemented for local preview. [Phase 6 evidence](docs/PHASE6.md) covers opt-in controls and automated checks. Mixed-output Wayland input, actual assistive technology and matched performance remain target checks.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T43 | T02, T05 | `plugins`. Versioned declarative extension contract, permissions, lifecycle editor and safe mode. | Reject incompatible, recursive, untrusted executable and excess-permission packages. Remove one widget without affecting another. | E + D, 100 enable/remove cycles for 20 manifests |
| T44 | T43, T19 | `desktop-widgets` and profiles. Snap, resize, per-output restore and opt-in rules. | Desktop menu and wallpaper remain reachable. Profile switches preserve user edits and native power mode. | F + R, 30 widgets and 100 profile changes |
| T45 | T32, T43 | `launcher/providers`. Optional file, calculation, clipboard, bookmark, web, emoji and explicit developer actions. | Cancel old results, honor exclusions, clear history, reject unsafe argv. No home scan or new index by default. | E + D, 10,000 synthetic hits and 100 cancelled queries |
| T46 | T44, T45 | `ui` and settings audit. Keyboard, assistive labels, localization, multiple outputs and visual refinements. | Complete all practical actions by keyboard. Test large text, reduced motion, hotplug, unsupported effects and restore. | F + R, 100 focus traversals and 20 changes of scale |

### Phase 7 · Optimization and distribution

Implementation is present. Local profiling, package verification and the disposable lifecycle ran. Matched target workloads, the eight-hour soak and real-session acceptance remain open. No stable release.

| ID | Needs | Deliverable and boundary | Acceptance test | Benchmark |
|---|---|---|---|---|
| T47 | T46, all enabled slices | `benchmarks` and profiling report. Find measured bottlenecks, change one variable at a time and retest. | Matched minimal/full/native comparison and protected regression suite. Explain any missed target. | S + R + F + E + D + N, workload matrix and 8-hour soak |
| T48 | T47, T08 | `packaging`, `scripts` and user documentation. Local install, optional deb, opt-in autostart, staged upgrades and rollback. | Clean install, update, failed migration, downgrade, crash, safe mode, restore-panel and uninstall preserve existing tools. Inventory licenses, signatures and checksums. | S + D + R, 10 complete install/upgrade/remove cycles |

## Final gate · CI only after all tasks

The [run report](docs/PHASE7.md#final-ci-results) records the tested SHA, fixes and limits. For a changed candidate, repeat the [final CI matrix](docs/VERIFICATION.md) and verify every job. The next outstanding work is the [real-session checklist](docs/VERIFICATION.md#real-session-acceptance-all-pending) on the target laptop.
