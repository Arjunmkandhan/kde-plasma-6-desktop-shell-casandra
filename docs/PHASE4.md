# Phase 4 preview · T19–T32

15 December 2026 · [Usage](../README.md) · [Queue](../TASKS.md) · [Benchmarks](VERIFICATION.md)

The first three sections record the T19–T21 baseline at `a5f13cb`. [Daily services](#daily-services--t22t32) covers the remaining tasks and current checks. This record covers local Release builds on Debian 13 with Qt 6.8.2, the offscreen software renderer and an isolated Linux guest. Target acceptance on Kubuntu 26.04.1, Plasma 6.6.7, Qt 6.10.2 and Wayland remains open.

## T19 · Dashboard

The bar shares its Qt Quick engine, styles and motion settings with a transient popup. Only the active tab loads content. The drawer clamps requested size and edge to available screen coordinates. The compositor has final control of position and focus. Closing the drawer releases the loaded page and stops its clock. Casandra can request focus for a previous local window. Returning to another app relies on the compositor dismissing the popup.

The local clock follows the system time zone and existing seconds and 12/24-hour preferences. The calendar follows the date until a selection is made. Today restores that binding. Uptime includes suspend. The session card uses the local account, optional `~/.face.icon` and platform details. Workspace switching delegates to the existing adapter. No desktop creation, deletion, wallpaper, binding takeover or session management was added.

The offscreen test exercises four edges on an offset screen, a 360 × 360 drawer, leap February, a year boundary, Ctrl+Tab, Escape, synthetic deactivation, module disable and 100 open → Workspaces → Today → Media → close cycles. The full and reduced runs took 9,865 and 10,898 ms respectively for all 100 cycles. These totals include page construction and event processing under concurrent host load. They cannot establish frame pacing or input latency.

## T20 · Manual weather

Weather is off in defaults and recovery. A location edit must match saved settings before it can reach the transport. The request uses the [Open-Meteo forecast endpoint](https://open-meteo.com/en/docs) with latitude, longitude, current temperature, weather code, wind speed and Unix time. The local name is excluded. Data by [Open-Meteo](https://open-meteo.com/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Casandra maps codes to short descriptions and rounds values for display. Check provider terms before distribution.

The client blocks redirects and cookie persistence, caps replies at 16 KiB and aborts a request after ten seconds. It keeps one sample in memory, refreshes after 15 minutes while visible and labels failed refreshes stale. Reject readings older than one hour or more than 15 minutes ahead at receipt. Backoff starts at 30 seconds. HTTP 429 imposes at least 15 minutes. Server Retry-After can extend the delay. After three failures or an authorization failure, wait for a manual retry after cooldown. Hiding cancels outstanding work. Clearing consent also drops the cache. Save removes the location from the active profile and weather is stripped from Casandra's rolling backup.

The deterministic transport test counted zero default requests and one request across an initial success and 20 reopens. It covers cancellation, revoked consent, offline failure, old, malformed and oversized responses, rate limits, authentication failure and retry. A separate HTTPS request with the provider's public Berlin example verified the response fields and units. No personal coordinates were used. End-to-end Qt networking on the target remains open.

## T21 · Local media

Casandra discovers up to 64 [MPRIS](https://specifications.freedesktop.org/mpris/latest/Player_Interface.html) services on demand and addresses unique owners. Manual selection takes priority over the saved preference, then an available playing source. Selection falls back when a player disappears. A progress timer extrapolates from a monotonic sample at 250 ms intervals only for visible playback with a position. Property updates trigger coalesced reads. Seeked resets the sample. Seeking requires a valid track path, duration and capability. Slider release checks the selected player and track. Optional shuffle, loop and volume requests can still be rejected by a player. The MPRIS adapter itself performs no artwork fetches, audio capture or mixer writes.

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
cmake -S . -B build-small -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASANDRA_TESTS=ON -DCASANDRA_TRAY=OFF -DCASANDRA_WINDOWS=OFF -DCASANDRA_AUDIO=OFF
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

At the T21 baseline Rust formatting, Clippy with warnings denied and 23 Rust tests passed. Preview, weather, palette and window grouping passed in each build. The guest ran its own private dbus-daemon because the build environment restricts socket binding. No CI was requested.

## Outstanding acceptance

- **T19** on mixed-scale outputs, check real click-away, keyboard focus return, screen hotplug, midnight and sleep/resume. Measure input-to-frame distributions and retained memory over repeated cycles.
- **T20** on a disposable profile, verify the request destination, actual TLS, offline recovery, changing location and revocation during a request. Keep coordinates out of logs.
- **T21** on Plasma, test Spotify alongside VLC, a browser with partial capabilities, external controls and owner restart. Check no duplicate KDE key registration. Measure event latency, progress smoothness and hidden resource use.
- Apply the [shared isolation and performance checks](VERIFICATION.md) before sign-off.

## Daily services · T22–T32

The implementation at [b5d9548](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/b5d9548bcd6bf69cdd5c25b8f3a9af840590465a) extends schema 2. Old three-tab profiles retain their order and gain enabled pages at the end. The dashboard can order all seven tabs. Disabling all six control providers removes Controls. Recovery mode suppresses the additional pages. Saved consent gates optional access. A rolling backup omits weather, remote artwork, lyrics, output capture, notification history and sensor grants.

### Media and audio

- **T22** uses a 130 ms debounce and a single decode worker. Changes in player, track or permissions invalidate old results. Read only user-owned regular files with no final symlink. PNG, JPEG and WebP require Qt decoder support. Limit input to 4 MiB, sides to 4,096 pixels and area to 10 megapixels. Output fits a 224 px square. Only the cover background uses its accent. A small original radio illustration can fill in when art is missing. Authorized local lyrics have a 32 KiB limit. No online lyrics lookup.
- Remote art is optional. HTTPS requests go only to `i.scdn.co`, `i.ytimg.com` and `lh3.googleusercontent.com` on port 443, with an eight-second limit, no cookie exchange and no redirect following. The image host sees the request, including the URL and client IP. A missing cover is valid.
- **T23** uses the asynchronous [PulseAudio client](https://www.freedesktop.org/software/pulseaudio/doxygen/async.html) through the existing PipeWire Pulse server. WirePlumber retains session policy. Subscribe to server, input, output and playback stream changes. Read back actual state after volume, mute, default-device or routing requests. Volume controls stop at 100%. On disconnect reopen Audio or use Plasma settings.
- **T24** starts recording corked and checks the default output's monitor against the source's sink association and stream device. Movement is disabled. Rust processes 512 mono samples at 16 kHz into 48 values for linear or circular spectra or a waveform. No audio files. Capture requires saved mode, enabled audio, visible Media, playing transport and a verified unlocked session. An unknown lock state disables capture. Other applications on the same output are audible to the monitor.

### System controls

Review included the [KDE Plasma 6.6.5 sources](https://download.kde.org/stable/plasma/6.6.5/) for plasma-workspace, PowerDevil, BlueDevil, KScreen, plasma-nm and plasma-pa. Check the installed services and permissions separately. Workers read bounded snapshots on demand and coalesce changes. A successful method call may still lead to a native prompt or eventual failure.

| Task | What Casandra does | What stays native or unavailable |
|---|---|---|
| T25 | Read Ethernet state, Wi-Fi radio, up to 100 cached access points per adapter and up to 128 saved [NetworkManager](https://networkmanager.dev/docs/api/latest/) profiles. Switch radio, activate saved wired, Wi-Fi, VPN, WireGuard or hotspot profiles and disconnect active connections. | Plasma handles new profiles, secrets and authentication. No periodic scans or stored passwords. |
| T26 | Read BlueZ adapters, paired devices, connection, service resolution and reported battery. Toggle power and request connect or disconnect. | BlueDevil handles pairing. Service resolution alone cannot prove every Bluetooth profile works. |
| T27 | Read PowerDevil's `org.kde.ScreenBrightness` display list and per-display range. Send `SetBrightness(iu)` and read back. | Leave OSD, display layout and night light to Plasma. No direct DDC or backlight file writes. |
| T28 | Read UPower battery state, rate, estimates and reported health, advertised power profiles and logind inhibitors. Request lock from ScreenSaver. Require confirmation before suspend or session prompts. | logind authorizes suspend. KDE handles logout, reboot and shutdown prompts. No inhibitor override. |
| T29 | Run `pw-dump --monitor --no-colors` while Privacy is visible. Label running sources using reported class, role and device API. Offer Spectacle and an interactive [screenshot portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Screenshot.html) request. | Source activity cannot prove who is recording. Missing metadata or visibility remains unknown. The portal owns authorization and the returned file. Casandra discards the URI. |
| T30 | Sample CPU and cores, RAM, swap, root storage, disk and network rates, and up to five resident-memory leaders. Wait for two readings for rates. Sample every 1–10 seconds only while visible. Opt in separately to CPU temperature and GPU counters. | Read GPU busy and VRAM counters only where the kernel exposes them and runtime power reads active. No NVML, CUDA probes, fan changes or GPU wake commands. NVIDIA may show unavailable. Verify actual power behavior on target. |

### Inbox and launcher

**T31** uses Plasma's optional [notification watcher](https://github.com/KDE/plasma-workspace/blob/v6.6.5/libnotificationmanager/watchednotificationsmodel.cpp). The native server keeps its name and popups. With saved history consent and confirmed unlock, accept new events only from the current server owner. The inbox skips transient and certain rich events, groups by application and supports text search, replacement, expiry, local clear and advertised actions. No replies, historical import or persistent text. Retain at most 100 entries, normally for up to 30 minutes, subject to earlier expiry or closure. Lock, owner reset and disable clear memory. Without a watcher use Plasma directly. Do Not Disturb delegates to the advertised Plasma shortcut. Inhibition status can have other causes. Quiet hours stay with Plasma.

**T32** indexes visible GIO desktop entries on a worker and ranks up to 24 apps per query. Up to 50 favorites persist. The last 12 launches through that catalog stay in memory. Desktop actions come from the selected entry. GIO handles quoting. The search string never becomes a shell command. Workspace names and Casandra actions use existing adapters. Native handoffs include KRunner, Klipper, Overview, emoji and System Settings. Files, calculator, bookmarks and other plugin results depend on installed KRunner providers. Casandra does not read clipboard contents or install plugins.

### Current test evidence

On Debian 13 with Qt 6.8.2, formatting and Clippy passed with warnings denied. All 25 Rust tests passed. The two Release builds above each passed all five CTest suites (preview, weather, palette, grouping and services). The reduced build omitted tray, window protocol and Pulse support. The offscreen test opened the four new pages at 360 × 360, switched among the six control providers, exercised the launch query and disabled the services. The 100 dashboard cycles took 10,601 ms full and 10,018 ms reduced. These are whole-run software timings.

| Exercise | Observed result |
|---|---|
| 200 generated covers and rapid selections | Correct final accent, superseded state cleared, oversized bytes and non-allowlisted host rejected. |
| 1,000 inbox records | Retained 100, bounded body length, replacement expired and local clear stopped the timer. |
| 100 fuzzy queries over 5,000 entries | 568 ms full and 289 ms reduced in single runs. A separate temporary desktop entry launched a test program with spaces in its path and preserved a literal quoted argument. |
| Private D-Bus fixtures in an isolated guest | Watcher registration, delivery, invoking an action, clearing on lock, accepted and denied brightness, 30 connected/disconnected paired devices, 100 cached access points, absent battery and portal cancellation passed. |
| PulseAudio server in the guest | Two virtual sinks and 32 sine streams. Mute and routing readback passed. 100 stream mute changes including waits took 21,274 ms under software emulation. The monitor produced 48 values. Disabling cleared them and no further frames arrived over 250 ms. |

One idle observation used the full Release executable with a clean XDG profile, drawer closed, default settings, Qt offscreen software rendering, both D-Bus addresses disabled and no audio server. After a 120 s warm-up the preview process had 56,280 KiB PSS. After another 60 s it had 46,260 KiB PSS. The process consumed 0.02 CPU seconds over that interval, about 0.033% of one logical CPU. Sources were `/proc/PID/smaps_rollup` and user plus system ticks in `/proc/PID/stat`. PSS includes proportional shared mappings and can vary with other processes. This single process observation excludes compositor and service costs and cannot establish incremental idle overhead on Plasma.

The private tests are excluded from ordinary CTest. Run only in a disposable guest with no real session or hardware connected. Use an empty private bus for both addresses. The audio test changes mute and routing. Use a private PulseAudio daemon with a null sink, then add a second null sink and 32 module-sine streams for the stress case. Set `PULSE_SERVER` to that guest's private socket.

~~~bash
dbus-run-session -- sh -ec '
  export DBUS_SYSTEM_BUS_ADDRESS="$DBUS_SESSION_BUS_ADDRESS"
  CASANDRA_PRIVATE_BUS_TEST=1 build/services-test privateBus
'
PULSE_SERVER="${PULSE_SERVER:?private guest socket required}" \
  CASANDRA_PRIVATE_AUDIO_TEST=1 CASANDRA_AUDIO_STRESS=1 build/services-test privateAudio
~~~

### Remaining target checks

Use the [task matrix](../TASKS.md#phase-4--daily-desktop-services) and [verification protocol](VERIFICATION.md) before sign-off. Preserve the T19–T21 checks above.

- **T22–T24** exercise real players and image hosts, permission revocation, playback changes and five-minute capture/hidden runs with PipeWire, WirePlumber, device hotplug, mic state, denied actions and session lock.
- **T25–T29** check reconnects, rejected secrets, pairing and device removal, display hotplug and OSD ownership, profile changes, native prompt cancellation, suspend/resume and portal denial and revocation. Verify indicators against actual sources.
- **T30** compare visible and hidden samples on AC and battery, at idle and under compile load. Check passive GPU power state. Do not probe a sleeping GPU.
- **T31–T32** verify the actual Plasma watcher or native-only mode, DND, expiry, action behavior, KRunner plugins, Klipper and keyboard focus. Measure interaction and frame latency with real catalogs. Verify both existing customizations remain intact.
