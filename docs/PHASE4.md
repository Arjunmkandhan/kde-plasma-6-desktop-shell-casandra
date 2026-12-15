# Phase 4 preview · T19–T21

15 December 2026 · [Usage](../README.md) · [Queue](../TASKS.md) · [Benchmarks](VERIFICATION.md)

Only the first three Phase 4 tasks are implemented. This record covers local Release builds on Debian 13 with Qt 6.8.2, the offscreen software renderer and an isolated Linux guest. Target acceptance on Kubuntu 26.04.1, Plasma 6.6.7, Qt 6.10.2 and Wayland remains open.

## T19 · Dashboard

The bar shares its Qt Quick engine, styles and motion settings with a transient popup. Only the active tab loads content. The drawer clamps requested size and edge to available screen coordinates. The compositor has final control of position and focus. Closing the drawer releases the loaded page and stops its clock. Casandra can request focus for a previous local window. Returning to another app relies on the compositor dismissing the popup.

The local clock follows the system time zone and existing seconds and 12/24-hour preferences. The calendar follows the date until a selection is made. Today restores that binding. Uptime includes suspend. The session card uses the local account, optional `~/.face.icon` and platform details. Workspace switching delegates to the existing adapter. No desktop creation, deletion, wallpaper, binding takeover or session management was added.

The offscreen test exercises four edges on an offset screen, a 360 × 360 drawer, leap February, a year boundary, Ctrl+Tab, Escape, synthetic deactivation, module disable and 100 open → Workspaces → Today → Media → close cycles. The full and reduced runs took 9,865 and 10,898 ms respectively for all 100 cycles. These totals include page construction and event processing under concurrent host load. They cannot establish frame pacing or input latency.

## T20 · Manual weather

Weather is off in defaults and recovery. A location edit must match saved settings before it can reach the transport. The request uses the [Open-Meteo forecast endpoint](https://open-meteo.com/en/docs) with latitude, longitude, current temperature, weather code, wind speed and Unix time. The local name is excluded. Data by [Open-Meteo](https://open-meteo.com/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Casandra maps codes to short descriptions and rounds values for display. Check provider terms before distribution.

The client blocks redirects and cookie persistence, caps replies at 16 KiB and aborts a request after ten seconds. It keeps one sample in memory, refreshes after 15 minutes while visible and labels failed refreshes stale. Reject readings older than one hour or more than 15 minutes ahead at receipt. Backoff starts at 30 seconds. HTTP 429 imposes at least 15 minutes. Server Retry-After can extend the delay. After three failures or an authorization failure, wait for a manual retry after cooldown. Hiding cancels outstanding work. Clearing consent also drops the cache. Save removes the location from the active profile and weather is stripped from Casandra's rolling backup.

The deterministic transport test counted zero default requests and one request across an initial success and 20 reopens. It covers cancellation, revoked consent, offline failure, old, malformed and oversized responses, rate limits, authentication failure and retry. A separate HTTPS request with the provider's public Berlin example verified the response fields and units. No personal coordinates were used. End-to-end Qt networking on the target remains open.

## T21 · Local media

Casandra discovers up to 64 [MPRIS](https://specifications.freedesktop.org/mpris/latest/Player_Interface.html) services on demand and addresses unique owners. Manual selection takes priority over the saved preference, then an available playing source. Selection falls back when a player disappears. A progress timer extrapolates from a monotonic sample at 250 ms intervals only for visible playback with a position. Property updates trigger coalesced reads. Seeked resets the sample. Seeking requires a valid track path, duration and capability. Slider release checks the selected player and track. Optional shuffle, loop and volume requests can still be rejected by a player. No artwork fetches, playback history, audio capture, account tokens or system mixer writes.

The private bus test used five test services and 100 sequential track changes paired with 100 external seeks. It checked missing controls, pause, track-scoped SetPosition, shuffle, repeat, volume, service departure and return, hidden transport and idle progress. The pairs took 5,564 ms under QEMU software emulation including waits. Separately, VLC 3.0.24 played a two-minute local PCM WAV with dummy audio in the guest. The adapter discovered VLC, paused, sought to halfway within one second and resumed. Loading VLC's D-Bus module twice produced two services, so the successful run used its default single interface. No Spotify session or browser player was available.

## Reproduce locally

Use the [build prerequisites](../README.md). The private media tests require a fresh bus to avoid controlling real sessions. The VLC case assumes a disposable, non-root session with VLC's default MPRIS interface and a long test WAV.

~~~bash
cargo fmt --all --check
cargo clippy --all-targets --locked --offline -- -D warnings
cargo test --release --locked --offline
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASANDRA_TESTS=ON
cmake --build build --parallel 3
ctest --test-dir build -V
cmake -S . -B build-small -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASANDRA_TESTS=ON -DCASANDRA_TRAY=OFF -DCASANDRA_WINDOWS=OFF
cmake --build build-small --parallel 3
ctest --test-dir build-small -V
dbus-run-session -- env CASANDRA_PRIVATE_BUS_TEST=1 build/media-test lifecycle
dbus-run-session -- sh -ec '
  vlc -I dummy --no-video --aout=dummy "$1" &
  pid=$!
  trap "kill $pid 2>/dev/null || true" EXIT
  sleep 3
  CASANDRA_PRIVATE_BUS_TEST=1 CASANDRA_TEST_VLC=1 build/media-test vlc
' sh /path/to/test.wav
~~~

Rust formatting, Clippy with warnings denied and 23 Rust tests passed. Preview, weather, palette and window grouping passed in each build. The guest ran its own private dbus-daemon because the build environment restricts socket binding. No CI was requested.

## Outstanding acceptance

- **T19** on mixed-scale outputs, check real click-away, keyboard focus return, screen hotplug, midnight and sleep/resume. Measure input-to-frame distributions and retained memory over repeated cycles.
- **T20** on a disposable profile, verify the request destination, actual TLS, offline recovery, changing location and revocation during a request. Keep coordinates out of logs.
- **T21** on Plasma, test Spotify alongside VLC, a browser with partial capabilities, external controls and owner restart. Check no duplicate KDE key registration. Measure event latency, progress smoothness and hidden resource use.
- Apply the [shared isolation and performance checks](VERIFICATION.md) before sign-off. T22 onward remains outside this preview.
