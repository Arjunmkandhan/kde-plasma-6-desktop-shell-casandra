# Phase 5 · Accounts and productivity

16 December 2026 · [Usage](../README.md) · [Acceptance matrix](ACCOUNTS.md) · [Workloads](../TASKS.md)

Open **Settings → Accounts & Integrations** or use Study, Projects or Accounts on Today. The hub is created on demand and unavailable in safe mode. No account, phone or project is accessed at login. The four hub shortcuts are unbound by default. The hub saves local changes independently of the appearance editor.

## T33 · Authorization and data handling

1. Use a registration you control and review its permissions below. Unlock the existing network wallet in KWallet first. Select a provider and choose Connect. Authorization runs in the system browser. Never enter passwords, tokens or one-time codes in Casandra.
2. A successful profile read and KWallet write are required to finish connecting. A failed replacement leaves the older grant in the wallet. Only one grant per provider is supported. After reopening, **Test / sync** reads the saved grant and checks identity. Spotify and Google refresh expiring tokens on this action when a refresh token exists. GitHub prompts for reauthorization after expiry.
3. Select widgets on demand. **Choose widgets** controls individual readers. There is no periodic account refresh. Results are held in memory for the open provider, bounded to 32 keys, 2 MiB per response and at most 500 rows per result. Fresh results are reused for 60 seconds. Compatible reads send ETags. Expired data retains its timestamp when a refresh fails. Clear cache to drop results. Cancel stops pending login and ignores late replies. A wallet write already in progress must finish.
4. Disable removes the active view and leaves stored data intact. **Disconnect** removes the local authorization after confirmation. **Review / revoke online** opens the provider's grant manager. Remove the grant there to end remote access. Casandra cannot verify a browser-side revocation until a later request. External client logouts are independent.

