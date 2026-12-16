# Architecture and module ownership

**Phase 6 preview and planned extensions.** Casandra is a per-session companion. Rust owns state, policy, configuration, data adapters and action validation. Qt Quick owns UI, accessibility and frame scheduling. Minimal Qt/KF6 native code handles interfaces that require a Qt host. The [bridge ADR](adr/0001-bridge.md) selects one process for Phase 1. The diagram includes future work.

The running entry point is `native/qt/main.cpp`. The CLI uses QCoreApplication and the session bus. The UI uses QApplication, QQuickView and embedded QML. Rust deserializes bounded JSON commands into typed requests behind a C ABI. A revisioned snapshot includes the current layout, read-only and dirty flags, and active provider requirements. Qt schedules the next aligned timer, owns the optional SNI and DBusMenu adapter and handles Wayland geometry. Save runs through QtConcurrent. Config and compiled module manifests live under `crates/core/src`. The six built-in widgets can be disabled without losing placement. No third-party loader is active.

~~~mermaid
flowchart TD
  Views["Panels, settings and drawers"] --> Bridge["Typed Qt boundary"]
  CLI["Local CLI"] --> Actions["Action registry"]
  Keys["Owned shortcut handler"] --> Actions
  Bridge --> Actions
  Actions --> Core["Rust core and module registry"]
  Core --> Config["Validated profiles"]
  Core --> Providers["Leased providers"]
  Providers --> KDE["KWin and native services"]
  Providers --> Owners["Dynamic Desktops and SKWD"]
  Providers --> Accounts["Optional accounts"]
  Accounts --> Vault["System credential store"]
  Providers --> State["Snapshots and changes"]
  State --> Bridge
~~~

## Phase 6 boundaries through T46

- Rust `extensions.rs` validates closed API 1 manifests, placements, profile rules and grants before the existing revision-checked config writer runs. All renderers ship in the Qt resource bundle. Transfer accepts layout data referencing locally installed IDs.
- Qt `studio.cpp` coalesces screen and power changes, binds the active profile to outputs and reports source demand to Host. Clock, weather and MPRIS reuse existing providers. Only visible memory tiles start sampling. The bar engine owns the shared QML context and outlives the widget views.
- Rust `search.rs` supplies bounded results through an independent cancellation epoch. Qt debounces input and dispatches only the selected row from the current response. See [permissions and limits](PHASE6.md).

## Phase 5 boundaries through T42

- `hub.rs` owns bounded local tools, file persistence and projection of provider replies into display fields. `hub.cpp` runs these on workers, checks KDE Connect state and reads only selected projects. The transient Qt Quick view releases page contents on close. The timer can continue without the window.
- `accounts.cpp` isolates KWallet calls, authorization, callbacks, refresh, fixed endpoints and private in-memory caches. QML receives display data and the temporary GitHub pairing code. Credentials stay outside the profile and renderer. Switching providers cancels pending requests. The [provider matrix](PHASE5.md) lists scope and verification limits.

## Phase 4 boundaries through T32

- Rust `dashboard.rs` checks layout permutations, bounds and hidden cards. Qt `dashboard.cpp` owns the transient window and visible clock. `Dashboard.qml` shares the bar engine and loads one tab at a time. Workspace actions use the existing desktop adapter.
- `Host::updateConsumers` derives demand from the open page, enabled features, saved location and recovery state. `weather.cpp` owns a lazy HTTPS client and a single in-memory cache. Rust `weather.rs` validates coordinates, units and observations. Only explicit Save can grant new location consent.
- `media.cpp` watches the session bus while the Media tab is open or a transport action needs discovery. Selection and playback position live in the adapter. Rust `media.rs` checks command capability and maps the requested action to a method or property. The adapter targets the current unique bus owner and refreshes state after completion. No account or audio capture service participates.
- Rust `services.rs` validates per-provider settings and computes the visualizer. Rust `metrics.rs` owns the shared sampler. `art.cpp` discards superseded track data. `sound.cpp` owns an optional Pulse connection while the mixer or verified output monitor needs it.
- `services.cpp` scopes signal subscriptions, the PipeWire observer and workers to the selected page. `providers.cpp` associates controls with native calls from the latest snapshot. Leaving a page drops stale results. A request already accepted by the OS may still take effect.
- `notices.cpp` watches lock state for capture and optional history, verifies the notification sender and retains bounded events in memory. The launcher uses its own instance of the GIO catalog in `dock.cpp` so it can run with the dock disabled.
- [T19–T32 evidence](PHASE4.md) covers these boundaries and open acceptance checks.

