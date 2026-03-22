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

## Related issues

- https://github.com/anthropics/claude-code/issues/20793
- https://github.com/anthropics/claude-code/issues/14528
- https://github.com/anthropics/claude-code/issues/9376
