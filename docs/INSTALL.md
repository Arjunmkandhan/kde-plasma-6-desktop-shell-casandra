# Install and update Casandra

[Overview](../README.md) · [Download](../README.md#download) · [Install after preview](#install-for-your-user) · [Update](#before-updating) · [Remove](#recovery-and-removal) · [Troubleshooting](#troubleshooting)

Start in a terminal on an existing **KDE Plasma 6 Wayland** desktop. You need an internet connection for the initial download. Run **only the package section for your system**, then continue with [Rust](#set-up-rust).

Use `sudo` only for the system packages below. Review the package manager's proposed changes first. Cancel if it proposes removing Plasma, your audio system or either customization. Casandra does not need a new desktop session, audio server or wallpaper manager.

## Kubuntu 26.04 LTS

The target is Kubuntu 26.04 with Plasma 6. The package list uses [Ubuntu 26.04 names](https://packages.ubuntu.com/resolute/). Ubuntu 26.04 users who already have the Kubuntu desktop can use this list too. Some packages are in Ubuntu's Universe repository.

```bash
sudo apt update
sudo apt install git build-essential cmake ninja-build pkg-config python3 openssl binutils ca-certificates \
  qt6-base-dev qt6-declarative-dev qt6-qpa-plugins qt6-wayland \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qtquick-layouts \
  libkf6globalaccel-dev libglib2.0-dev liblayershellqtinterface-dev layer-shell-qt \
  libwayland-dev libwayland-bin plasma-wayland-protocols libpulse-dev libdbusmenu-lxqt0-dev
```

Continue to [Rust](#set-up-rust).

## Debian 13

Use the [Debian 13 packages](https://packages.debian.org/trixie/libdbusmenu-lxqt-dev) with KDE Plasma. This is the distribution used by automated desktop tests. The tray package name differs from Kubuntu's.

```bash
sudo apt update
sudo apt install git build-essential cmake ninja-build pkg-config python3 openssl binutils ca-certificates \
  qt6-base-dev qt6-declarative-dev qt6-qpa-plugins qt6-wayland \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-templates \
  qml6-module-qtquick-window qml6-module-qtquick-layouts \
  libkf6globalaccel-dev libglib2.0-dev liblayershellqtinterface-dev layer-shell-qt \
  libwayland-dev libwayland-bin plasma-wayland-protocols libpulse-dev libdbusmenu-lxqt-dev
```

Continue to [Rust](#set-up-rust).

## Fedora KDE 44

For the standard Fedora KDE Plasma Desktop installation. This command uses [Fedora packages](https://packages.fedoraproject.org/pkgs/layer-shell-qt/layer-shell-qt-devel/). It does not cover Kinoite or other image-based editions.

```bash
sudo dnf install git gcc gcc-c++ cmake ninja-build pkgconf-pkg-config python3 openssl binutils ca-certificates \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwayland \
  kf6-kglobalaccel-devel glib2-devel layer-shell-qt-devel layer-shell-qt \
  wayland-devel plasma-wayland-protocols pulseaudio-libs-devel libdbusmenu-lxqt-devel
```

Continue to [Rust](#set-up-rust).

## Arch Linux

For an up-to-date Arch system with Plasma. The [Arch packages](https://archlinux.org/packages/extra/x86_64/layer-shell-qt/) include development files. Follow your usual full system update procedure first. Avoid partial upgrades.

```bash
sudo pacman -S --needed base-devel git cmake ninja python openssl ca-certificates \
  qt6-base qt6-declarative qt6-wayland kglobalaccel glib2 layer-shell-qt \
  wayland plasma-wayland-protocols libpulse libdbusmenu-lxqt
```

Continue to [Rust](#set-up-rust).

## Other systems

- **Other Linux distributions** need Plasma 6 with KWin on Wayland, Qt 6.8+, KDE GlobalAccel 6, LayerShellQt, GLib with GIO, C and C++17 compilers, CMake 3.22+, Ninja, pkg-config and Rust. The build also needs Qt Quick and its QML modules, Qt Widgets, Network, Concurrent and D-Bus. The managed installer also needs Python 3.11+, OpenSSL 3 and binutils. See [optional components](#optional-components) for window, tray and sound dependencies.
- **Older distributions** such as stock Kubuntu 24.04 and Debian 12 do not meet these desktop requirements. Do not mix newer system libraries into an older release.
- **Windows, macOS, WSL, X11 and other desktops** have no supported Casandra installation. If you already have Plasma 6, choose **Plasma (Wayland)** at login. A Linux virtual machine with that desktop is an option for trying the preview.

## Set up Rust

Run `rustup --version`. If that command is missing, follow the [official Linux Rustup installer](https://rust-lang.org/install/), then reopen Konsole. If your system already manages Rust, avoid installing a second conflicting copy.

Casandra selects the compiler in [rust-toolchain.toml](../rust-toolchain.toml). Rustup can install this version without changing the default for other projects.

```bash
rustup toolchain install 1.94.1 --profile minimal --component rustfmt --component clippy
cargo +1.94.1 --version
pkg-config --modversion Qt6Core
```

Expect Cargo 1.94.1 and Qt 6.8 or newer. Now [download and build the preview](../README.md#download). You can stop there and run from the folder.

## Install for your user

After trying the preview, close it. These instructions assume your source folder is `~/casandra`. If you chose another location, use that path throughout. Run the following in Bash or Zsh.

### Create your key once

The installer checks that updates come from the same key. This is a key for builds **you create locally**. It does not verify the GitHub author or make unknown code safe. Keep the private file outside the checkout and back it up securely. Never share it.

If you already installed Casandra with a key, skip this step. Set `keys` to the original key folder in the next section. For older installs this may be a folder named `casandra-keys.…` in your home directory. Otherwise, create a private folder and key pair.

```bash
keys="$HOME/.casandra-signing"
(
  umask 077
  mkdir -m 700 "$keys" &&
  openssl genpkey -algorithm Ed25519 -out "$keys/local.key" &&
  openssl pkey -in "$keys/local.key" -pubout -out "$keys/local.pub" &&
  sha256sum "$keys/local.pub"
)
```

Save the printed fingerprint somewhere you trust. If the folder already exists, the command stops to protect its contents. Do not overwrite your original key.

### Package and activate

Use these steps for **both the first install and every update**. Build and test the code first. Close all Casandra windows and panels. Run both blocks in the same terminal. If you start a new shell, repeat the first block to recreate the missing values.

```bash
cd "$HOME/casandra"
keys="$HOME/.casandra-signing"
version="$(date -u +%Y%m%d%H%M%S)-$(git rev-parse --short=12 HEAD)"
bundle="build/package-$version"
scripts/package build "$bundle" --version "$version" --key "$keys/local.key" &&
scripts/manage install "$bundle" --trust "$keys/local.pub" --dry-run
```

The date and Git revision give each build its own version. Read the proposed paths and compare the printed public key fingerprint with the one you saved. If the check succeeds and the fingerprint matches, activate it.

```bash
scripts/manage install "$bundle" --trust "$keys/local.pub" &&
scripts/manage verify &&
"$HOME/.local/bin/casandra" preview
```

Look for `Active preview-…`, then `Verified preview-…` and the preview window. Next time, open **Casandra Preview** from KDE's application menu. Versions live under `~/.local/opt/casandra`. The launcher at `~/.local/bin/casandra` points to the active version. Keep the source folder and key pair. Do not mix this method with `cmake --install`.

## Before updating

Save any open work. If using the panel, stop it with `"$HOME/.local/bin/casandra" disable` or, for a folder-only build, `"$HOME/casandra/scripts/preview" disable`. This leaves your login preference alone. Otherwise, close the window.

Make a private copy of your current settings if you have saved any. It may include location or other sensitive preferences. Do not upload it.

```bash
profile="${XDG_CONFIG_HOME:-$HOME/.config}/casandra/config.toml"
if [ -f "$profile" ]; then
  backup="$(mktemp -d "$HOME/casandra-backup.XXXXXXXX")" &&
  cp "$profile" "$backup/config.toml" &&
  printf 'Settings saved in %s\n' "$backup"
fi
```

This copies the settings file only. Wallet permissions and local notes are separate. [Pull the changes and rebuild](../README.md#update-from-github). For an installed copy, repeat [Package and activate](#package-and-activate) with the same keys. Check the installed revision any time with `scripts/manage verify` from the source folder. The last part of its version should match `git rev-parse --short=12 HEAD` for builds made using this guide.

## Recovery and removal

Run the management commands from `~/casandra`. If you skipped installation, see the last item below.

- **Stop a troublesome panel.** Run `scripts/manage restore-panel`. This disables Casandra's startup entry and asks the running app to exit. Confirm the panel closed. Plasma's own panel settings stay intact.
- **Undo an upgrade.** Close Casandra and run `scripts/manage rollback`, then `scripts/manage verify`. Open **Casandra Preview**. This requires a previous installation. A rollback changes the installed app, leaving the source checkout and settings alone. An older version may reject newer settings.
- **Check a broken profile.** Close Casandra, then try `"$HOME/.local/bin/casandra" safe-mode` for a read-only window with defaults. Before replacing anything, keep a copy of your current profile. With Casandra closed, use Dolphin to restore your own known-good `config.toml` to the same directory and check it with `"$HOME/.local/bin/casandra" check-config`.
- **Remove the app.** If you want to remove account access, [disconnect and revoke it](PHASE5.md#t33--authorization-and-data-handling) before closing Casandra. Run `scripts/manage uninstall`. It keeps settings, personal data, keys and credentials. Once removal succeeds, you can move the source folder to Trash if it contains no work you want to keep.
- **Only ran the preview from the folder?** Close it. You have no managed installation to uninstall. Move the downloaded folder to Trash if you no longer need it. Saved settings under `~/.config/casandra` or your custom XDG settings directory remain.

## Optional components

Some features need additional system support. The three options below go at the end of the `cmake -S .` command, **before** building. To bring a feature back, install its dependencies and set its option to `ON`.

| Missing component | Build option | Effect |
|---|---|---|
| Wayland development files, scanner or Plasma window protocol | `-DCASANDRA_WINDOWS=OFF` | Pin and launch apps without live window tracking |
| dbusmenu-lxqt | `-DCASANDRA_TRAY=OFF` | Use the Plasma tray |
| Pulse client library with GLib support | `-DCASANDRA_AUDIO=OFF` | Use system audio settings instead of Casandra's mixer and visualizer |

You can omit unavailable optional packages from the package command. The tray and audio integrations can also switch off automatically when their libraries are missing. Keep your existing sound server. The Privacy page uses `pw-dump` when available, supplied by `pipewire-bin` on Debian and Kubuntu.

## Troubleshooting

| Problem | What to try |
|---|---|
| Git says the folder already exists | Use the [update steps](../README.md#update-from-github) for an existing clone. A ZIP has no Git history. Keep any edits and clone into a separate folder. |
| Git reports local edits, a different branch or a failed fast-forward | Pause. Back up your work. Use a fresh clone in a different folder if you want an untouched copy. Avoid force pulls and hard resets. |
| A package is missing or CMake cannot find Qt | Check the distribution and release in `/etc/os-release`. Verify the correct package list, including development files. Run `pkg-config --modversion Qt6Core`. |
| The preview reports a missing QML module | Check the Qt Quick, Controls, Templates, Layouts and QtQml packages for your distro. Reopen the terminal and try again. |
| The compiler is killed | Retry with `cmake --build build --parallel 1` to use less memory. |
| The app is already running | Check `scripts/preview status`. Close the existing instance before changing modes. |
| The installer reports a conflict, changed entry or untrusted key | Keep the existing files. Check for an earlier manual installation, edited desktop entry or a different signing key. Use the original key for upgrades. |
| The menu still opens an older version | Check `scripts/manage verify`. Rebuilding the source alone does not switch the installed app. |
| A feature is unavailable | Run `scripts/preflight` and `scripts/preview diagnose` in the source directory. Check the [feature requirements](USAGE.md). |

For a bug report, include your distribution, Plasma and Qt versions, the Git revision from `git rev-parse --short HEAD` and the first relevant error. Remove private paths, keys, account details and profile contents.
