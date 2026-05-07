# Claude Code login with OAuth

## How it works

Claude Code opens a listener on a random local port (e.g., `localhost:45227`) and
directs you to an Anthropic auth URL in your browser. After you authorize, the browser
redirects to that `localhost` port with an authorization code. The intent is that 
Claude Code's listener receives the code and exchanges it for an access token.
On that happy path the browser shows an auth complete message once it has finished
talking with Claude Code.

But in a dev container, VS Code only forwards fixed ports — not the dynamic port Claude
Code chose. The redirect fails with "connection refused."
But the code is still visible in the browser's URL bar.
Hence, the below manual fallback path.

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

The auth token is written into `~/.claude`, which is mounted as a named Docker volume:

```
source=claude-code-config-${devcontainerId},target=/home/dev/.claude,type=volume
```

This volume persists across container rebuilds. On every subsequent start, Claude Code
finds the token and skips the OAuth flow entirely — no manual paste required.

## When you'll need to log in again

A new `devcontainerId` means a new empty volume and a new first-login. This happens
when the dev container is created from scratch (e.g., on a different machine, or after
explicitly removing the volume). Build failures that produced a new container ID were
a previous source of repeated first-login pain — with the build stable, this should
be a one-time event per dev container lifetime.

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
remove the whole volume on the host.

The `<id>` suffix is opaque, so when several `claude-code-config-*`
volumes exist, list candidates with creation dates first:

```bash
docker volume ls --filter name=claude-code-config -q \
  | xargs docker volume inspect --format '{{.Name}}  {{.CreatedAt}}'
```

To confirm before removing, open the volume in Docker Desktop's
**Volumes** view (or `cd` to the `Mountpoint` reported by
`docker volume inspect` on Linux) and look under
`projects/-workspace/`. The lines with `promptId` in any `*.jsonl`
transcript contain your past message prompts; reading a few is
usually enough to recognize which project the container worked on.
File modification times in the same directory also show how
recently the volume was used.

Then remove it:

```bash
docker volume rm claude-code-config-<id>
```

The next container start creates an empty volume and triggers the
OAuth flow.

## Related issues

- https://github.com/anthropics/claude-code/issues/20793
- https://github.com/anthropics/claude-code/issues/14528
- https://github.com/anthropics/claude-code/issues/9376