## Phase 3 boundaries

- Rust `picker.rs` selects the custom executable and produces fixed argument lists. Qt `picker.cpp` launches independently or runs a bounded version check and command. Disabling the launcher removes its proposed key assignments and cancels the helper. A detached owner window remains under SKWD control.
- Qt `palette.cpp` owns one optional, same-user local connection. Rust `palette.rs` owns request ordering, source comparison, validation and deduplication. No theme cache or private path is written by Casandra. The launcher and color subscription are separate options.
- Rust `design.rs` resolves fixed or applied roles and contrast-safe overrides. The host publishes a shared map when it changes. `ShellColors.qml` supplies control metrics and widget-specific accents. Style import accepts only version, fixed theme and design.
- Rust `motion.rs` bounds user preferences. `MotionTokens.qml` interpolates roles once per active window and supplies timing to controls. A session pause leaves saved preferences untouched. [Phase 3 evidence](PHASE3.md) records the decision to use translucency without capture or compositor blur.

## Phase 2 boundaries

Rust validates schema 2, shortcuts by action ID, pinned identities, desktop order, selection and operation outcomes. The native modules below adapt toolkit types and services. The UI consumes the shared model and never receives arbitrary executable strings or direct protocol handles.

| Module | Boundary |
|---|---|
| `shortcuts` | Capture and canonicalize Qt sequences, check live ownership, stage bindings and restore earlier bindings on failure. No remote method for changing keys. |
| `desktops` | Coalesce D-Bus signals, discard late replies after an owner change and resnapshot on resume. Validate a fresh snapshot before dispatch. Verify after dispatch once. |
| `windows` | Subscribe to permitted Wayland UUIDs and capability flags. Join the destination before leaving the source. Stop the subscription when disabled. |
| `dock` | Resolve installed application IDs via GIO, group task records and launch exact desktop entry actions. No scanning during idle. |
| `ui` | Workspace and application strips and four separate editor cards. One bar surface for now. Output movement and shared desktop state are independent of the future multi-bar layout. |

## Dependency rules

| Proposed path | Owns | Must remain independent of |
|---|---|---|
| `crates/core` | IDs, contracts, lifecycle, state versions, permissions, action routing and budgets | Qt, KWin, network providers and individual widgets |
| `crates/config` | Validated versioned TOML, migrations, import/export, previews, last good profile | Credentials and direct platform writes |
| `crates/platform`, `native/kde` | Capability discovery, outputs, KGlobalAccel, authorized window operations, session and service restarts | Layout preferences and desktop cleanup |
| `crates/workspaces`, `crates/wallpaper` | Independent adapters to existing owners, mapped snapshots and outcomes | Each other, tiling policy, rendering wallpapers and locking |
| `crates/system`, `media`, `notifications`, `launcher` under crates | Individually gated providers for native services, metadata and searches | Account login, Qt view lifetime outside explicit leases |
| `crates/accounts`, `integrations/<id>` | Consent, credential references, separate read-only connectors, quota and cache policy | Core startup and access to unrelated accounts |
| `crates/plugins`, `crates/cli` | Trusted module discovery, diagnostics, recovery and typed command entry | QML startup and arbitrary remote execution |
| `native/qt`, `ui/design`, `ui/components` | Thin model translation, surface coordinator, tokens and reusable accessible controls | Business logic and raw provider secrets |
| `ui/modules/<id>` and `ui/settings` | Views, editor pages, placement and local actions | Direct access to other modules' state or services |
| `app` | Composition root selecting providers and host, registering enabled modules | Module-specific policies |

