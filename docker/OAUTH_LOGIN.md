# Claude Code login with OAuth


## Auth crib sheet

To authorize on a machine you want to limit credentials on:

-   On isolated machine
    -   Open browser with URL Claude Code produces.
    -   Pick "Login with email"
    -   Enter email address, just need the address not to log in to it.
    -   Anthropic sends email to that address.
-   On machine with access to that email
    -   View email asking "do you want to authorize?"
    -   Use that email to auth.
    -   Get a short code.
-   On isolated machine
    -   Type short code in originating browser.
    -   Which will ask if you want to authorize
    -   Which will then give a code to copy into Claude code.

## How it works

Claude Code opens a listener on a random local port (e.g., `localhost:45227`) and
directs you to an Anthropic auth URL in your browser. After you authorize, the browser
redirects to that `localhost` port with an authorization code. The intent is that 
Claude Code's listener receives the code and exchanges it for an access token.
On that happy path the browser shows an auth complete message once it has finished
talking with Claude Code.

But the listener is inside the container and the browser is on
the host — there's no port forwarding, so the redirect can't
reach it. The browser shows "connection refused," and the code
is still visible in the URL bar. Hence the manual fallback below.

Sometimes the browser hangs on sending the second URL,
and sometimes it moves to a "here is the code" fallback display.

## First login (manual paste required)

1. Claude Code prints an auth URL — open it in your host browser and authorize.
2. The browser redirects to `localhost:<port>/callback?code=xxx&state=yyy` to reply
    to the container.
    In doing that, it may show
    "connection refused" or the redirect may appear as an easy-copy field.
3. Copy just the `code` value from the URL bar — ignore `state`,
   it should end with `?code=xxx&state=yyy`. 
    Or copy the easy copy field, which shows just the code.
4. Paste it into Claude's prompt when asked.

The `state` parameter is a CSRF nonce Claude Code generated itself; it verifies it
internally and doesn't need you to supply it.

## After first login

The auth token is written into `~/.claude`, which is mounted
as a named Docker volume declared in `compose.yaml`:

```yaml
- type: volume
  source: tlt-claude-config
  target: /home/dev/.claude
```

The name `tlt-claude-config` is stable, so the volume persists
across container rebuilds and `compose down && up`. On every
subsequent start, Claude Code finds the token and skips the
OAuth flow entirely — no manual paste required.

## When you'll need to log in again

A fresh, empty `tlt-claude-config` means a new first-login.
That only happens when you explicitly remove the volume (for
example a different machine, an account switch, or the
"clean slate" recipe below), so for normal use this is a
one-time event per host.

## Forcing a fresh login

Uncommon — the cached token refreshes itself and survives restarts
and rebuilds — but a few deliberate cases want it.

**If needed:** switching Anthropic accounts; suspected token leak;
OAuth in a stuck or corrupted state; testing the first-login path.

**Why this isn't routine:** the token refreshes on its own, so
ordinary expiry never reaches you. The first-login flow above
already covers the "logged out" path; forcing a re-login is a
recovery or account-change tool, not a rotation step.

**How — preserve history.** Inside the running container, the
slash-command pair clears the cached credentials in-process and
re-runs OAuth without touching transcripts:

```
/logout
/login
```

If a residual token survives that, delete the credential file
directly:

```bash
rm ~/.claude/.credentials.json
```

The next Claude Code start sees no token and runs OAuth.

**How — clean slate (wipes all history).** When the goal is a fully
fresh state — corrupt config, or you want transcripts gone too —
remove the whole volume on the host. Bring the container down
first so nothing has the volume held open:

```bash
./tlt down
docker volume rm tlt-claude-config
```

The next `./tlt up -d` creates an empty volume and triggers the
OAuth flow on first run of `claude`.

If older, devcontainerId-suffixed volumes are still on the host
from the pre-compose flow (`claude-code-config-<id>`), list and
remove them the same way once you no longer need their history:

```bash
docker volume ls --filter name=claude-code-config -q
docker volume rm claude-code-config-<id>
```

## Related issues

- https://github.com/anthropics/claude-code/issues/20793
- https://github.com/anthropics/claude-code/issues/14528
- https://github.com/anthropics/claude-code/issues/9376
