# Phase 6 · Widgets, search and access

T43–T46 are available for local preview. Nothing is enabled on upgrade. Start with the [windowed build](../README.md#build-for-local-preview). Open Settings and search for **desktop widgets** or **launcher providers**. Both pages also have unbound actions, `widgets.open` and `providers.open`. Keep the existing Plasma panel, KRunner, Dynamic Desktops and SKWD-Wall Custom running.

## T43 · Widget contract

Pick a template or paste a manifest and select **Review**. Check the version, source and requested access. Choose **Allow and install**, then **Place**. The same ID offers replacement across layouts. Disable keeps the positions. Unplace affects one output in one profile. Confirming removal drops the package and all its placements. Undo discards pending edits. Save commits them. Safe mode skips the profile and denies installation.

~~~json
{"api":1,"id":"widget.reading","version":1,"kind":"label","title":"Reading","text":"Chapter 3","permissions":[]}
~~~

| Built-in renderer | Exact permissions | Data available while placed and enabled |
|---|---|---|
| clock, calendar | ["time"] | Local time or date |
| label | [] | Plain caption in the profile |
| memory | ["memory"] | Linux free RAM percentage at the layout interval |
| media | ["media"] | Current MPRIS title or playback state when media is enabled |
| weather | ["weather"] | Current temperature and conditions with separate saved weather consent |

API 1 permits a positive 16-bit version and a unique `widget.` ID followed by lowercase ASCII letters, digits or hyphens. Limits in UTF-8 bytes are 2,048 per pasted manifest, 64 each for ID and title and 240 for a caption. Keep secrets out. The Rust decoder rejects extra fields, excess access, scripts, dependency chains, unknown types and incompatible versions. The host renders only bundled components. No marketplace, automatic updates, downloaded code or account grants. Compare versions manually before replacing a widget.

## T44 · Layouts and power rules

1. Select Work, Study, Coding, Gaming, Entertainment or Minimal. Duplicate to make a custom layout. Select **Follow primary** or a named output. Offline placements stay saved. A renamed connector needs manual reassignment.
2. Use the 24 × 16 grid. Drag a tile or its lower corner. Keyboard users can select an installed tile and use the direction and size buttons. Minimum size is 3 × 2. Overlap is allowed. Each ID can appear once per output in a layout.
3. Choose the RAM interval of 5, 15 or 60 seconds. **Transfer layout** exports editable JSON. Copy it, install the corresponding widget IDs at the destination and import under a new name. Review output names before sharing. Transfer includes timing and positions, excluding captions, manifests, permissions, provider settings and power rules. Import leaves the active profile unchanged.
4. **Desktop on** and Save opt into display in panel mode. Windowed mode keeps the grid inside Settings. The Today page can save a manual layout directly when no edits are pending. To automate switching, assign the selected layout to AC or Battery. Select its rule again to clear it. UPower is read only. An applicable rule overrides the manual selection until power changes or the rule is cleared. Unknown power falls back to manual.

The schema 2 profile is limited to 64 KiB, 32 packages, 12 layouts and 180 total placements. Backups omit the entire studio section. Save exported layouts separately if needed. Removing or disabling display releases the widget data consumers. The host shares the bar engine and uses one transparent, non-reserving bottom layer per populated output. Widgets accept no clicks or keyboard focus. Use the editor for changes. This design still needs a real Plasma stacking and input test. Disable desktop display if KWin obscures widgets or interferes with native input.

## T45 · Launcher providers

Enable providers individually and **Save**. Open Launch and use a prefix. Without a matching enabled prefix, app and action search remain available.

| Example | Result on activation |
|---|---|
| `=7*(5-2)` or `= 5 km to mi` | Copy an arithmetic result or a supported conversion. Also kg/lb, C/F and GiB/MiB in both directions. |
| `f report` | Reveal a matching file in Dolphin under one chosen directory. |
| `b docs` | Open a named HTTPS bookmark in the default browser. |
| `? KDE shortcuts` | Send the query to DuckDuckGo only when opening the browser. |
| `:coffee` | Copy a glyph from the small built-in list. The native emoji picker remains available. |
| `clip` | Hand off to Klipper without copying history into Casandra. |
| `! lab` | Show named developer actions. Activate twice within four seconds to start Konsole. |

Developer entries accept only `terminal`, `docker ps`, `podman ps` or `ssh` followed by a single trusted host alias. Check the local SSH configuration before adding an alias. Programs receive separate arguments. No shell evaluation. These tools must be installed locally. Bookmark links and command names are plain local configuration.

No background index or home scan. File matching requires two characters, skips hidden names, symlinks, private directories and common key files, and supports exact case-insensitive name exclusions. Choose a trusted local folder. Limits are 24 results, 10,000 entries, five levels below the root, 256 queued directories and a cooperative 300 ms budget. A blocked filesystem call can outlast that budget. One worker handles the current query. Replacing the query or closing Launch invalidates stale replies. Recent applications can be cleared independently. **Clear Klipper** requires a saved grant and confirmation, and clears Plasma's history for all apps. If unavailable, use Plasma's own settings.

## T46 · Access and compatibility

Use Ctrl+F in Settings, Tab and Shift+Tab to move, and Space to press a focused control. Use Ctrl+Tab in Dashboard and arrow keys plus Enter in Launch. The Menu key exposes dock settings, workspace and tray menus. The new controls use translated source strings, accessible names and visible keyboard focus. Settings wraps the footer on narrow windows. Settings, Dashboard and Hub mirror for right-to-left locales. Physical output coordinates remain fixed. Qt loads optional trusted `casandra_<locale>.qm` catalogs from `../share/casandra/translations` relative to the executable. English is the fallback. No complete translated catalog ships here.

### Local verification

On 16 December 2026 the Debian 13 preview environment with Qt 6.8.2 and Rust 1.94.1 passed formatting, Clippy with warnings denied and all 34 Rust tests. Both Release builds passed 8/8 CTest suites, including the 125% left-to-right and 150% right-to-left studio runs. The reduced build omits the optional window protocol, tray and Pulse client. These checks used local executables only.

Use the two [Release configurations](PHASE4.md#reproduce-locally) and run the following with a populated Cargo cache.

~~~bash
cargo fmt --all --check
cargo clippy --offline --locked --all-targets -- -D warnings
cargo test --offline --locked --release
for dir in build build-small
do
    cmake --build "$dir"
    ctest --test-dir "$dir" --output-on-failure
done
~~~

- Rust exercises malformed manifests, 100 lifecycle rounds over 20 packages, 100 layout switches with 30 placements, backup redaction, recovery, exclusion handling, 10,000 generated filenames, stale requests and command validation.
- The Qt studio suites use temporary homes, disabled buses and software rendering. They exercise install, keyboard placement and resizing, layout transfer, switching and persistence, 30 rendered cards, bounds at 20 logical scales, 18 px high contrast with reduced motion, 100 focus transitions and 100 superseded queries. They fail on QML diagnostics.
- Physical acceptance remains open. Test mixed output scales, primary change, unplug and replug, input and right-click through each tile, locking and unlocking, KWin effects disabled, Orca, AC transitions, UPower loss, native handoffs and rollback in an isolated Plasma session. Check both protected installations before and after. Use [the performance protocol](VERIFICATION.md) for matched PSS, CPU, GPU, frame and latency results. Offscreen tests cannot establish these figures.
