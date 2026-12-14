# Interaction and settings requirements

## Default session

Preview in a normal window. Offer an unused edge after compatibility checks. No default edge or icon pack is final. Begin with a selectable cream surface, muted rose/brown accents, slim vertical workspace rail, rounded inset edge and expanding top dashboard. Offer horizontal, compact, full-width, segmented and floating alternatives. Use original shapes, system icons and licensed assets. No bundled wallpaper.

The bar has start, center and end zones, spacers, alignment, overflow and independent output layouts. Support multiple bars and docks, four edges, padding, thickness, gaps, opacity, corners, borders, shadow, fonts, icon scale, text or icon mode, indicators and per-app icon overrides. Drag or use keyboard to reorder, pin, lock, hide, move, reset or remove. Widget menus open relevant settings. Configure click, middle-click, right-click, attention, grouping, launch, focus and minimize behavior. Offer active title, controls, global menu, show desktop and scratchpad only with supported actions. Reveal on hover or shortcut, avoid hiding during edits, respect fullscreen and support always-visible and overlap-sensitive modes. Expanded pills may show reported media, timers, recording, downloads and notification summaries.

Use shared design tokens for semantics, typography, spacing, density, elevation, hit area, radius, opacity, speed, easing and intensity. Support follow-SKWD, fixed, light, dark, OLED, high contrast, per-widget accent and media-only album tint. Default to a shared palette. Require proven output association for per-monitor or per-workspace wallpaper response. Keep application theming opt-in with one writer per target.

Animate expansion, sliding drawers, active indicators, hover/ripple, magnification, stagger, reorder and color interpolation. Prefer transforms and opacity. QSB effects require a measured win and a fallback. Reduce or skip transitions on request. Do not capture other windows to simulate blur. Stop animations at rest. An expanding surface receives input only within visible controls. Escape, click-away or toggle dismisses it and returns focus when supported. Keep popups inside their originating display.

## Keyboard ownership

Read actual bindings at runtime. These are reference defaults. Preserve remaps and secondary keys.

| Scope | Action or key | Behavior |
|---|---|---|
| Dynamic Desktops | `DynamicDesktopsCreate` · Meta+Ctrl+Insert | Append and enter |
| Dynamic Desktops | `DynamicDesktopsRemove` · Meta+Ctrl+Shift+Delete | Remove current and return through the script |
| Dynamic Desktops | `DynamicDesktopsPrevious` / `DynamicDesktopsNext` · Meta+Ctrl+Alt+Left / Right | Follow list order and owner wrap preference |
| KDE | Meta+W / Meta+G / Meta+L | Overview, Grid and lock remain native |
| SKWD picker only | Enter / Super+Shift+Enter / Super+Ctrl+Enter / Escape | Desktop, lock only, confirmed lock then desktop, close |
| Local UI | Escape, Enter, arrows, Tab and Shift+Tab | Close, confirm and navigate without a global grab |
| Optional proposals | `launcher.toggle` Meta+Space, `dashboard.toggle` Meta+Shift+D, `settings.open` Meta+Shift+S | Suggest only after checking KRunner and Spectacle |
| Optional proposals | `notifications.toggle` Meta+Shift+N, `controls.toggle` Meta+Shift+Q, `media.toggle` Meta+Shift+M | Initially unbound until selected and conflict-free |

Register stable IDs for bar/dock, developer and communication drawers, account center, editor, motion, workspace switch by ID, native media controls, wallpaper launcher, supported next/previous, profile, focus mode, timers, clipboard, screenshot and lock. Delegate native keys. Local action discovery, CLI listing and invocation, shortcut capture and command palette share authorization. Use executable and explicit arguments for user commands.

The shortcut editor shows category, description, scope, owner, default and current keys, modifier feedback, alternate bindings where supported, clear, disable, test, restore, search, export/import and cheat sheet. Recheck conflicts at apply. Require explicit confirmation for changes, link to external owners for their changes, preserve secondary keys and roll back partial writes. Remove only owned registrations.

## Settings and views

- **Home and about** show first-run environment, missing capabilities, compatibility, preview, native settings, version, changelog, acknowledgments, update checks, backups, restore, diagnostics and uninstall.
- **Appearance, bars and docks** include live previews, per-output layout editor, presets and motion editor. Undo, per-field reset, confirmed global reset and validated import/export work without editing TOML.
- **Desktop and wallpaper** include numeric, dots, pills, icons, names, counts, grid, carousel, hybrid and real thumbnail modes when available. Keep native Overview for unsupported previews, links to the existing desktop editor and tiler, SKWD launcher, palette status and manual refresh.
- **Dashboard and widgets** remember tab order, size, collapse and placement. Include Dashboard, Media, Performance and Workspaces, side drawers, date, month selection, today, clock formats/timezone, optional seconds, uptime, user avatar, OS/session, battery and manual opt-in weather. Support quick settings, media, communications, notifications, clipboard and developer panels.
- **Media, notifications and privacy** control preferred player, output visualization, lyrics, retention, per-app previews, sounds, priority, quiet hours, DND, lock suppression and local diagnostics. No telemetry by default. Only actual notification metadata supports grouping by account or conversation, actions, replies, pin, filter, search and badge counts. Confirm clear-all.
- **System and performance** expose sensors, visible sample intervals, native controls, optional GPU diagnostics and active profile reason. Eco targets 30–60 active FPS, simple surfaces, no visualizer and 5 s visible samples. Balanced targets display refresh, moderate supported effects and 2 s. Ultra permits measured effects and 1 s. Visualization only while visible and playing. Stop hidden sampling in every mode.
- **Profiles** cover Work, Study, Coding, Gaming, Entertainment, Minimal and custom. Optional rules for AC, fullscreen, sharing and heavy workloads require reliable signals or manual selection. Never switch PRIME or native power mode silently.
- **Accounts, plugins and shortcuts** expose availability, permissions, reconnect, disable, remove and safe mode. Keep ordinary operations searchable and accessible by keyboard, screen-reader labels, high contrast, scalable text, visible focus and localization-ready layouts.
