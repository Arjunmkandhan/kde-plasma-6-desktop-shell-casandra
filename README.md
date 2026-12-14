# Casandra

A Rust-first companion for KDE Plasma 6 on Wayland. The **Phase 1 developer preview** runs a configurable clock, date, settings button and optional system tray in an ordinary window or on one screen edge. Plasma and KWin stay in charge. The dock, desktop controls, SKWD color integration and accounts are future work.

[Phase 1 test record and remaining checks](docs/PHASE1.md) · [Next steps](CONTEXT.md)

## Build for local preview

Use a normal user account. Keep both customizations, the native tray and existing panels installed. Check the [target session](docs/PREFLIGHT.md) before trying panel mode. The local tests used Debian 13 and isolated KWin. Validation on Kubuntu 26.04.1 with Plasma 6.6.7 is pending.

Use Rust 1.94.1 with Cargo (pinned in rust-toolchain.toml), a C++17 compiler, CMake 3.22+, Ninja, Qt 6, LayerShellQt and optionally dbusmenu-lxqt. Review package resolution on Kubuntu first. This simulation makes no changes.

~~~bash
apt install --simulate build-essential cmake ninja-build pkg-config \
  qt6-base-dev qt6-declarative-dev qt6-wayland \
  liblayershellqtinterface-dev layer-shell-qt libdbusmenu-lxqt0-dev \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qtquick-layouts qml6-module-qtqml-workerscript
~~~

If the optional menu library is unavailable, omit it and add `-DCASANDRA_TRAY=OFF` to the CMake configuration. Debian 13 names its optional development package `libdbusmenu-lxqt-dev`. With dependencies installed, run from the repository root. The first build needs a populated Cargo cache or network access for the locked crates.

~~~bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASANDRA_TESTS=ON
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
scripts/preview --dry-run
scripts/preview
~~~

## Try the bar

- Click the settings button or press **Ctrl+,** in the preview. Use **Ctrl+F** to search, **Tab** and **Space** to select controls, **Ctrl+Z** to discard unsaved changes outside search, **Ctrl+S** to save, and **Esc** to close settings. Closing settings discards unsaved changes.
- Choose Cream, Ink or Sage, set the thickness, switch edges or move widgets between sections. Use the arrow buttons to reorder. The settings button remains available when space runs out. Tray overflow is accessible in settings.
- Only Save writes the profile under `$XDG_CONFIG_HOME/casandra/config.toml` (default `~/.config/casandra/config.toml`). A previous profile becomes `config.bak`. Changes during panel preview affect the live reservation until canceled. No autostart, installer or KDE settings changes.
- For a separate panel, first save an **unused** edge in preview and close the preview. In a disposable Wayland session run `scripts/preview panel`. Edge conflicts are not detected automatically. Keep a terminal available. Avoid daily panel deployment until the physical checks pass.

## Control and recovery

From a second terminal run `scripts/preview status`, `scripts/preview settings` or `scripts/preview disable`. The last command stops the running instance and releases its surface. `scripts/preview actions` lists supported IDs. `scripts/preview action settings.open` dispatches one. `scripts/preview diagnose` reports build and session capabilities.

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
