# 0.1.0 · Developer preview

First local packaging candidate. Includes the Rust core, Qt Quick preview and optional panel, desktop and wallpaper adapters, settings, dashboard, local services, integrations, widgets and launcher providers. The user installer never replaces Plasma. Autostart and account access are off by default. Keep your current native panel.

Profiles at versions 0 and 1 migrate in memory. Saving writes version 2. Older binaries can reject newer profiles. Keep the prior version and inspect compatibility before switching. See docs/PHASE7.md for limitations and recovery.
