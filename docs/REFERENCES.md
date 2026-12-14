# Implementation review

Read this with the [commit and license manifest](PROVENANCE.md). The five file hashes in the supplied brief match the inspected blobs. The manifest records repository commits separately. The review covered the relevant paths, tests and interface definitions. No upstream installer, service or test suite ran.

## The two owners we must preserve

### Dynamic Desktops

The script identifies itself as `dynamicdesktops` 0.5.0 in `package/metadata.json`. `src/workspace.js` copies live handles to a snapshot, checks the selection and validates changes. `src/policy.js` refuses a sole-desktop deletion. Removing the first selects the next surviving desktop, otherwise the previous one. Unreliable window assignments cause an error instead of treating a desktop as empty. `src/dynamic.js` tracks owned spares in memory, uses settle and cleanup timers and excludes renamed desks from automatic removal. Sticky, panel, notification and desktop windows do not occupy a specific desk. Minimized windows do.

`src/shortcuts.js` binds four named actions. The optional editor in `package/contents/settings/kde.py` queries KGlobalAccel for KWin actions. The decisive evidence is `tests/kwin.sh`, which calls `org.kde.kglobalaccel.Component.invokeShortcut` on `/component/kwin`. That is a candidate dispatch route, with no new script or key binding needed. It provides no atomic expected-desktop precondition. Check selection immediately before dispatch, refuse stale requests and verify the result afterward. If a race cannot be made safe for removal, offer the existing shortcut only. Never retry an uncertain removal.

The project's own compatibility report covers a virtual Ubuntu Wayland session, including two scales and automated cleanup. Its Grid drag test was on X11. Physical Wayland dragging and coexistence with Casandra are untested. Reuse the cases in `tests/lifecycle.test.js`, `tests/dynamic.test.js` and `tests/grid_drag.py` as regression requirements in an isolated session.

### SKWD-Wall Custom and upstream

The custom v2 picker in `src/app/update/navigation.rs` sends a tracked Plasma lock request. `src/app/runtime/results/dispatcher.rs` checks the returned target and success flag before applying a pending desktop item. A cached still is needed for motion content on the lock screen. Opening the existing picker is the safe entry point. Its reset installer can move preferences and replace packages. Do not invoke it.

The upstream and fork versions of `src/infrastructure/theme/palette.rs` match. Both decode a flat picker palette with aliases such as `primaryText` and `on_primary`. The fork's `scripts/install-custom.sh` pins Deck to the exact beta.29 revision in the manifest. That source resolves the following ambiguity.

| Deck source, relative to crates/ | Consequence |
|---|---|
| `skwd-config/src/settings.rs` | `cache_dir_of` considers configuration and the `SKWD_WALL_V2_CACHE` override. Never assume a fixed home path. |
| `skwd-wall-core/src/infrastructure/theme/application.rs` and `bridge_preview/session.rs` under the same infrastructure tree | The picker palette uses an atomic write. Preview can also overwrite and restore the same file. File changes alone cannot establish a successful apply. |
| `wall-proto/src/event_catalog.rs` and `rpc_catalog.rs` | The catalog distinguishes `skwd.wall.applied` from `skwd.wall.theme_done` and includes `subscribe` and `theme.current`. These are suite protocol identifiers, not D-Bus names. |
| `skwd-walld/src/infrastructure/theme_worker.rs` and `rpc/router.rs` | Jobs publish source, ok, requested and effective backend. Snapshot recording can fail even after apply succeeds. Query the applied state and validate it. |
| `skwd-wall-core/src/infrastructure/theme/profiles.rs` | `current` can return no applied state. The saved value has palette, dark and source, with optional scheme. There is no promised Casandra revision or output field. |
| `skwd-walld/src/infrastructure/watcher.rs` | External provider imports can emit a successful event. Test separately for stale state. Never infer a wallpaper change solely from this event. |

First test the matching installed client transport, framing, ownership and event sequence. Subscribe before snapshot, serialize refreshes, compare relevant source identities in memory, discard stale replies, deduplicate by normalized palette and mode. Allocate revisions locally. A preview/cancel pair must leave no persistent change. If unavailable, test a user-approved additional template with live preview disabled and a dedicated destination. Otherwise keep a fixed or last valid palette. Do not patch either repository here.

## Visual and technical references

| Reference | Inspected behavior | Decision |
|---|---|---|
| Caelestia Shell | `modules/bar/BarWrapper.qml` separates reservation width from hover and fullscreen visibility. `modules/dashboard/Wrapper.qml` ties opacity and offset to one value and retains its loader through exit. `modules/notifications/Notification.qml` uses loaders, shapes and transitions. | Give each output one placement coordinator. Animate a single expansion progress value, keep the exiting content alive, then unload it. Bound the input region separately. |
| Original services, Nexus, dotfiles and CLI | `services/Hypr.qml` imports Hyprland types. `services/Wallpapers.qml` performs wallpaper operations. `modules/nexus` groups settings by feature. Lua keybinds dispatch commands and the Python CLI separates IPC inspection and messages. | Share action IDs and settings metadata. Leave wallpaper writes to SKWD. No Hyprland commands, Arch dependencies, wholesale configuration or Python daemon. |
| Caelestia KDE | The KWin architecture guide and `shell/plugin/src/Caelestia/Services` split active-window protocol handling, desktop manager signals and GlobalShortcut/KeybindsModel. The workspace tracker adds a socket. `shell/services/Kwin.qml` wraps actions for QML. | Use separate desktop and window capabilities. Reject the port's direct create/remove operations, optional gesture effect and global Quickshell desktop-entry override. Discrete state works without swipe progress. |
| KDE settings and extensions | `BarWidgetRegistry.qml` registers and removes per-plugin specs. `PluginLoader.qml` instantiates components. `Colours.qml` has preview and reload logic. `GithubActivity.qml` uses an external process, GraphQL and a timer. | Use typed manifests, transactional preview, owner-scoped cleanup and one Rust GitHub client with conditional fetch and bounded cache. Arbitrary QML has user privileges. |
| KDE installation and locking | `assets/org.quickshell.desktop` requests restricted interfaces for a shared executable. The lockscreen guide changes the Plasma shell package while retaining KDE authentication. | Neither change belongs in the baseline. A dedicated executable is preferable if restricted access is needed. Preserve native greeter and SDDM. |
| Noctalia | `ARCHITECTURE.md`, `src/app/application_poll_sources.cpp` and `lib/wayland/surface.cpp` separate event acquisition, frame preparation, update, layout and paint. `src/shell/bar` uses widget instances per display. `src/shell/dock` separates dock instances. | Borrow invalidation and lifetime rules. Use Qt's scene graph instead of transplanting the native C++/GLES renderer. Both supplied Noctalia URLs resolved to the same commit during this review. |

All secondary candidates have an implementation pointer and decision in [Provenance](PROVENANCE.md). They are inspiration only. No secondary project has been certified on the target.
