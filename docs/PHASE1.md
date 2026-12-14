# Phase 1 · developer preview verification

14 December 2026 · [Build, preview and recovery](../README.md) · [Task definitions](../TASKS.md) · [Measurement rules](VERIFICATION.md)

The preview is available from source. Local execution covers T01–T08. Physical acceptance remains open. Keep native panels, locking, shortcuts, Dynamic Desktops and SKWD-Wall Custom in place. No owner installation was available in the test guest. Casandra has no code in this phase to edit their configuration or dispatch their actions.

## Baseline and boundary

- **B1–B3** used an isolated Debian 13 amd64 environment. Release builds used Rust 1.94.1, CMake/Ninja, Qt 6.8.2, LayerShellQt 6.3.4 and optional dbusmenu-lxqt 0.2.0. Both tray settings were built and checked. Resolute package information and headers were reviewed separately. Physical package resolution and installed Qt imports are still pending.
- **B4–B5** used a networkless QEMU guest, a temporary unprivileged home, private session bus, KWin 6.3.6 virtual Wayland at 1280×800 and software rendering. The probe read KWin desktop state. The maximized test client went from 767 to 719 logical pixels high while the probe reserved 48 pixels, then back to 767 after forced exit.
- [ADR 0001](adr/0001-bridge.md) records the choice of a dedicated Qt Quick executable and a Rust static library. Quickshell was unavailable. Only the in-process and child transports under the dedicated host were measured. The preview links the Rust core into the host. Qt handles the native window, timer, tray adapter and D-Bus transport.
- A single session bus object at `io.github.casandra.Shell`, path `/Shell`, exposes `Invoke` for three fixed IDs. Other clients on the same user bus may open settings, request status or stop the shell. There is no generic execution or config-writing method. Revisit authorization before adding sensitive actions.

## Evidence by task

| Task | What ran | What still needs proof |
|---|---|---|
| T01 | Compiled and launched an offline clock in preview and panel. Repeated launches accepted a local action. See startup sample below. | First presented frame, five cold sessions, native CPU, GPU and energy. |
| T02 | Validated compiled manifests, API version, invalid IDs, cycles, missing providers, replacement graph, shared clock leases, last release and stale revisions. 1,000 graph resolutions with 20 consumers and one action per iteration took 2.60 ms in one release run. | Replacement tested at graph level. Measure actual provider teardown and event-to-frame latency on target. Runtime extensions belong to T43. |
| T03 | Tested v0 position migration, interrupted write, previous profile backup, 0600 permissions, invalid and future profiles, external edit detection and partial temp files. 100 saves plus reads with 100 widget IDs took 19.54 ms on scratch storage. | This is a test catalog using the same validation and storage functions. The shipped layout has four distinct widgets. Repeat on the target filesystem including disk-full handling. |
| T04 | CLI and UI share action validation. Unknown actions and extra arguments failed. Diagnostics and ID listing worked with no display. D-Bus status, settings and shutdown worked on the private bus. | Test real owner transitions and hung-renderer recovery. The CLI runs without QML, but a stuck GUI event loop may require foreground interruption. |
| T05 | Offscreen Qt test drove focus, search, widget relocation, toggle, undo, save, close and rollback. 100 edit/cancel pairs took 4.32 s total with tray support. | Measure actual frame timing, high contrast, keyboard focus return, small displays and assistive technology on Plasma. |
| T06 | Wayland traces confirmed top, left, bottom and right anchors with 64 px default zone, zero keyboard interactivity and configure acknowledgments. 100 offscreen hide/show cycles alternated 360 and 760 px widths. Settings stayed visible. Verified simulated minute scheduling for one hour. | Test actual 60-minute idle, fullscreen, click-through margins, concurrent native panels, focus, clock changes, fractional scaling and presentation pacing. Only one screen is coordinated in this phase. |
| T07 | Private D-Bus fixture exported 25 items. Exercised attention, primary activation, 100 nested-menu open/close cycles, item removal and 20 watcher owner restarts. The app registers as a host only. Missing watcher and tray-disabled builds preserve the native route. | Real Plasma watcher, live third-party items, menu placement and input, stale clients and native tray coexistence. |
| T08 | Verified dry-run, duplicate rejection, CLI stop, safe window without tray, no profile on unsaved exit, and 20 consecutive forced exits with KWin still responding. The next launch reacquired the lock. | Verify real lock, picker, panel, shortcuts, desktop actions and recovery in the intended session. No autostart or package migration in this phase. |

Timings above are diagnostic totals. The desktop performance gates require repeated paired measurements. No remote CI ran.

## Resource and startup samples

Two exploratory 60.01-second samples of the tray-enabled windowed preview on the build host used the offscreen Qt software backend, an unavailable session bus, default widgets, no seconds and settings closed. After ~5 s warm-up, process PSS endpoints were 52,035 → 50,121 KiB and 50,850 → 52,375 KiB across two development builds. Both measured 0.017% of one logical CPU, near the sampling resolution. These figures exclude Plasma, KWin and GPU costs. They cannot certify incremental session budgets or represent the hour-long idle workload.

On the [tested build](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/e527f851cbce31c8bda27bdea7eb08bd18bd68e7), the first launch in the virtual session answered a status request after 1164 ms. Ten subsequent launches took 1001, 991, 1022, 1185, 1036, 958, 1066, 969, 1017, 1079 ms (median 1019.5 ms). Each interval includes starting the preview, busctl probes and a 20 ms retry delay between probes. Software CPU emulation dominates these results. No screen presentation or cold boot measurement is implied. The private tray fixture took 776 ms for 100 menu cycles on this run.

## Reproduce locally

After the [build](../README.md), run the following from the repository root. `tests/local` creates two build trees. Check `diagnose` for SNI support because a missing optional package causes a native-only build. For an offline build, cache the locked dependencies first and set `CARGO_NET_OFFLINE=true`.

~~~bash
tests/local
cargo test --release --locked -- --nocapture
build/casandra diagnose
~~~

Run the next checks **only inside a disposable user or VM** with a private bus, KWin supporting virtual output, dbus-run-session, busctl, Qt Wayland and the test-enabled build. The wrapper starts KWin and creates a temporary home for each command. The tray test requires the optional library and owns a test watcher exclusively inside that private session. The recovery test kills only its own child.

~~~bash
tests/isolated tests/session
tests/isolated tests/recovery
tests/isolated tests/startup
tests/isolated tests/edges
tests/isolated build/tray-test
~~~

For physical acceptance, complete [preflight](PREFLIGHT.md) first. Record native owner state and matched baselines. Start in a window. Verify the unused edge and independent recovery route before enabling a panel. From another terminal run `benchmarks/idle PID --seconds 3600` with the actual Casandra PID. This helper records only process endpoints and average CPU. Use the [full protocol](VERIFICATION.md) for session deltas, power, active frames and repeated trials. Preserve logs privately and append sanitized measurements and remaining exceptions here.
