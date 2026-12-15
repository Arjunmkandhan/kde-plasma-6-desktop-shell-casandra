# Phase 3 · Wallpaper, appearance and motion

15 December 2026 · [Tested code](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/8385dad41bce7815df13f786e8ad1166057e4c16) · [User guide](../README.md) · [Acceptance criteria](../TASKS.md)

T15–T18 are implemented for developer preview. Local checks cover both build configurations. Live SKWD, KWin, dual-display and hardware acceptance remain open. Keep the original shortcuts, picker, daemon, desktop plugin and native lock screen available.

## T15 · Commands and ownership

The [custom picker](https://github.com/Arjunmkandhan/skwd-wall-custom/tree/484141b3a621ee7e44911ef2b6aa233ca8bcab6e) documents a user-local installation and a system package. Auto checks `~/.local/bin/skwd-wall-custom`, the matching application under `~/.local/lib/skwd-wall-custom/`, then `/usr/bin/skwd-wall-custom`. Local and System restrict the search. The canonical target must be a regular executable with the custom name. This checks availability, not binary provenance. No PATH search, shell, installer, stock fallback or background probing. Off clears Casandra's wallpaper bindings after confirmation and save. The separate color subscription has its own switch.

| Casandra action | Owner operation | Success means |
|---|---|---|
| `wallpaper.open` | Custom executable without arguments | Dispatched. A second launch may toggle an existing window. |
| `wallpaper.mixer` | Custom executable with `--mixer` | Dispatched. |
| Open profile button | Custom executable with `--profile` and a single profile ID | Requested for this launch. SKWD resolves the ID. |
| `wallpaper.settings` | Helm `ui open settings` | Toggles settings in the running picker. The suite targets its active picker. Close a stock picker first. |
| `wallpaper.next` and `wallpaper.previous` | Helm `next` and `prev` | Steps active playlists using SKWD's default output selector, which is all outputs. |

The [Deck command implementation](https://github.com/liixini/skwd-deck/tree/2f7ea97a6e3a9c3802696fa94313740da16c5303/crates/skwd-helm/src) defines the control verbs. The adapter resolves the companion beside the custom binary or in `/usr/bin`. It checks for `skwd-helm 1.0.0-beta.29` before each control request. Both probe and command run asynchronously with a 2.5 s timeout each. Another command while busy is refused. A CLI reply of `queued` acknowledges dispatch to this check. Read Wallpaper for the outcome. Neither dispatch nor an accepted playlist step proves a new wallpaper is visible. Existing same-user session bus access to Invoke includes these fixed IDs. There is no remote executable, profile argument or arbitrary command field.

### Picker-local matrix to verify on Plasma

Test in a disposable profile with a working custom picker and no global grabs for the local combinations. Repeat each image case with Static, Follow last applied and Unmanaged as the starting preference. Restore the test preference between trials.

| Picker input | Still image | Video or supported scene | Failure case |
|---|---|---|---|
| Enter | Apply original desktop image | Apply original media | Existing SKWD lock preference continues to govern. Check desktop and lock separately. |
| Super + Shift + Enter | Set original lock image only | Set cached lock still only | Missing preview or denied daemon request must leave the desktop alone. |
| Super + Ctrl + Enter | Set lock first, then original desktop | Set cached still, then original media | No desktop apply on failed or mismatched lock confirmation. Change selection during the request and verify the original selection wins. |
| Esc | Close or dismiss the current overlay | Same | A canceled preview must leave Casandra colors unchanged. |

Both lock shortcuts select Static image. Check lock behavior via Plasma and leave SDDM alone. These semantics come from the pinned [navigation](https://github.com/Arjunmkandhan/skwd-wall-custom/blob/484141b3a621ee7e44911ef2b6aa233ca8bcab6e/src/app/update/navigation.rs) and [confirmation](https://github.com/Arjunmkandhan/skwd-wall-custom/blob/484141b3a621ee7e44911ef2b6aa233ca8bcab6e/src/app/runtime/results/dispatcher.rs) code. Casandra tests cover key reservation and delegation. They cannot establish what appeared on the physical lock screen.

## T16 · Color source

Follow SKWD is opt-in. Casandra connects to the absolute `SKWD_WALL_V2_SOCK` override or `$XDG_RUNTIME_DIR/skwd-wall-v2/wall.sock` and checks the peer UID. With no private runtime path, use fixed colors. The [wire client](https://github.com/liixini/skwd-deck/blob/2f7ea97a6e3a9c3802696fa94313740da16c5303/crates/wall-proto/src/client.rs) and [router](https://github.com/liixini/skwd-deck/blob/2f7ea97a6e3a9c3802696fa94313740da16c5303/crates/skwd-walld/src/infrastructure/rpc/router.rs) define newline-delimited JSON and method names.

1. Subscribe before requesting `theme.current`. On a successful `skwd.wall.theme_done`, invalidate any earlier request, coalesce for 60 ms and requery. Ignore preview, lock and wallpaper-only messages. A failure cancels queued reads.
2. Match correlation ID and event source. Validate a nonempty source, boolean dark flag and all nine [required role colors](https://github.com/liixini/skwd-deck/blob/2f7ea97a6e3a9c3802696fa94313740da16c5303/crates/skwd-wall-core/src/infrastructure/theme/profiles.rs). Keep the previous palette if text contrast fails. Fall back to the validated text color for unreadable accents and secondary text. Identical palettes produce no repaint signal.
3. The transport caps lines at 256 KiB and handles up to 16 per turn. It strips optional scheme and identifying fields before the 64 KiB core bridge. Reconnect up to five times with exponential delay after loss. Manual refresh starts another attempt. Disconnect on fixed selection or recovery.
4. Keep the last good palette in memory during interruptions. On restart query the daemon again and use the user's fixed selection until a good snapshot arrives. The protocol supplies no authoritative output ID or revision in the applied snapshot. A stale same-source snapshot is indistinguishable from an unchanged palette. Never infer success from a cache write, recolor KDE applications or derive colors from moving frames.

## T17 and T18 · Appearance and motion

The original schema 2 remains readable. New fields have defaults. A fixed style JSON document has version 1, theme and design. Import previews only those appearance fields and switches to fixed colors. App icon names stay local to the Casandra profile. Unavailable overrides fall back to the app icon. A malformed preset leaves the current style in place. The contrast floor for text and accents is 4.5 to 1 on surface, canvas and tint. These calculations use opaque color roles. Verify real translucency separately.

Each window shares a color timeline. Changing polarity or selecting Contrast skips the fade. Efficient limits indicator transitions to 100 ms and skips decorative motion. Balanced enables panel, dock, press and color transitions. Full adds stagger and press ripples. Pause affects the session only. Saved reduced motion takes precedence when unpausing. Glass uses adjustable translucency without screen capture or a compositor blur request.

## Local evidence and remaining checks

Debian 13 amd64, Rust 1.94.1, Qt 6.8.2, release builds, offscreen Qt Quick software renderer, disposable homes and session bus disabled. Ran the [build commands](../README.md) with tests on, repeated with both optional features off, and ran the following local checks.

~~~bash
cargo fmt --all --check
cargo clippy --locked --offline --all-targets -- -D warnings
cargo test --release --locked --offline -- --nocapture
ctest --test-dir build -V
scripts/preview --dry-run
~~~

19 Rust tests and all three CTest suites passed in the tested configurations. The two builds overlapped. Use the numbers below as functional stress observations only. Follow the [measurement protocol](VERIFICATION.md) for target comparisons.

| Workload | Full build | Reduced build | Still required |
|---|---|---|---|
| T15 · 20 launches to a temporary argument recorder, dispatch min / median / max | 460 / 886 / 8368 µs | 347 / 595 / 1534 µs | Repeat against the owner picker. Measure dispatch, first presented frame and accepted input separately, including cold and warm launches. Run the matrix above. |
| T16 · Unix socket pair, 100 events | One coalesced read, split frame accepted, duplicate ignored and invalid input disconnected | Same | Run the real daemon, preview/cancel, change color alone, try external import, deny service, restart and compare the applied source. Measure event-to-frame latency. |
| T17 · 100 live theme edits | 2516 ms | 2542 ms | Measure presented frames, contrast, peak memory, retained resources, mixed scales and two displays. These edits include the settings UI. |
| T18 · 100 reversals per mode with intentional waits, Efficient / Balanced / Full | 355 / 362 / 537 ms | 350 / 363 / 371 ms | Trace actual frame pacing and wakeups at rest on AC and battery. Verify interrupted transitions and input regions on KWin. |

Additional checks cover both installation layouts in temporary directories, absent and non-executable targets, stock and broken symlinks, wrong helper version, literal profile arguments, 100 disable/enable cycles, stale source and invalid palette rejection, five fixed palettes, style round trips, blocked recovery actions and immediate reduced-motion endpoints. No live owner installation or account data was used.

**Idle observation.** A separate 60 s sample of the full release executable in default offscreen preview, with the settings window closed, fixed colors and no session bus, measured process PSS of 56,877 to 56,873 KiB and CPU of 0.017% of one logical core using `benchmarks/idle`. Sampling began after a three-second startup allowance. This single process sample excludes a real compositor, live tray, renderer, picker and desktop services. The matched Kubuntu baseline, GPU wakeups and full-session budgets remain open.
