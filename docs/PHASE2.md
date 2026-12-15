# Phase 2 · keyboard, desktops and dock

15 December 2026 · [Tested source](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/db7588b0c2611c887624a9405747e35077c55d09) · [Build and user guide](../README.md) · [Task contracts](../TASKS.md)

T09–T14 are implemented for local preview. This record separates real desktop operations, test inputs and pending acceptance. Keep Plasma, KRunner, locking, the native tray and both existing customizations available.

## What changed

**Configuration.** Schema 2 adds two optional placements, a workspace style, dock policy, pin order, window opt-in and owned shortcut lists. Older profiles retain their existing order, with new placements disabled. Loading does not write a migration. Save backs up the previous file. A fresh profile has both placements enabled, no global keys and window tracking off. Safe mode bypasses saved keys, tracking, the desktop model and tray.

**Ownership.** Casandra discovers the running Dynamic Desktops script and KWin component actions before delegation. It uses KWin’s current property for selection by live desktop ID. Create, previous and next are owner actions. The remote removal action accepts no expected ID, so a selection change could delete the wrong desktop. Production never dispatches it. Use the owner's registered key. A disposable test explicitly invokes the owner to verify removal. No second cleanup policy or shortcut overwrite. Existing tilers stay enabled. The panel's indicator context menu exposes registered KWin quick-tile actions. Grid and Overview require a loaded effect and a matching registration.

**Windows.** Only the dedicated desktop entry in a tracking-capable build requests `org_kde_plasma_window_management`. The adapter waits for explicit opt-in and an advertised UUID-capable protocol. Window titles stay in memory. Actions are checked against the current handle and flags. Sticky windows are excluded from individual occupancy. Moving a window joins the destination and waits for confirmation before leaving the original. A timeout abandons the second step. A missing permission leaves occupancy unknown and pins usable. Native Grid and Overview handle previews. No screenshot permission is requested.

**Applications.** GIO reads installed desktop entries. Exact IDs group tasks, including sandboxed applications when their reported ID matches a discoverable entry. Unresolved windows remain controllable without assigning a guessed launcher. Unknown pinned IDs are retained for unpinning. A desktop action is launched only if the entry still advertises it. Intelligent mode collapses icons for a reported active fullscreen or maximized client. The containing bar and its reservation remain. No arbitrary overlap inference.

## Evidence

The local build host used Debian 13 amd64, Rust 1.94.1, Qt 6.8.2 and KF 6.13. The networkless QEMU guest used KWin 6.3.6 Wayland, two 1280×800 virtual outputs, software rendering, a private bus and temporary unprivileged home. It ran [Dynamic Desktops 0.5.0](https://github.com/Arjunmkandhan/kde-plasma-6-dynamic-desktops/tree/cf295c1aaa44889816db8e3e000c34762adfaf08) from a separate checkout with automatic cleanup off. No existing installation was touched. The VM lacked a full Plasma shell, SKWD, real hardware and some decoration dependencies.

Ubuntu Resolute amd64 archive inspection found libkf6globalaccel-dev 6.24.0, plasma-wayland-protocols 1.20.0, libwayland-dev and libwayland-bin 1.24.0 and libglib2.0-dev 2.88.0. The KF6 API declarations and generated listener signatures were compared against the build inputs. Installed-package and compositor behavior on Kubuntu still require [preflight](PREFLIGHT.md).

| Task | Passed locally | Remaining target work |
|---|---|---|
| T09 | Primary and alternate capture, confirmation guard, 500 action validations and 100 real rebindings. A conflicting alternate owned by Dynamic Desktops was refused. Tested picker protection, JSON round trip, reset, unchanged owner keys and a simulated second-write failure with rollback. | Physical keyboard layouts, KDE-side remaps during use, session restarts and crash cleanup of the Casandra component. |
| T10 | Real rename, stable ID selection, unsubscribe and resubscribe. Rust checked reordered snapshots, 25 desktops, 200 switches, unknown selection, duplicates and overflow. KWin advertised signed positions but returned unsigned values. Both encodings are accepted. | Actual suspend, KWin owner replacement and multi-display physical sessions. |
| T11 | 50 real isolated cycles of create, previous, next, switch by ID in both directions and owner removal. The original desktop survived each cycle. Rejected stale removal and ambiguous results. First, middle, last and sole-desktop invariants were also tested in Rust. | [Protected matrix](VERIFICATION.md) with automatic cleanup, owner preferences, native effects, editor, remaps and gestures. |
| T12 | A dedicated test client received the permitted Wayland feed. Confirmed mapping, title, minimize, activation, close, unmap and stale-handle rejection. Offscreen and compile-disabled builds exercised unavailable access. | Real denied KWin policy, sandboxed apps, multiple activities, compositor disconnects and physical output changes. |
| T13 | 100 style changes covering nine styles, window transfer between two virtual desktops and back, and 50 confirmed output moves. | Physical drag input, native effect and tiler interaction, mixed scaling and assisted navigation. |
| T14 | Real pinned launch and desktop action, focus, minimize and close. Grouped 200 synthetic window records under 50 pins and processed 1,000 title and focus changes. Exercised 100 dock reveal toggles. | Real attention requests and pointer hover, multiple installed apps per group, launch activation on Kubuntu and long-running memory. |

**Local checks.** Fourteen Rust tests passed. Formatting and Clippy with warnings denied passed. Both full and reduced builds passed the preview and grouping tests. The private VM also repeated four-edge placement, tray lifecycle, duplicate rejection and session recovery. No CI was run.

**Performance samples.** A release offscreen run took 5,052 ms for 100 edit/cancel pairs, 1,651 ms for 100 combined style and dock cycles and 400 ms for 1,000 grouping updates. Rust validated 200 desktop changes in about 1.35 ms in one run. A 60.01 s offscreen sample of the default preview after a 15 s warmup measured 34,344 → 55,940 KiB PSS. The process CPU counter showed no measurable tick delta. Other processes shared libraries during the sample. These endpoint readings do not establish steady-state growth, frame latency, energy or incremental Plasma cost. Repeat the [paired protocol](VERIFICATION.md) before sign-off.

## Reproduce

Run [the build](../README.md) with tests enabled. `tests/local` runs Rust checks plus both build variants. For the isolated checks below, use a disposable KDE test user or VM with Bash, dbus-run-session, busctl, Qt Wayland, KWin virtual-output support and a reviewed owner bundle. Keep real profiles and credentials outside that environment. Use the full build. `CASANDRA_TEST_OWNER_DIR` must point to the unpacked package root containing metadata.json and contents/code/main.js.

~~~bash
cargo test --release --locked -- --nocapture
ctest --test-dir build --output-on-failure
export CASANDRA_TEST_OWNER_DIR=/absolute/path/to/unpacked/dynamicdesktops
tests/isolated build/desktop-test full
tests/isolated build/window-test
tests/isolated tests/session
tests/isolated tests/edges
unset CASANDRA_TEST_OWNER_DIR
~~~

The wrapper copies the supplied owner into the temporary data directory and registers the dedicated test executable only there. Run it with the default build directory or set `CASANDRA_TEST_BUILD` to the actual one. A window test exit code of 77 means access was unavailable. Record that result separately. Never run the owner cycle on an existing personal session.
