# Verification and performance contract

**Preliminary runs** are in the [T43–T46 record](PHASE6.md), [T33–T42 record](PHASE5.md), [T19–T32 record](PHASE4.md), [Phase 3 record](PHASE3.md), [Phase 2 record](PHASE2.md), [Phase 1 record](PHASE1.md) and [bridge ADR](adr/0001-bridge.md). The matched physical baseline is still required. The memory, CPU and refresh goals come from the brief. Other numeric thresholds below are proposed planning criteria for B5 calibration. Record changes and reasons before comparing candidates. A mock pass proves adapter behavior only.

## Common protocol

1. Record candidate SHA, build type, toolchain, package versions, session, active modules, AC/battery state, power profile, renderer, refresh, scale, displays, wallpaper mode, foreground workload and measurement tools. Keep full logs private. Report inaccessible counters explicitly.
2. Compare stock Plasma with both existing customizations, Plasma plus windowed preview, coexistence minimal, coexistence full normal and optional connectors individually. Test a hidden old panel only after reversible migration. Never count savings from killing Plasma. Keep outputs, wallpaper, apps, brightness and power conditions identical. Repeat with live wallpaper separately.
3. Use release builds. Alternate control and candidate order for at least five paired runs. Warm up 2 minutes, sample stable idle for at least 60 seconds per run, then perform the workload from [TASKS](../TASKS.md). Report each run, median and spread. For interaction and frame distributions collect at least 100 events and 1,000 active frames where feasible. Do not report tail percentiles from a handful of cold launches.
4. Count the GUI, Rust service, settings when active, helpers and affected Plasma and shared services. Report component PSS, change in the same user session, system memory delta and external apps separately. Record PSS from `smaps_rollup` or smem, process CPU deltas via pidstat or process counters, wakeups via available scheduling/power tools, Qt Quick profiling and frame/presentation telemetry. Measure profiler overhead independently.
5. Repeat on AC and battery, with IDE, browser and compilation, with an explicitly active ML workload, and with the optional GPU adapter disabled. Do not wake a suspended GPU to measure its sleep. Use passive runtime power state if available. Distinguish actual presentation timestamps, Qt submission times and estimates. Use no always-on profiler.
6. Compare against the approved same-host baseline. Investigate a repeatable regression greater than 10% outside run-to-run spread. Near zero, use absolute deltas and direct event counts. A noisy result is inconclusive. Record a profiler trace, change one variable and rerun. Reject changes that compromise ownership or correctness even when faster.

## Benchmark keys for every work item

| Key | Pass condition and measurement |
|---|---|
| I · Isolation, mandatory per row | Run with feature present, disabled, removed and replaced by a contract-compatible test adapter. Exercise absent dependency, denial, invalid payload, timeout, restart and cancellation. After teardown and a proposed 5 s grace period require zero feature-owned subscriptions, active timers, workers, requests and shortcut registrations. Shared consumers continue. Repeat 100 toggles with no resource growth trend. |
| R · Resources | Additional steady idle PSS goal ≤150 MiB minimal, ≤300 MiB full normal. Minimal includes bridge, core, panel, clock and basic desktop state. Full includes daily local modules, tray, dock, media discovery and configured notification fallback, heavy drawers closed. Disclose exact enabled list. Report optional accounts, TDLib, external apps and combined totals separately. Idle CPU goal <1% of **one logical CPU** over 60 s or longer. Compute 100 × CPU seconds divided by elapsed seconds across processes. Record peaks, wakeups/s, battery discharge and dGPU state. No unexpected GPU wakeups. |
| S · Startup | Measure process start to visible frame and first accepted local action separately. Record 5 fresh-session cold and 10 warm launches, no dropping system caches. Block account connectivity for a repeat. Local startup must not wait on network. Set absolute limits using B4 measurements and track regressions. |
| F · Motion and input | Frame budget is 1,000 / observed Hz in ms. At 60, 120, 144 and 165 Hz this is 16.67, 8.33, 6.94 and 6.06 ms. Report p50/p95/p99, missed refreshes, input-to-visible response and maximum stall. Aim for native pacing, proposed <1% missed active frames and p95 first feedback within two refresh periods. Calibrate with presentation data. Reduced motion must stop decorative animation. |
| E · Events | Timestamp receipt, model change and next display separately from external service time. Proposed p95 local processing ≤10 ms under the row workload. After a burst require convergence to authoritative state, bounded queues, zero lost accepted outcomes, no stale mutation and no idle polling. Time debounce and resync separately. |
| D · Data | Record bytes read, peak memory, retained bytes, cache sizes, descriptors and UI stalls. Use fixed fixtures and interrupted writes. Require no corrupt last-good state, no cap overrun and no blocking I/O on GUI thread. After warm caches, investigate retained PSS growth over 5 MiB between first and last 20-cycle windows or a monotonic slope. |
| N · Network | Count requests per account, provider and cache key. Simulate slow responses, 429, 401, disconnect, offline, stale data and cancellation. One in-flight request per identical key, no refresh before server retry deadline, zero traffic after disable, bounded retries and visible stale age. Test high request counts with local fixtures only. External handoffs must create no shell-owned tracking requests. |