Start with modules within crates. Split only when build, ownership or test isolation benefits. Providers implement inward-facing traits. The composition root supplies them. No provider imports another feature's UI, and disabling a connector must never remove the settings or recovery route. One GUI process and at most one shared core process in normal operation. Launch settings lazily. Count optional helpers separately.

## Module contract

1. Validate an ID, version, compatible API range, dependencies, optional capabilities, requested permissions, settings schema, action descriptors, widget placements and settings contributions. Reject collisions and cycles. Unavailable optional providers disable individual features with a reason.
2. Initialize without side effects. On activation acquire shared provider leases for visible consumers or explicitly enabled background duties. Return a typed snapshot with session epoch and sequence. States are Disabled, Unavailable, Loading, Ready, Stale and Error.
3. Deliver ordered changes on the GUI thread. A sequence gap, owner restart or epoch change invalidates handles and triggers resubscription and a fresh snapshot. Coalesce replaceable state by key. Never silently drop accepted command outcomes or notification events. Apply producer backpressure or report overload before accepting commands. On disconnect mark ambiguous effects unknown and reconcile.
4. On disable unregister owned actions and views, cancel work, release subscriptions, textures, shortcuts and timers, invalidate late callbacks, then shut down. The last lease stops the source. Removing a widget need not disable other views. Disabling a module, revoking access, clearing data and uninstalling are separate choices.
5. Replacement providers must pass the same contract suite with the original provider absent. First-party compiled modules and constrained declarative data only by default. In-process native code and QML are fully trusted. No untrusted execution, automatic downloads or marketplace. Require isolation and a separate threat review for executable third-party extensions.

## Event, action and data flows

**Read path.** Subscribe before fetching initial state, buffer bounded changes while loading, reconcile in order and re-read on ambiguity. Share one system subscription across outputs. Reuse model rows by stable key. Derive an output identity locally, require confirmation for ambiguous displays and store no serials in diagnostics. One coordinator owns the reserved span on each output edge. An overlay adds none. Suspend hidden work and release large resources after exit transitions.

**Write path.** A button, key or CLI command carries a stable ID, typed arguments, request ID and optional expected state. Resolve current owner, validate permissions, preconditions and intent, then show pending until native confirmation. Reject duplicate submissions. Never automatically replay a non-idempotent operation. A timeout triggers a read, not another mutation. Route disruptive actions through native confirmation and authorization. A caller cannot bypass it via CLI.

**Example.** A workspace widget sends remove-current with the displayed desktop ID. Re-read KWin, reject a stale selection, a single desk or unknown occupancy without safe confirmation. Reconfirm occupied desks. Use only the verified existing action and wait for the desktop removal and new selection. The provider reconciles the authoritative list even when signals arrive in reverse order. No direct lifecycle fallback.

**Storage.** Use the XDG config, state, cache and runtime roots under a dedicated Casandra namespace. Ignore the brief's provisional Nexus spelling until final IDs are chosen. Use private directories and owner-only files. Validate before replacing via a same-directory temporary file, flush and atomically rename, keep a migration backup and reject unsupported future versions without rewriting. Preserve disabled-module settings and unknown extension data. Use bounded SQLite only for justified optional history. Secrets stay in a secure store.

**Initial test limits, subject to profiling.** One producer per capability, 256 pending state keys per provider, 32 commands in flight per session, 1 MiB maximum control message, paged lists, image handles instead of image bytes over control IPC, 32 MiB shared decoded-art LRU. Reject oversized inputs before allocation. Use one shared async runtime if required. Bound retries with backoff and jitter, honor server retry windows, suspend offline. No UI-thread disk, network or blocking D-Bus calls.

**Privacy.** Treat IPC, text, URLs, paths, images, desktop entries and manifests as untrusted. Use desktop launch APIs or explicit executable plus argv. Disallow untrusted shell evaluation. No remote listener, global keyboard grab, telemetry, custom authentication, log of private content or background screen capture. Minimize data exposed on session interfaces. On lock hide private surfaces and suspend sensitive actions. If lock state cannot be verified suppress previews. Provide a redacted local diagnostic report and retention controls.
