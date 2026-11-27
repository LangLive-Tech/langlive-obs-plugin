# Login refresh (refresh token)

English | [繁體中文](TOKEN-REFRESH.zh-TW.md)

Status: implemented (1.0.12), to be tested on the QA backend. Progress is tracked in [TODO.md](TODO.md#backend-api-integration).

## Goals

- A streamer logs in again about every 3 weeks instead of every week
- Refreshing must never leave the plugin unable to end a live

## Backend rules (`POST token/refresh`)

- `sms/login` and `qrcode/verify` return a `refresh_token` next to the `authorization_token`
- `token/refresh` takes the `refresh_token` in the body, without `X-Authorization-Token`, and returns a new
  `authorization_token` and `refresh_token`
- A token is valid 7 days, then has a 2-day grace period in which only `streaming/close` accepts it; every other call
  answers 99303
- A refresh is possible within 9 days of issue, at most 3 times per login, so one login lasts about 30 days at most
- Every refresh issues a new pair, **revokes the old `authorization_token`** at once (confirmed by the backend
  developer on 2026-11-27; not in the API document), and invalidates the old `refresh_token`. **Using an old `refresh_token`
  again is taken as theft: every token of that login stops working**
- Failures: 99303 (invalid, used, older than 9 days, 3 refreshes done, logged out, account deleted), 99302 (no longer
  allowed to stream from OBS)
- Checked on the QA backend (2026-11-27): an unknown `refresh_token` answers 99303 with `data` as an empty array
  (`[]`, not `{}`), a missing one 19; the plugin must accept either shape
- No refresh after logout; an old token without a `refresh_token` needs a new login once it expires

## Storage

- The existing `session-token` item in the system's secure storage (macOS keychain / Windows Credential Manager)
  holds JSON instead of the bare token:

  ```json
  {"token": "...", "refresh_token": "...", "issued_at": 1764201600}
  ```

  - `issued_at`: when the plugin received this token (Unix seconds, local clock), to tell how old it is
  - All three are in one item and written at once, so the token and the `refresh_token` never get out of step
  - The item's name stays the same; the uninstallers need no change
- An item saved by an older version holds the bare token (not JSON): it is read as a login without a
  `refresh_token`, used until it expires, then the streamer logs in again
- `session.json` is unchanged (nickname only)
- Neither the token nor the `refresh_token` is ever written to the log or the diagnostics export

## Login

- Both the phone and the QR code login read `data.refresh_token` and store it with the token, `issued_at` now
- A response without a `refresh_token` logs in as before, without refresh

## When to refresh

Only while **no plugin live** is running: before Go Live, or when nothing is live. A refresh revokes the old token, so
refreshing during a live would force the close onto the new one; without it the live keeps the token it started with,
and after expiry the grace period still lets the plugin end it for 2 days.

### 1. On Go Live (proactive)

Before the first call of going live (`streaming/info`):

- With a `refresh_token`, and a token **at least 5 days old**: refresh first, then go live
- Younger, or no `refresh_token`: go live without refreshing

| Refresh result | Then |
|---|---|
| Success | Store the new token and `refresh_token`, `issued_at` now; go live with the new token |
| 99303 / 99302 | Log out with the session-expired notice, as today; no live |
| Network or other error | Log a warning and go live with the old token (valid until day 7); try again on the next Go Live |

A refused refresh means a new login even while the current token is still valid (e.g. Go Live on day 20, after the
3 refreshes): no live with the old token (decided on 2026-11-27).

Only after 5 days because a login can be refreshed 3 times: refreshing on every Go Live would use them up in 3 days
for a streamer who goes live daily.

### 2. On 99303 (reactive)

While no plugin live is running, when any call with the token answers 99303 (the saved-login check when OBS starts,
opening the go-live dialog, saving, uploading a cover, the calls of going live):

- With a `refresh_token`: refresh once
  - Success: store the new pair and send the failed call once more with the new token; if that answers 99303 too,
    log out (at most one refresh per call)
  - Refused (99303 / 99302): log out, as today
  - Not sent or no answer (network): keep the login; the call reports the network error, and the next call tries again
- Without a `refresh_token`: log out, as today

This covers a token that expired because the streamer did not go live for 7 days or more: the saved-login check when
OBS starts (`streaming/info`) answers 99303 in the grace period too, and without a refresh the streamer would be logged
out before pressing Go Live.

99302 logs out without a refresh (the account may no longer stream from OBS; a refresh would be refused).

### Calls sent before a refresh

A refresh revokes the old token, so a call sent before it and answered after it (e.g. a cover still uploading when the
streamer presses Go Live) answers 99303. When a call answers 99303 and the token it sent is no longer the current one,
the token has been replaced already: send it once more with the current token, with neither a refresh nor a logout.
Another refresh would use the invalidated `refresh_token`, be taken as theft, and end the login.

### 3. Never

- During a plugin live (including once `streaming/start` is sent): no refresh; 99303 follows today's rules (the live
  goes on and is closed after the next login)
- On logout

### One refresh at a time

A call that needs a refresh while one is in progress waits for its result instead of sending another: using the old
`refresh_token` a second time would end the whole login.

## Risk

If a refresh response is lost (the backend issued a new pair, the plugin never got it), the plugin's token is revoked
and its `refresh_token` invalid. The next call answers 99303, the refresh is taken as theft, the login ends, and the
streamer logs in once more. On Go Live, that means no live this time.

Since refreshes happen only while no plugin live is running, this never leaves the plugin unable to end a live. The one
exception is a live left open by the last OBS session at start-up: once the login ends, it is closed after the next
login, as today.

## Expected effect

| Streamer | Result |
|---|---|
| Goes live daily | Refreshed on days 0, 5, 10, 15; the last token expires on day 22: a login about every 3 weeks |
| No live for 7 to 9 days | Refreshed when OBS starts, no login needed |
| OBS not opened for over 9 days | Logs in again (the backend refuses the refresh) |
| Always | A new login after about 30 days at most (backend limit) |

## UI

No new strings or screens. A successful refresh is invisible; a failed one shows today's session-expired notice.

## Tests

- core / app unit tests (fake API)
  - Login stores the `refresh_token` and `issued_at`; a response without a `refresh_token` logs in as before
  - Go Live: no refresh under 5 days; at 5 days, refresh first and go live with the new token; refresh 99303 logs out
    without a live; a network error goes live with the old token
  - 99303: after a successful refresh the call is sent once more with the new token; a refused refresh logs out, one
    not sent keeps the login; a second 99303 logs out without another refresh; no refresh on 99302
  - No refresh on 99303 during a live
  - A call sent before a refresh that answers 99303 is sent again with the new token, without a refresh or logout
  - Two calls needing a refresh at once send one refresh
  - The old format (a bare token) is read as a login without a `refresh_token`
- On the QA backend: log in, set `issued_at` to under and over 5 days ago and go live, the old token answers 99303
  after a refresh, refresh refused after logout
