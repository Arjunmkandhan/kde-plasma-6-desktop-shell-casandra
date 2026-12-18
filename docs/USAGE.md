# Using Casandra

[Download and build](../README.md#download) · [Install for your user](INSTALL.md#install-for-your-user) · [Try a panel](#try-panel-mode) · [Update](../README.md#update-from-github) · [Get help](INSTALL.md#troubleshooting)

Open **Casandra Preview** from the app menu if installed. Otherwise run `"$HOME/casandra/scripts/preview"`. Only one copy runs at a time. You can try the dashboard, launcher and settings without signing in or changing the Plasma panel.

## Make the bar yours

Click **Settings** or press **Ctrl+,**. Use **Ctrl+F** to find a setting, **Tab** to move through controls and **Space** to select. Changes appear as you edit.

| Search for | What to try |
|---|---|
| Widgets | Move a widget between sections or use the arrows to reorder it. If the tray is crowded, open its overflow in Settings. |
| Appearance | Choose Cream, Ink, Sage, OLED or Contrast. **Customize** changes spacing, text, corners, icon size, tint, outlines and opacity. Export a fixed style to share colors without sharing your apps or shortcuts. |
| Motion | Choose Efficient, Balanced or Full. Try **Reduce motion** or disable individual effects. |
| Dashboard | Change the opening tab, position and size. Hide or reorder cards. Older profiles may only show three tabs until you enable more. |
| Desktop widgets | Choose a template, review its access and place it on the grid. Resize with the keyboard or mouse. Save a layout and switch from Today. The board stays inside Settings until you opt in to desktop display in panel mode. |

**Ctrl+S** saves. **Ctrl+Z** outside search discards unsaved edits. **Esc** closes Settings and discards unsaved edits. Saving a favorite also writes the profile, so finish editing first. The usual location is `~/.config/casandra/config.toml`. A custom `XDG_CONFIG_HOME` changes the base folder. The automatic `config.bak` omits sensitive settings and permissions. See [backups](INSTALL.md#before-updating) before upgrading.

## Open the dashboard

Click the **clock or date**. Press **Ctrl+Tab** or **Ctrl+Shift+Tab** to change tabs and **Esc** to close. If the dashboard is disabled, the clock opens Settings.

- **Today** shows the calendar. Use the arrows to move by day or week and **Page Up/Down** to change months. Select **Today** to return to the current date.
- **Launch** finds apps by name, category or workspace. Use the arrow keys and **Enter** to open one, or star it for later. Type `>` for Casandra commands. Search Settings for **launcher providers** to enable calculation, files, clipboard, bookmarks, web, emoji or developer actions. See [search examples and privacy](PHASE6.md#t45--launcher-providers). KRunner and its plugins remain available.
- **Media** follows a compatible playing app. Choose a source to switch for this session. To remember it, enter its tooltip ID in **Media settings**, click **Prefer** and save. **Auto** clears the preference. Volume here affects the player. Supported buttons depend on the app.
- **Controls** groups audio, network, Bluetooth, display, power and privacy. Use Plasma settings for new networks, passwords, pairing and screen layout. Some actions ask for a second click within four seconds. An empty Privacy list cannot rule out capture by another app.
- **Performance** samples while open. Wait for a second reading to see rates. Sleeping or unsupported graphics cards may show as unavailable.
- **Inbox** keeps Plasma in charge of notifications and Do Not Disturb. Optional history starts with new events and can contain private text. Locking clears it. Clearing it leaves Plasma's history intact.

### Choose what to share

Weather is off initially. Search for **weather**, enter decimal latitude and longitude, choose **Use location** and save. Casandra stores the coordinates and sends them to [Open-Meteo](https://open-meteo.com/) when the Today weather card is visible. The label stays local. Readings are cached for 15 minutes. Choose **Disable and clear**, then save to forget the location.

Search **services** for remote covers, lyrics, output capture, history, temperatures and GPU readings. These require a saved choice. The visualizer can capture **all sound on the default output**, including other apps. Leave Media or pause playback to stop it. For local lyrics, put a UTF-8 file named `Artist - Title.txt` in `~/.local/share/casandra/lyrics/` or the equivalent under `XDG_DATA_HOME`.

## Desktops, dock and shortcuts

- **Workspaces** switches desktops on click. Right-click for available actions. Dynamic Desktops manages creation, removal and cleanup. Use its own shortcut to remove a desktop.
- **Application dock** lets you pin an app with **+**, reorder and save. Click to launch or focus, middle-click for another instance, or right-click for available actions. Existing layouts may need both the dock and workspaces enabled under **Widgets**.
- **Window tracking** starts off. Open the installed app from the menu and enable tracking in Settings. If KWin allows access, use the window controls or drag an eligible window icon to a desktop. If access is unavailable, pinned apps still launch.
- **Shortcuts** start unassigned. Pick a primary or alternate slot, press a combination, review conflicts and choose **Confirm and save**. The preview stores your choice. Only the panel registers it with KDE. Use **Reset** to clear an action. After a crash, check KDE's Shortcuts settings for leftover Casandra entries.

## Wallpaper and colors

If you already have SKWD-Wall Custom, search for **Wallpaper** and choose **Open picker**. **Follow SKWD** uses applied wallpaper colors. **Refresh colors** reconnects. Pick a fixed palette to stop following. Casandra leaves Plasma's own colors alone.

Opening a picker or changing a playlist takes effect immediately. Undo in Settings cannot reverse it. On compatible beta.29 Helm setups, **Previous** and **Next** change the active playlist across outputs. Check the [wallpaper shortcuts and limits](PHASE3.md) before changing the desktop or lock screen.

## Accounts and local tools

Open **Settings → Accounts & Integrations**. You can also choose Study, Projects or Accounts from Today.

- **Study** saves notes, tasks, deadlines and timers locally. Save notes before leaving. Keep passwords out of these plain text files.
- **Developer** shows Git status for selected trusted folders, opens an installed editor or Konsole and looks up public Codeforces profiles on request.
- **Communications** groups local notifications. Paired KDE Connect devices may offer actions that require confirmation.
- **Accounts** needs your own registered app details and an unlocked KDE Wallet. GitHub uses a device code. Spotify, Google Calendar and Gmail use browser approval. Use **Test / sync** to refresh. **Disable** hides an integration. **Disconnect** removes the saved authorization after confirmation. See [setup and revocation](PHASE5.md).

## Try panel mode

First use a test KDE Wayland session. Keep your native Plasma panel and a terminal open. Casandra cannot detect every edge conflict. Save an **unused screen edge** in the preview, then close the preview. Changes to a running panel can immediately move the space reserved for it.

Choose the row for your installation. Use a second terminal to stop the panel.

| How you run Casandra | Start panel | Stop panel |
|---|---|---|
| From the folder | `"$HOME/casandra/scripts/preview" panel` | `"$HOME/casandra/scripts/preview" disable` |
| Installed | `"$HOME/.local/bin/casandra" panel` | `"$HOME/.local/bin/casandra" disable` |

**Starting at login** is off by default. Only after testing the installed panel, use `"$HOME/casandra/scripts/manage" autostart on` to start it at your next KDE login. Use `"$HOME/casandra/scripts/manage" autostart off` to cancel future starts. To also stop a running installation, use `"$HOME/casandra/scripts/manage" restore-panel`. Check that the screen edge is free.

## Terminal controls

From `~/casandra`, use the commands below. For a managed install, replace `scripts/preview` with `"$HOME/.local/bin/casandra"`.

| Command | Result |
|---|---|
| `scripts/preview status` | Check the running instance |
| `scripts/preview settings` | Open Settings on the running instance |
| `scripts/preview actions` | List available command names |
| `scripts/preview action launcher.toggle` | Open or close Launch |
| `scripts/preview action media.play_pause` | Ask the selected player to play or pause |
| `scripts/preview disable` | Stop Casandra |
| `scripts/preview safe-mode` | Start with defaults and saving disabled after closing the app |
| `scripts/preview diagnose` | Show Qt, session and tray information |

A `queued` result means Casandra received the request. Check the app for the outcome. If the original terminal is still running an unresponsive preview, press **Ctrl+C** there. See [recovery](INSTALL.md#recovery-and-removal) before removing or replacing files.
