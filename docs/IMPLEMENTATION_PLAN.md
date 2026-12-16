# Delivery plan

[The work queue](../TASKS.md) is authoritative for task IDs, dependencies and per-task verification. This document defines the phase boundaries. The [handoff](../CONTEXT.md) tracks progress. The [Phase 5 preview through T42](PHASE5.md) is available for local testing.

## Sequence and exit criteria

| Phase | Range | Handoff to the next phase |
|---|---|---|
| 0 · Baseline | B0–B5 | Document source facts first. After development authorization, capture target or explicitly identified equivalent, compare prototypes, verify preview rollback and record a measured [bridge decision](adr/0001-bridge.md). |
| 1 · Foundation | T01–T08 | Real clock and configurable bar work offline. GUI can reorder and disable modules. CLI survives a renderer failure. Native tray remains reachable. |
| 2 · Desktop | T09–T14 | Existing desktop actions, shortcuts, native gestures, Overview and Grid unchanged. Task control uses verified permissions. Record inaccessible capabilities separately. |
| 3 · Design | T15–T18 | Existing picker and lock actions preserved, applied palette verified, fixed fallback usable and reduced motion tested. |
| 4 · Daily use | T19–T32 | Dashboard, media, controls, notification strategy and launcher use real state. Hidden resources released. Measure idle impact before adding accounts. |
| 5 · Integrations | T33–T42 | Consent, provider limitations, selective disable, external versus verified states, offline cache and revocation evidenced. No dependency on login for local tools. |
| 6 · Extensibility | [T43–T46](PHASE6.md) | Independent module replacement, safe-mode recovery, output migration, keyboard and accessibility checks pass. |
| 7 · Distribution | T47–T48 | Profile candidate on matched workloads, verify packages and rollback in isolation, complete notes and license review. Only then run final CI. |

## Working agreement

1. Read the handoff, inspect `git status` and latest `main`, compare pending changes and choose the first authorized item. Preserve other work. No development is authorized by a planning commit.
2. Take the task's proposed path, identify its owner and input contract, add a local failing test and the smallest real end-to-end behavior. Make optional dependencies controllable via settings and, where useful, build features. No empty modules, fake account data, dead controls or unbounded polling.
3. Verify the row's acceptance case and benchmark plus isolation. Show loading, unavailable, denied, stale, recovery and disabled states. Exercise a replacement provider against fixtures. Split large rows into suffixed subtasks in the queue before starting them, retaining the parent gate.
4. Mark results as verified, partial, blocked or deliberately deferred with reasons and next check. An unsupported capability may ship a useful native fallback. Record the original capability as pending or unsupported, never as implemented. Continue independent work when an optional adapter is blocked. Do not silently defer required owner safety.
5. Keep commits scoped on main. Update the task state, requirement trace, measured evidence, compatibility record, decisions and compact handoff together. Keep raw diagnostics and personal data out of Git. No remote automation until all tasks finish.

## Migration and recovery design

- **Preview first.** Start in an ordinary window. Permit a separate unused edge only after B4 proves focus and screen geometry. No persistent keys, autostart, panel edits or changes to owner software during preview. Closing the preview must leave a normal session.
- **Install only after opt-in.** Default to a user-local versioned prefix and XDG directories. Provide dry-run showing destinations, dependency changes, owners and conflicts. Use reviewed dependencies, no remote installers, root session or automatic resets. Back up only affected data with timestamps, permissions, checksums and a private manifest.
- **Enable deliberately.** One session instance with readiness checks, bounded restarts and graceful shutdown. Autostart via one user unit or XDG entry on request. Keep an independent CLI and native launch path. Optional native-panel hiding comes later via supported UI, after tray and notification fallback have been demonstrated. Never kill Plasma.
- **Recover without the UI.** Support diagnose, safe-mode, disable, restore-panel, restore and uninstall as proposed commands. Stop only Casandra, release reservations and owned keys, disable its own autostart, activate the last verified binary/profile and reopen native settings. Preserve unrelated edits. Review differences before restoring any touched KDE settings, including plasma-org.kde.plasma.desktop-appletsrc, kglobalshortcutsrc, kwinrc and plasmashellrc. No wholesale overwrite.
- **Upgrade or remove.** Stage signed versioned artifacts, verify checksums and origin, back up before migration and switch atomically. Preserve rollback version, stable/experimental choice and changelog. Uninstall removes only recorded owned files and keys. Never remove shared packages, launcher shortcuts belonging to other apps, wallpapers or user credentials without explicit choice. Disconnect and credential erasure are separate.
- **Release evidence.** Include reproducible build commands, version matrix, known limitations, install and recovery guide, versioned user package and optional deb, release notes, checksums, notices and benchmark report. No publication is authorized during planning.