Record a result as **task / SHA / environment / workload / baseline / measured runs / tail latency / resource delta / limits / evidence / outcome / remaining gaps**. Never fill empty fields with estimates. Include cold and warm results, exact commands and anonymized fixtures in the phase report.

## Real-session acceptance, all pending

- [ ] Native panel, Dolphin, KRunner plugins, settings, Konsole, desktop menus and Meta+L still work before preview, after a crash and after removal. No change to GPU mode, login manager, compositor, tiler or global desktop config.
- [ ] Dynamic Desktops remaps and defaults work by keyboard and, when verified, via delegated action. Test first, middle, last and sole deletion, capped creation, move/rename races, optional wrapping, disabled automation, minimum count 1–25 and delayed cleanup 1–60 s (default 3). No duplicate spare. Preserve manually created, renamed and login-existing desktops. Minimized windows count, sticky windows and panels do not. Test Overview, move/resize, Grid dragging, reconnect and suspend during cleanup.
- [ ] Test SKWD desktop, lock-only and both shortcuts on still image, video and supported scene, including missing cached preview and failed confirmation. Preserve Static, Follow last applied and Unmanaged semantics. Validate direct picker use, preview cancel, color studio, light/dark, fixed override, repeated events, malformed palette and daemon restart. No SDDM change.
- [ ] Test four edges, two bars on separate outputs, mixed scaling including 100% and 150%, hotplug, hover while dragging, fullscreen, tray attention and menus, auto-hide, reservation release, focus return, custom icons, reorder and keyboard-only configuration.
- [ ] Verify MPRIS with Spotify and a second player. Confirm optional visualizer and hidden metrics stop. Check actual network, Bluetooth, brightness, battery, mixer, media keys and power actions, denied prompts and confirmations.
- [ ] Verify native notification ownership, supported grouping and action callbacks, DND and redaction before unlock. Run the [account tests](ACCOUNTS.md) with separate consent. Record verified capabilities individually.
- [ ] Exercise offline login, expired credentials, failure loops, corrupt profile, session restart, suspend, device docking, broken renderer, uninstall and restore with unrelated edits. Compare owner state before and after.
- [ ] Record paired measurements and 8-hour soak with repeated drawers, palettes, provider failures and output changes. Document unresolved limitations before any release.

## End-only CI

The [final workflow](../.github/workflows/final.yml) is available under Actions → Casandra final verification → Run workflow on main. A deliberate update to `.github/verification-request` on main also launches it. Ordinary code or documentation edits alone do not. Verify the commit SHA before relying on the result. No live credentials, real user profiles or release publishing in CI.

The desktop jobs build in Debian 13 containers. Test processes run without root or network access. The disposable compositor has no scheduling capability. The two UI jobs archive JUnit results and synthetic screenshots for seven days. Keep these artifacts distinct from pixel comparisons on a physical display.

| Job | Scope |
|---|---|
| Rust | Pinned toolchain, `cargo fmt --all -- --check`, Clippy with warnings denied, locked workspace tests, minimal and full feature builds, config migration and bounded input tests |
| Native and UI | Compatible Qt builds, CTest, bridge sanitizers where supported, qmllint, Qt Quick Test, deterministic visual fixtures and accessibility checks |
| Integration | Private bus and recorded adapters, contract/reconnect/load tests, isolated nested KWin when available. Explicitly mark unsupported display tests pending. |
| Supply chain | Declared crate licenses, lockfile origins, Cargo audit and deny, source secret scan and build-script inventory. Unsafe code review remains manual |
| Packaging | Compare two signed packages from the same binary, clean install/update/rollback/remove in disposable profiles, checksum verification and documentation link checks |
| Performance | Log catalog, grouping, startup and UI workloads. Match tolerances on the target. Hosted timings do not certify the physical GPU, power or desktop. |

Record run URL, candidate SHA and actual conclusions. No release while mandatory checks fail. A skipped job is not a pass.
