# Casandra

A Rust-first companion for KDE Plasma 6 on Wayland. The **Phase 7 developer preview** adds signed local packages, rollback and performance measurements. The bar, dashboard, workspaces and local media work without a login. Plasma and KWin stay in charge.

[Phase 7 installation and measurements](docs/PHASE7.md) · [Phase 6 setup and tests](docs/PHASE6.md) · [Phase 5 setup and tests](docs/PHASE5.md) · [Phase 4 tests and limits](docs/PHASE4.md) · [Phase 3 tests and limits](docs/PHASE3.md) · [Phase 2 tests and limitations](docs/PHASE2.md) · [Phase 1 record](docs/PHASE1.md) · [Next steps](CONTEXT.md)

## Build for local preview

Use a normal user account. Keep both customizations, the native tray and existing panels installed. Check the [target session](docs/PREFLIGHT.md) before trying panel mode. The local tests used Debian 13 and isolated KWin. Validation on Kubuntu 26.04.1 with Plasma 6.6.7 is pending.

Use Rust 1.94.1 with Cargo (pinned in rust-toolchain.toml), C and C++17 compilers, CMake 3.22+, Ninja, Qt 6.8+, LayerShellQt, KF6 GlobalAccel, GIO and optionally the Plasma window protocol, libpulse and dbusmenu-lxqt. Review package resolution on Kubuntu first. This simulation makes no changes.

~~~bash
apt install --simulate build-essential cmake ninja-build pkg-config \
  qt6-base-dev qt6-declarative-dev qt6-wayland libkf6globalaccel-dev \
  libglib2.0-dev libpulse-dev pipewire-bin libwayland-dev libwayland-bin plasma-wayland-protocols \
  liblayershellqtinterface-dev layer-shell-qt libdbusmenu-lxqt0-dev \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qtquick-layouts qml6-module-qtqml-workerscript
~~~

The mixer and visualizer use the Pulse protocol on the existing PipeWire session with WirePlumber and pipewire-pulse. The optional client needs `libpulse-mainloop-glib` at build time and Qt's GLib event dispatcher. To leave it out use `-DCASANDRA_AUDIO=OFF`. Plasma audio settings remain available. The privacy page uses `pw-dump` from pipewire-bin when installed. Keep the current audio server.

To omit the window protocol and keep pinning and launching, add `-DCASANDRA_WINDOWS=OFF`. If the optional menu library is unavailable, omit it and add `-DCASANDRA_TRAY=OFF` to the CMake configuration. Debian 13 names its optional development package `libdbusmenu-lxqt-dev`. With dependencies installed, run from the repository root. The first build needs a populated Cargo cache or network access for the locked crates.

~~~bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASANDRA_TESTS=ON
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
scripts/preview --dry-run
scripts/preview
~~~

## Try Phase 6

Search Settings for **desktop widgets**. Choose a template, review its access, install and place it. Resize on the grid or with the keyboard. Save a layout and switch from Today. Preview mode keeps the board inside Settings. Only panel mode can show widgets on the desktop after opt-in.