The [KWallet 6.24 interface](https://github.com/KDE/kwallet/blob/v6.24.0/src/api/KWallet/org.kde.KWallet.xml) is accessed over the session bus using its current unique owner. An unavailable or locked wallet stops the operation. The Casandra folder contains separate credential entries. No credentials are written to the profile, local tools file or diagnostics. Use a private desktop session during authorization. A GitHub device code is visible during pairing.

## Registrations and provider limits

| Task | Setup and behavior |
|---|---|
| T34 · GitHub | Enable [device flow](https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/authorizing-oauth-apps#device-flow). Supply the public client ID. Use an OAuth App without extra scopes for public reads. For private access use a [GitHub App](https://docs.github.com/en/apps/creating-github-apps/authenticating-with-a-github-app/generating-a-user-access-token-for-a-github-app) installed on selected repositories with read-only metadata, contents, Actions, issues and pull requests. The UI cannot restrict a broader installation. Use the separate OAuth notifications mode only if willing to grant the [notifications scope](https://docs.github.com/en/rest/activity/notifications), which can expose private titles and allows writes. Casandra only reads. |
| T35 · WhatsApp | Open [WhatsApp Web](https://web.whatsapp.com/), pair using Linked devices and unlink there. The browser owns its session. |
| T36 · Telegram | Launch telegram-desktop or use [Telegram Web](https://web.telegram.org/). Manage sessions in Telegram. The optional TDLib client is excluded. |
| T37 · Discord | Open the [official browser client](https://discord.com/app) and sign out there. No personal tokens, self-bots or chat API access. No Discord OAuth app is assumed. |
| T38 · Spotify | Supply an eligible public client ID. Register `http://127.0.0.1:8000/callback` and use [PKCE loopback port matching](https://developer.spotify.com/documentation/web-api/concepts/redirect_uri). Request user-read-private, user-library-read and user-read-playback-state. Show up to 20 saved tracks and current playback where permitted. Transport stays in the independent MPRIS module. |
| T42 · Google | Use [Desktop OAuth clients](https://developers.google.com/identity/protocols/oauth2/native-app) in **separate Cloud projects** for Calendar and Gmail so remote grant removal can be independent. Enable each API, configure allowed test users or provider review, and choose the corresponding user-owned client JSON with mode 0600. Keep the files private and outside the repo. Both use openid and email to verify identity. Calendar requests calendar.events.readonly for the [primary agenda](https://developers.google.com/workspace/calendar/api/v3/reference/events/list) over 30 days. Timed events display in local time, all-day dates stay calendar dates. Gmail requests gmail.metadata for [INBOX messagesUnread](https://developers.google.com/workspace/gmail/api/reference/rest/v1/users.labels/get). That scope permits broader metadata access. Only the label count is requested. |

GitHub widgets show the contribution calendar, up to 50 recent repositories, 30 open authored pull requests, assigned issues, requested reviews or notifications per list, and ten Actions runs or releases per selected pin. GraphQL is a fixed viewer query. No workflow dispatch. External clients remain **unverified**. They do not supply identity, private messages or account unread counts.

## Local tools

- **T39** groups retained local notification events by app, subject to Phase 4 history consent. Opening KDE Connect reads up to 16 paired devices from the [native daemon](https://github.com/KDE/kdeconnect-kde/tree/v26.04.2). Supported plugins provide battery and phone notification counts. Confirm each ping, ring, file share or clipboard request. Recheck pairing, reachability and lock state before dispatch. Native pairing and plugin configuration stay in KDE Connect. A dispatched request does not prove delivery.
- **T40** accepts 20 explicit trusted working trees. Refresh runs local Git status with optional locks, filesystem monitoring, hooks, lazy fetching and submodule inspection disabled. Repository-specific Git configuration can still run filters. Add only trusted projects. Select Kate, VS Code, KDevelop or Konsole for direct launch. No automatic Git commands or network sync. GitHub pins are independent.
- **T41** stores up to 1,000 tasks with optional local deadlines, a 64 KiB plain-text notebook and a focus timer. Save notes before changing pages. The persisted absolute deadline includes suspend time. Keep Casandra running for completion notifications. A restarted shell reloads timer state on opening the hub. [Codeforces](https://codeforces.com/apiHelp) uses public user.info on demand with a three-second minimum request gap. No undocumented LeetCode access.
- Notes, tasks, timer, project paths, editor, ten repository pins and disabled switches live in `$XDG_DATA_HOME/casandra/tools-v1.json` (normally under `~/.local/share`). This is private plain text, mode 0600. Avoid secrets. Edits use a same-directory atomic rename. A damaged file blocks edits. Back it up privately before repair. Deleting a project entry only forgets its path.

## Verification

[Implementation 9cb6c1a](https://github.com/Arjunmkandhan/kde-plasma-6-desktop-shell-casandra/commit/9cb6c1a3079550fd92a2e8e8c412593b4795aff3) passed formatting, Clippy, 27 Rust tests and all six native suites locally on Debian 13 with Qt 6.8.2. The reduced build omitted the tray, window protocol and Pulse client. The expanded GitHub test passed in both configurations after regenerating the full build's Qt test metadata. The final full CTest run took 52.57 seconds. No CI was run.

Use the two [Phase 4 Release build configurations](PHASE4.md#reproduce-locally). Run Rust formatting, Clippy with warnings denied, locked release tests and CTest in both. Additional commands for a private session are below. The D-Bus fixture must never run on a real desktop bus.

~~~bash
build/hub-test callback cancellations widgets github persistence gitRead
dbus-run-session -- env CASANDRA_PRIVATE_BUS_TEST=1 build/hub-test privateBus
~~~

- Rust exercises 1,000 tasks, 100 start/pause/resume cycles, input limits, 500 agenda rows and private field removal. Offscreen Qt loads all fourteen pages and creates a local task. Git inspection uses twenty temporary working trees and 100 file writes.
- The transport fixture covers 100 canceled requests, 20 expired sessions, callback mismatch, device slowdown, 401, 429, conditional refresh, 50 repeated Spotify reads, timed and all-day dates, and 20 offline agenda refreshes. Ten repository pins with Actions and release widgets plus five account widgets issued 25 fixture requests across repeated reads. External providers never reached a verified state. Fixture counts measure client behavior only.
- In a network-isolated Linux guest, private D-Bus services exercise locked wallet rejection, credential save/read/delete, separated Calendar and Gmail slots, two paired devices, a ring request, lock and unpair. No real personal data or live account operations.
- **Open acceptance** includes user-authorized registrations and revocation, actual provider quotas and permission denial, official client pairing/reopening, native KWallet and KDE Connect behavior, 500 mixed phone events, sleep/resume, focus, target performance and the [account matrix](ACCOUNTS.md). The target Plasma session and actual registrations were unavailable. No release or physical performance claim.
