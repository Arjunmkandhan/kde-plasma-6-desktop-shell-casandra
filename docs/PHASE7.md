# Phase 7 · Profiling and local installation

18 December 2026 · Developer candidate. Keep Plasma running. No system package, public binary, official signing key or license grant is included. The owner still needs to choose a distribution license. This is a local build and verification path.

## T47 · What was measured

The existing catalog test makes 100 fuzzy searches across 5,000 entries. Even after finding the top 24 results, the previous ranking loop inserted every match into an ordered container and usually removed one immediately. The revised scan visits IDs in reverse, keeps the existing tie order, and discards scores at or beyond the cutoff without allocating a new entry. It holds references only during a synchronous read. A regression test checks all 24 positions, favorites, recents and an empty query.

Debian 13 amd64, Qt 6.8.2, Rust 1.94.1, Release. Five alternating pairs of `build/services-test catalog` against the Phase 6 baseline at 1ed679a. Times in ms for the batch.

| Version | Pair 1 | Pair 2 | Pair 3 | Pair 4 | Pair 5 | Median |
|---|---:|---:|---:|---:|---:|---:|
| Phase 6 | 263 | 252 | 235 | 221 | 217 | 235 |
| Bounded scan | 206 | 219 | 220 | 208 | 191 | 208 |

The median fell 11.5% in this workload. The ranges overlap. This measures ranking only. It excludes app discovery, rendering and process startup.

One sequential idle sample per configuration used the software offscreen preview in disposable homes with buses and audio unavailable, 120 seconds of warm-up and 60 seconds of sampling. Other build work on the machine can affect shared page attribution.

| Configuration | Median shell PSS | Peak shell PSS | CPU, one logical core |
|---|---:|---:|---:|
| Reduced build, date, dock and tray disabled | 55,803 KiB | 55,803 KiB | 0.000% |
| Full build, default profile | 58,636 KiB | 58,636 KiB | 0.050% |

Zero means no accumulated scheduler tick in the interval. These are process samples, with no Plasma session for comparison. They cannot certify the 150/300 MiB and 1% incremental goals, real GPU behavior, KWin presentation or battery cost.

### Widget regression

In a local QEMU guest with the max CPU model, virtual KWin 6.3.6 and software painting, a desktop widget surface at x=53 crashed the compositor. The board now pads its transparent surface to a 16-pixel boundary and applies the corresponding offset to the content. Both x=53 and x=160 passed in that guest after the change. The hosted test checks the padded margin, input region and compositor survival at x=53. Fractional scaling still needs physical verification.

### Repeat on the target

Use [the matched protocol](VERIFICATION.md). Run `benchmarks/session native` without Casandra, then `benchmarks/session minimal --pid PID` or `benchmarks/session full --pid PID` using the actual shell PID and the matching saved profile. The labels do not configure the machine. Repeat in alternating order five times per workload on AC and battery. The sampler emits JSON lines without window titles, paths or process names. It groups PSS and CPU, reports system memory availability, unreadable processes and churn. CPU deltas count processes present at both endpoints. Check short-lived children separately. Compare controls including the sampler itself. Use `tests/isolated tests/startup` for response latency only.

`benchmarks/session soak --pid PID` samples at least eight hours. Only in the disposable test compositor, add `--exercise` to alternate dashboard, launcher, media, controls and notifications. Use a separate observer for frame timings, hotplug, provider failures, palette changes and suspend. No matched laptop runs or eight-hour result have been recorded.

## T48 · Signed local packages