Search Settings for **launcher providers**, enable Calculate and Save. Open Launch and enter `=7*(5-2)`. Press Enter to copy 21. See [the provider table and privacy limits](docs/PHASE6.md#t45--launcher-providers) for the other six options.

## Try the bar

- Click the settings button or press **Ctrl+,** in the preview. Use **Ctrl+F** to search, **Tab** and **Space** to select controls, **Ctrl+Z** to discard unsaved changes outside search, **Ctrl+S** to save, and **Esc** to close settings. Closing settings discards unsaved changes.
- Choose Cream, Ink or Sage, set the thickness, switch edges or move widgets between sections. Use the arrow buttons to reorder. The settings button remains available when space runs out. Tray overflow is accessible in settings.
- Save and the launcher favorite star write the profile under `$XDG_CONFIG_HOME/casandra/config.toml` (default `~/.config/casandra/config.toml`). A previous profile becomes `config.bak` with weather and optional service grants excluded. Changes during panel preview affect the live reservation until canceled. No autostart or native panel migration.
- For a separate panel, first save an **unused** edge in preview and close the preview. In a disposable Wayland session run `scripts/preview panel`. Edge conflicts are not detected automatically. Keep a terminal available. Avoid daily panel deployment until the physical checks pass.

## Try the dashboard, weather and media

Click the clock or date. **Ctrl+Tab** and **Ctrl+Shift+Tab** cycle tabs. Use **Tab** to reach the calendar, arrows to move by day or week and **Page Up/Down** to change months. Choose **Today** to resume following the date. **Esc** dismisses the drawer. In Settings, search **dashboard** to change the edge, size, first tab and card order or hide cards. With the dashboard off, the clock and date open Settings.

- **Weather starts off.** Search **weather**, enter decimal latitude and longitude, choose **Use location**, then **Save**. The optional label stays local. Casandra stores the coordinates in the profile and sends them to [Open-Meteo](https://open-meteo.com/) over HTTPS when the Today tab and weather card are enabled and on display. No device location lookup. Results stay in memory for 15 minutes before refresh. Failed refreshes show the age of the last reading. **Disable and clear** cancels immediately. Save to forget the location across restarts.
- **Media** uses local MPRIS players without a Casandra login. **Auto** follows an available playing source unless you have a saved preference. Click a source to choose it for this session. To save a preference, enter its full tooltip ID in **Media settings**, click **Prefer** and save. Use **Auto** in Settings to clear it. Available controls depend on the player. Volume applies to the player only.
- **Shortcuts** offers `dashboard.toggle` and `media.toggle`, both unbound by default. Try `scripts/preview action media.toggle` from another terminal. The command IDs `media.play_pause`, `media.previous` and `media.next` also work with the drawer closed. A `queued` reply confirms dispatch for asynchronous processing. Check playback in the player. Casandra leaves KDE media keys alone.

## Daily desktop services

Click the clock, then choose a tab. Search **services** in Settings to turn each provider on or off. Remote artwork, local lyrics, output capture, notification history, temperature and GPU counters start off and require Save. Disabling a permission stops its use during preview. Save to keep the change.

- **Media** shows available local covers. For lyrics you have permission to use, place a UTF-8 file named `Artist - Title.txt` under `$XDG_DATA_HOME/casandra/lyrics/` (usually `~/.local/share/casandra/lyrics/`). Match the player's artist and title exactly. The optional visualizer captures the entire default output, including other applications. Pause playback or leave Media to stop it.
- **Controls** has Audio, Network, Bluetooth, Display, Power and Privacy. Use Plasma settings for new networks, credentials, pairing and display layout. Some controls can disconnect devices or suspend the session. Select a confirmation a second time within four seconds to proceed. Privacy shows only sources visible to PipeWire. An empty list gives no assurance that capture is inactive.
- **Performance** samples while open. Wait for a second reading for rates. Unsupported or suspended GPUs can show unavailable.
- **Inbox** uses Plasma for notifications and Do Not Disturb. Optional local history includes private text and starts with new events. Locking clears it. Clearing local history leaves Plasma's own history intact.
- **Launch** searches by name, category or workspace. Use arrows and Enter, star an app to save it, or type `>` for Casandra commands. Finish editing settings before starring apps. KRunner remains available for its existing plugins.
- Optional actions `controls.toggle`, `notifications.toggle` and `launcher.toggle` start unbound. Try `scripts/preview action launcher.toggle` while preview is running. See [provider limits and verification](docs/PHASE4.md#daily-services--t22t32).

## Accounts and productivity

Open **Settings → Accounts & Integrations**, or choose Study, Projects or Accounts on Today. Each hub page has its own Disable switch. Optional shortcuts are `accounts.open`, `communications.open`, `projects.open` and `study.open`. Try `scripts/preview action study.open` with the preview running.

- **Accounts** supports GitHub device login and Spotify, Calendar and Gmail browser consent. Bring a registered client and unlock KWallet 6. Use **Test / sync** for a stored grant. WhatsApp, Telegram and Discord stay in their official clients. [Registration, permissions and removal](docs/PHASE5.md) explain each option.
- **Communications** groups local notification events and offers confirmed actions for paired KDE Connect devices.
- **Developer** reads Git status for selected trusted working trees with `/usr/bin/git`. Choose an installed editor or Konsole. Codeforces lookup is public and on demand.
- **Study** saves notes, tasks, deadlines and timers locally. Save notes before leaving the page. The private tools file contains plain text. Keep credentials out of it.

## Try Phase 3

Search settings with **Ctrl+F**. Changes preview immediately. **Save** stores Casandra preferences. Launching SKWD and stepping its playlist are real actions that Undo cannot reverse.

- **Wallpaper** detects SKWD-Wall Custom in your home directory or the system package. Choose **Open picker** or use your existing launcher. A second invocation may toggle the running picker. The mixer and library profile controls use the custom executable. With beta.29 Helm, **Toggle settings** targets the running picker and **Previous** and **Next** step the active playlist on all outputs. Check the [shortcut matrix](docs/PHASE3.md) before applying anything.
- **Follow SKWD** subscribes to applied colors. It works independently of the launcher preference. Select a fixed palette to disconnect. **Refresh colors** reconnects and queries the daemon. The last valid colors stay in use during a failed refresh. No changes to Plasma colors.
- **Appearance** offers Cream, Ink, Sage, OLED and Contrast. **Customize** adjusts spacing, text, corners, icon size, tint, outlines and panel opacity. Choose an accent scope and enter a hex color. Low-contrast overrides are skipped. Copy a fixed style with **Export style**, or paste JSON and preview it with **Import style**. The preset excludes shortcuts, app identities and wallpaper history. In **Dock**, enter an installed icon name under a pinned app to override just that icon.
- **Motion** offers Efficient, Balanced and Full. Try the animated sample, adjust duration and intensity, or disable effects individually. **Reduce motion** is persistent after saving. `motion.toggle` pauses or restores your preference for this session.

With Casandra running, use `scripts/preview action wallpaper.open`, `wallpaper.mixer`, `wallpaper.settings`, `wallpaper.previous`, `wallpaper.next`, `motion.open` or `motion.toggle` as the action ID. A queued command reports its outcome in Wallpaper. The new global shortcuts start unbound.

## Try Phase 2

If you saved a Phase 1 layout, both new widgets start disabled. Enable **Workspaces** and **Application dock** in Widgets, then save. Your original positions and disabled choices are preserved. The first save upgrades the profile to version 2 and backs up the original.

- **Workspaces** — Click a desktop to switch. Right-click an indicator for available native actions. Search settings for `workspaces` to select a style, open the Dynamic Desktops editor or see current owner keys. Use the owner's shortcut for removal. Casandra never calls the low-level create or delete methods.
- **Dock** — Click the plus button. Find an installed app, pin it and save. Use arrows to reorder. A click launches or focuses a single window, or minimizes it when active. Middle-click requests another launch. Right-click opens group and desktop actions. Use Hover or Intelligent to collapse dock icons while keeping a reveal control.
- **Windows** — Tracking is off by default. Enable it explicitly in settings. If KWin grants access, drag an eligible single-window icon to a desktop or use the window and output buttons. A denied protocol leaves pinned launchers available. Keep Plasma tasks and Overview accessible.
- **Shortcuts** — Search for `shortcuts`. Select a primary or alternate slot, press a combination, check conflicts and use **Confirm and save**. Copy or paste the JSON field for export and import. Preview validates and stores preferences. Only a panel registers saved keys. All start unbound. Reset clears an action. The shell removes its own unchanged registrations on graceful exit. After a crash verify the Casandra entry in KDE Shortcuts.

The build directory alone may lack KWin window permissions. For an optional user-local test in a disposable KDE session, configure with `-DCMAKE_INSTALL_PREFIX="$HOME/.local"` **before** building, then run `cmake --install build`. This installs the dedicated executable and its desktop entry. The window-enabled entry requests only the Plasma window-management interface. KWin decides access. Never change permissions for an interpreter. Stop Casandra and remove only the two installed files recorded in `build/install_manifest.txt` to undo that test.

## Local packages

Use the [signed installation guide](docs/PHASE7.md#t48--signed-local-packages) for a dry run, versioned install, opt-in autostart, rollback and removal. Use a separate checkout or disposable home for tests. No stable binary is being distributed.

## Control and recovery

From a second terminal run `scripts/preview status`, `scripts/preview settings` or `scripts/preview disable`. The last command stops the running instance and releases its surface. `scripts/preview actions` lists supported IDs. `scripts/preview action settings.open` dispatches one. Other Phase 2 IDs are `workspaces.open` and `dock.toggle`. `scripts/preview diagnose` reports build and session capabilities.

If the GUI fails to respond, interrupt its original foreground command with **Ctrl+C**. Start `scripts/preview safe-mode` for a window with defaults, tray disabled and saving blocked. To roll back, stop Casandra, preserve the damaged profile separately and restore a known-good backup if available. Removing just the Casandra profile reverts to defaults at next start. Leave all Plasma and owner files alone.

## Project map

| Start here | What it answers |
|---|---|
| [Current handoff](CONTEXT.md) | What is settled, what remains open and where to resume |
| [Work queue](TASKS.md) | Prerequisites, task order, acceptance tests and benchmark workloads |
| [Requirements](docs/REQUIREMENTS.md) | Scope, priorities and traceability to the brief |
| [Architecture](docs/ARCHITECTURE.md) · [Bridge decision](docs/adr/0001-bridge.md) | Ownership, contracts and why the Qt host was chosen |
| [Compatibility](docs/COMPATIBILITY.md) · [Preflight](docs/PREFLIGHT.md) | Evidence from source and checks that still need a Kubuntu session |
| [Reference analysis](docs/REFERENCES.md) · [Source manifest](docs/PROVENANCE.md) · [Notices](THIRD_PARTY_NOTICES.md) | Pinned revisions, implementation lessons and reuse limits |
| [Implementation plan](docs/IMPLEMENTATION_PLAN.md) · [Verification](docs/VERIFICATION.md) | Delivery gates, rollback, physical tests and performance targets |
| [Interaction design](docs/EXPERIENCE.md) · [Accounts](docs/ACCOUNTS.md) | Keyboard behavior, settings, visual language and provider consent |
