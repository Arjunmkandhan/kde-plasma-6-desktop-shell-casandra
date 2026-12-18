# Casandra

Casandra adds a customizable bar, dashboard and app launcher to **KDE Plasma 6 on Wayland**. Try it in a window, then decide whether to use it as a panel. Keep your Plasma panel, KRunner, Dynamic Desktops and SKWD-Wall Custom. You can use the core features without an account.

**Developer preview for Linux.** You download the source and build it on your computer. There is no official ready-to-install package yet. Starting the preview does not turn on automatic startup.

[Install](#install-the-tools) · [Try it](#build-for-local-preview) · [Keep it](#install-for-your-user) · [Update](#update-from-github) · [Undo or remove](#undo-an-update-or-uninstall) · [Help](docs/INSTALL.md#troubleshooting)

## What you get

| Feature | What you can do |
|---|---|
| Bar and dock | Change the screen edge, size, colors and motion. Reorder widgets, pin apps and switch desktops. Window controls depend on KDE permissions. |
| Dashboard | Click the clock for a calendar, optional weather, player controls, notifications and performance readings. |
| Quick controls | Manage audio and reach network, Bluetooth, display, privacy and power controls. Available actions depend on your hardware and KDE services. |
| Launcher | Find apps and run commands. Turn on extras such as calculation, bookmarks and file search individually. |
| Desktop widgets | Choose widgets, review their access and save layouts. The preview shows them inside Settings. Panel mode can place them on the desktop. |
| Study and projects | Keep local notes, tasks, deadlines and timers. Check selected Git projects and open your editor. |
| Optional connections | Connect GitHub, Spotify, Google Calendar or Gmail with [additional setup](docs/PHASE5.md). WhatsApp, Telegram and Discord open in their own apps. |

## Install the tools

Open **Konsole** in your Plasma session. Check the desktop and session type.

```bash
plasmashell --version
echo "$XDG_SESSION_TYPE"
```

Look for **6.x** and **wayland**. You also need Qt 6.8 or newer. Choose **one** package list, then follow the Rust setup on the same page.

- [Kubuntu 26.04 LTS](docs/INSTALL.md#kubuntu-2604-lts)
- [Debian 13 with KDE Plasma](docs/INSTALL.md#debian-13)
- [Fedora KDE Plasma Desktop 44](docs/INSTALL.md#fedora-kde-44)
- [Arch Linux with KDE Plasma](docs/INSTALL.md#arch-linux)
- [Other versions and operating systems](docs/INSTALL.md#other-systems)

Automated desktop tests run on Debian 13 with virtual displays. Other package lists are installation guidance. Physical desktop testing is still in progress. **Keep your existing panel available.**

## Download

Use Git so you can get updates in the same folder. Run each block in order. If a command fails, stop and check [troubleshooting](docs/INSTALL.md#troubleshooting).

```bash
git clone --branch main --single-branch https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra.git "$HOME/casandra"
cd "$HOME/casandra"
```

Already have the folder? [Update your existing copy](#update-from-github). If you downloaded a ZIP, use the Git command above in a new folder for future updates.

## Build for local preview

Run as your usual user. The first build downloads dependencies and may take several minutes. The following commands also work after an update.

```bash
cd "$HOME/casandra"
cargo fetch --locked
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
scripts/preview check-config
scripts/preview
```

Look for `Profile accepted`, then a window containing the bar. Nothing needs to be installed to keep using this mode. Launch it again with `"$HOME/casandra/scripts/preview"`.

### First things to try

1. Click the **clock** to open the dashboard. Try **Launch** to find an app, or play music in a compatible player and open **Media**.
2. Press **Ctrl+,** to open Settings and **Ctrl+F** to search. Change **Appearance**, then **Ctrl+S** to save. **Esc** closes Settings and discards unsaved edits.
3. Search for **launcher providers**, turn on **Calculate** and save. In **Launch**, type `=7*(5-2)` and press **Enter** to copy `21`.

Close the window to stop. From another terminal you can also run `"$HOME/casandra/scripts/preview" disable`. [Explore more features and shortcuts](docs/USAGE.md).

## Install for your user

Want an app menu entry and the option to roll back updates? Close the preview, then [install your local build](docs/INSTALL.md#install-for-your-user). This adds **Casandra Preview** to the application menu. Keep the source folder for updates and removal.

For a panel on a free screen edge, follow the [panel and startup instructions](docs/USAGE.md#try-panel-mode). Starting at login is optional.

## Update from GitHub

Updates are manual. Close Casandra and [back up your settings](docs/INSTALL.md#before-updating). Check what changed first.

```bash
cd "$HOME/casandra"
git status --short --branch
git fetch origin main
git log --oneline HEAD..origin/main
```

Expect `main` with no edited files or local commits. If the log is empty, there are no new commits to pull. Otherwise, review the changes, then run the following.

```bash
git pull --ff-only origin main
```

1. Reopen the updated README. Check for new [dependencies](docs/INSTALL.md) and repeat [Build for local preview](#build-for-local-preview). Try the new window, then close it.
2. **Running from the folder?** You're done. **Using the app menu?** [Install the updated build](docs/INSTALL.md#package-and-activate). Pulling and compiling alone leave the installed copy unchanged.

If Git reports conflicting changes, [keep your local work](docs/INSTALL.md#troubleshooting). Avoid forcing an update.

## Undo an update or uninstall

For a managed installation, run the command for your goal from `~/casandra`. Close Casandra before rollback or removal.

| Goal | Command |
|---|---|
| Stop the panel and turn off startup at login | `scripts/manage restore-panel` |
| Switch back to the previous installed version | `scripts/manage rollback` |
| Remove the managed app and launcher | `scripts/manage uninstall` |

Rollback changes the app version. Your saved settings are separate. Uninstall keeps personal files and account grants. Disconnect accounts before uninstalling if you want to remove access. See [backups, account removal and preview-only cleanup](docs/INSTALL.md#recovery-and-removal).

## More help

[Installation and troubleshooting](docs/INSTALL.md) · [Everyday use](docs/USAGE.md) · [Account setup](docs/PHASE5.md) · [Test results and limits](docs/PHASE7.md#final-ci-results) · [Project documentation](docs/README.md)