Use Python 3.11+, OpenSSL 3, binutils, the locked Cargo cache and the [build dependencies](../README.md#build-for-local-preview). Run from this checkout as your ordinary user. Keep a private Ed25519 key outside the repository. For local testing only, create one once in a new private directory and retain the public key separately.

~~~bash
umask 077
keys=$(mktemp -d "$HOME/casandra-keys.XXXXXXXX")
openssl genpkey -algorithm Ed25519 -out "$keys/local.key"
openssl pkey -in "$keys/local.key" -pubout -out "$keys/local.pub"
sha256sum "$keys/local.pub"
scripts/package build build-local-package --version 0.1.0 --key "$keys/local.key"
scripts/manage install build-local-package --trust "$keys/local.pub" --dry-run
~~~

Verify the public key fingerprint independently. The signature protects the manifest, including hashes for the binary, desktop template, notices, changelog, dependency inventory and Cargo.lock. Signing a build yourself records your trust in that build. Never sign unknown binaries. Check the dry run before intentionally installing.

~~~bash
scripts/manage install build-local-package --trust "$keys/local.pub"
scripts/manage verify
"$HOME/.local/bin/casandra" preview
~~~

The version store is `~/.local/opt/casandra`. A stable executable link and XDG application entry launch preview. The desktop entry carries the compiled window request if available. Existing unmanaged paths and edited entries block changes. No shared packages or KDE files are rewritten. A version switch uses a staged copy, verifies the profile without saving, and atomically replaces the current link. Ordinary errors revert managed targets. A power loss during a multi-file update can require inspecting the installation record before repair.

- **Upgrade** by stopping Casandra, using a fresh output directory and version suffix, signing with the same key and repeating install. Use `--channel experimental` when packaging an experimental build. There is no automatic download. Older installed versions stay available until removal.
- **Autostart** is off. Only after an isolated panel test on a free edge, explicitly choose `scripts/manage autostart on`. It installs one KDE-only XDG entry for panel mode. Use `scripts/manage autostart off` to remove it. There is no restart loop.
- **Recovery** uses `scripts/manage restore-panel` to remove managed autostart and request graceful shutdown over the user bus. If no reply arrives, check the original process and stop it before changing versions. Plasma stays in control of its own layout. Try `~/.local/bin/casandra safe-mode` for a read-only window.
- **Rollback** with `scripts/manage rollback` after stopping the running instance. It checks compatibility and switches to the prior verified version. Installation never migrates a profile on disk. Saving from the app writes schema 2 and creates a redacted backup of the previous profile.
- **Profile recovery** is separate. Review `config.toml` and `config.bak` in the Casandra XDG config directory, preserve a private copy of the damaged file and run `scripts/manage restore --replace-sha256 HASH` with the reviewed current file's SHA-256. This overwrites only that file with a validated redacted backup. Regrant optional access deliberately.
- **Uninstall** after stopping with `scripts/manage uninstall`. The manager checks its recorded files and removes only owned package files and entries. Profiles, keys, account data, credentials, wallpapers, Dynamic Desktops, SKWD-Wall Custom and unrelated edits remain. Disconnect accounts separately.

`tests/package` packages the same binary twice with a temporary signing key, compares bytes, rejects a wrong key and tampering, and runs ten disposable lifecycle cycles. These include legacy profile acceptance, rejected future schema, guarded restoration, switching between full and reduced builds, rollback, autostart and removal. These fixtures do not prove independent compiler reproducibility or a future production upgrade.

## Gate boundaries

| Capability | Disposition |
|---|---|
| Rust, host, widgets, appearance, search and packaging | Local release tests, full and reduced variants. Signed developer package only. |
| Media, permissions, sessions, history and audio | Private bus fixtures, actual VLC and Pulse null sinks. Real device and policy checks stay open. |
| Desktop, windows, tray, shortcuts and wallpaper | Disposable KWin tests where available. Existing owner integrations remain delegated. No host changes. |
| Accounts, phone and communications | Offline adapters and error paths. No live OAuth tokens, phone pairing or account writes in verification. |
| GPU, battery, accessibility, mixed outputs, lock, real wallpaper and physical latency | Require the target checklist. No certification from software rendering. |
| Public distribution, optional deb, store and unverified provider capabilities | Deferred. No publishing or system installation. |

## Final CI results

[GitHub Actions run 50219110892](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892) completed successfully on 18 December 2026 at commit [`a22a6fdd5da5111ec2eb0736f6cc87d48fd9d719`](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/a22a6fdd5da5111ec2eb0736f6cc87d48fd9d719). All five jobs passed. None were skipped.

| Job | Verified workload |
|---|---|
| [Rust](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892/job/154882056105) | Format, Clippy with warnings denied, 34 release tests passed with zero ignored, locked builds with no default features and with all features |
| [Supply chain](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892/job/154882056126) | Cargo audit and deny passed for advisories, bans, licenses and sources |
| [Reduced desktop](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892/job/154882055779) | Tray, window management and Pulse support compiled out. All eight CTest suites, QML lint, keyboard confirmation and label tests passed |
| [Full desktop](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892/job/154882056223) | All eight CTest suites and Qt Quick checks with optional modules built in. Bridge probes under AddressSanitizer and UndefinedBehaviorSanitizer with leak detection off. Private D-Bus and nine isolated KWin test invocations |
| [Packaging](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50219110892/job/154882056250) | Gitleaks found no leaks in the source snapshot. Checked links, 39 QML resources, 21 Rust dependencies and seven build scripts. All ten signed package lifecycle cycles passed |

Both desktop jobs exercised preview, weather, palette, grouping, services, hub, studio and right-to-left studio. They uploaded JUnit reports and synthetic screenshots for seven days. The studio workload included 30 tiles, 20 scale factors, 100 focus moves and 100 superseded queries.

The full job exercised all panel edges, the widget margin regression, 20 forced exits, 100 tray menu cycles, Dynamic Desktops 0.5.0 delegation, shortcut registration, pinned launch, window controls and 50 virtual output moves. The 11 status responses took 68–76 ms on this runner. This measures IPC readiness. It does not measure time to first visible frame.

Private service checks included account storage fixtures, player lifecycle, VLC playback control, and 32 synthetic Pulse streams with 100 mute updates. Headless VLC logged an unavailable global hotkeys interface. Its MPRIS test passed. Physical media keys remain unverified. The build emitted upstream Plasma protocol version warnings, and the artifact action logged Node deprecation warnings.

[First run](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50217130137) exposed QML layout sizing issues. The [second run](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50217816328) exposed a container scheduling capability conflict and a packaging pipeline that could close early. We corrected layout sizing, removed the KWin capability only inside the test image and consumed the full inventory. [Run 50218488627](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/actions/runs/50218488627) passed before the additional widget alignment fix. The final run above covers that fix.

The [real-session checks](VERIFICATION.md#real-session-acceptance-all-pending) remain open. The CI desktop used Debian 13, virtual outputs and disposable profiles. No personal account, installed shell customization or production signing key participated.
