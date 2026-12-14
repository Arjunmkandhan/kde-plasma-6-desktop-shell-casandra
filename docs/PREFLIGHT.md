# Before any prototype

B0 is the documentation baseline. B1 is the next step when development is authorized. These are **manual read-only checks** for the intended Plasma session. They have not been run on the laptop. Use a normal user terminal. Keep raw output local. Omit private paths, account and network identifiers, display serials, window titles, wallpaper identities and desktop names from any shared record.

## B1 · Record the platform

~~~bash
grep -E '^(PRETTY_NAME|VERSION_CODENAME)=' /etc/os-release
uname -rm
printf '%s\n' "$XDG_SESSION_TYPE" "$XDG_CURRENT_DESKTOP"
for binary in plasmashell kwin_wayland qtpaths6 prime-select qs quickshell skwd-wall-custom kpackagetool6 wayland-info busctl rustc cargo cmake ninja
do
    command -v "$binary" || printf 'Unavailable %s\n' "$binary"
done
command -v plasmashell >/dev/null && plasmashell --version
command -v kwin_wayland >/dev/null && kwin_wayland --version
command -v qtpaths6 >/dev/null && qtpaths6 --qt-version
command -v prime-select >/dev/null && prime-select query
dpkg-query -W -f='${Package} ${Version}\n' plasma-workspace kwin-wayland libkf6coreaddons6 libqt6core6t64 skwd-wall-custom skwd-deck skwd-paper skwd-paper-plasma quickshell
apt-cache policy qt6-base-dev qt6-declarative-dev qt6-wayland-dev libkf6globalaccel-dev liblayershellqtinterface-dev quickshell
~~~

Missing command or package names are discovery results. A user-local picker may work without a package record. Check both the launcher target and package provenance. A picker version alone may report the upstream version. Compare installed Qt runtime to development tools and loaded libraries before attempting either bridge. Record output refresh and scale from KDE Display Settings. Avoid NVIDIA queries that wake the discrete GPU.

## B1 · Observe current owners

~~~bash
busctl --user --acquired --no-pager list | awk '{print $1}' | grep -E '^(org.kde.(KWin|kglobalaccel|StatusNotifierWatcher|plasmashell)|org.freedesktop.(Notifications|secrets|portal.Desktop))$'
busctl --user --auto-start=no introspect org.kde.KWin /VirtualDesktopManager org.kde.KWin.VirtualDesktopManager --no-pager
busctl --user --auto-start=no introspect org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component --no-pager
busctl --system --acquired --no-pager list | awk '{print $1}' | grep -E 'NetworkManager|bluez|UPower|login1'
command -v wayland-info >/dev/null && wayland-info | grep -E 'zwlr_layer_shell_v1|org_kde_plasma_window_management|wp_fractional_scale_manager_v1'
~~~

A missing or activatable service may be idle. These checks do not establish permission to call it. If busctl is unavailable or lacks an option use a read-only D-Bus viewer and record the difference. Do not invoke a shortcut to discover it.

- In System Settings note enabled KWin scripts, Dynamic Desktops version and preferences, current primary and secondary bindings, Overview/Grid, tiling and floating behavior. Record panel edges, tray availability and a known route to Konsole and KDE settings. Leave every setting untouched.
- Check SKWD custom launcher location, existing lock mode and whether a palette provider is active. No reset, update or test apply on the daily profile. Do not copy libraries, credentials or private configuration into a test environment.
- Measure native idle first with [the common protocol](VERIFICATION.md). A remote Debian or offscreen session cannot supply this number.

## Baseline record

| Evidence group | Planning status | Required output |
|---|---|---|
| OS, Qt, KF, Rust and compositor | Reported target only | Installed versions, available imports, candidate package origins and mismatches |
| Owners and shortcuts | Source evidence only | Registration and ownership results, collisions, recovery route |
| Surface and display | Pending | Number of displays, anonymized scales and Hz, unused edge, actual client permissions later |
| Native resources | Pending | Matched PSS, CPU, wakeups, power, renderer and measurement uncertainty |
| Test isolation | Pending | Disposable home, private bus, no real accounts, pristine snapshot and restore procedure |

Do not start a prototype during B1. Afterwards use a disposable user or VM with a private session bus and an isolated compositor for mutations. A changed HOME alone is insufficient. Record the target and equivalent results separately. A missing target can allow isolated research after authorization, while physical checks remain open.
