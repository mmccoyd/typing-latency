# Firewall rationale

This document explains the design decisions in `init-firewall.sh` —
why each hardening measure exists and how it relates to the original
Anthropic implementation.

## Origin

This script was inherited from
[Anthropic's default Claude Code devcontainer](https://github.com/anthropics/claude-code/tree/main/.devcontainer).
The original is a pragmatic V1 firewall optimized for simplicity and
happy-path correctness. Every issue addressed here exists in
Anthropic's upstream. Their design choices were reasonable for an
initial release; the changes below add defense-in-depth and
robustness without changing the fundamental approach.

## Threat model

The firewall prevents Claude Code and other sandboxed processes from
making unauthorized outbound network requests. It's **not** designed
to withstand active network adversaries or defend against an attacker
who already has code execution inside the container. The allowlist is
intentionally conservative but not paranoid — it favors usability
over minimality where the security trade-off is acceptable.

## What the nftables port subsumed

The script was ported from `iptables` + `ip6tables` + `ipset` to
`nftables`. Three of the hardening measures listed below are now
provided structurally by nftables itself and no longer need bespoke
script logic:

-   **IPv6 lockdown** — nftables's `inet` family covers IPv4 and IPv6
    in a single table. The default-drop policy on the `inet filter`
    chains applies to both address families, so there's no separate
    `ip6tables` wrangling.
-   **NAT-table preservation** — nftables and the legacy `iptables`
    NAT table live in different kernel subsystems. The script only
    touches `inet filter`, so Docker's NAT rules are untouched
    automatically. The save/restore dance the original Anthropic
    script did for the iptables NAT table isn't needed at all.
-   **Atomic ruleset application** — every `nft -f` apply is atomic:
    the whole ruleset succeeds or fails together, and the previous
    good ruleset stays live until replaced. There's no
    flush-then-rebuild window where the firewall is partially open.

The ERR trap (below) is still needed despite atomic apply, because
the bootstrap ruleset opens `tcp dport 443` for the fetch window. If
the script crashes between the bootstrap apply and the final apply,
that bootstrap ruleset stays live with 443 open — the trap installs a
deny-all-except-loopback ruleset to close that window.

## Changes from the Anthropic original

### ERR trap (failsafe lockdown)

**What changed:** Added an ERR trap that, on any failure below,
atomically replaces the `inet filter` table with a deny-all-except-
loopback ruleset.

**Why the original didn't have this:** Anthropic's script is linear
— flush everything, build rules, set DROP policies at the end. This
structure is the simplest way to write a firewall script and works
when the happy path succeeds, which it almost always does (DNS and
GitHub API are available at container startup).

**Why we added it:** With nftables, atomic apply means a half-built
ruleset can never be visible. But the script applies two distinct
rulesets in sequence: the bootstrap ruleset (Phase 3, with `tcp
dport 443 accept` open so the next phase can fetch GitHub `/meta`),
then the final ruleset (Phase 5, with the bootstrap 443 dropped and
the allowed-domains set match in its place). A crash between those
two applies — a DNS resolution timeout, GitHub API rate limit, a typo
in a new domain — would otherwise leave the bootstrap ruleset live,
with 443 open to anywhere. The trap closes that window.

### Rule ordering (ESTABLISHED,RELATED first)

**What changed:** `ct state established,related accept` is the first
rule in both input and output chains.

**Why the original had them last:** Anthropic's iptables script
appends rules with `-A` as it walks through the script logic. The
ESTABLISHED,RELATED rule was appended after the ipset match and
before the REJECT, which is where it naturally ended up in the linear
script flow. For a single-user container with minimal traffic, the
performance difference is immeasurable.

**Why we changed it:** Correct ordering is free. Every packet on an
established TCP connection (which is most traffic — ongoing SSH
sessions, HTTP downloads, API calls) traverses every rule before it
until it hits the conntrack rule. Putting it first means the hot path
matches on the first rule. More importantly, it's the idiomatic
pattern and makes the rule set easier to audit.

### DNS inbound rule removal

**What changed:** Removed the explicit DNS inbound rule (`-A INPUT -p
udp --sport 53 -j ACCEPT`). DNS responses are now handled by the
`ct state established,related` rule.

**Why the original had it:** Anthropic used an open source-port-53
rule for DNS while using stateful matching for SSH on the very next
line. This inconsistency was likely caution about UDP conntrack — UDP
"connections" in the kernel's connection tracker are synthetic (based
on source/dest IP+port tuples and timeouts, not protocol handshakes).
Some operators avoid stateful UDP rules to prevent edge cases.

**Why we removed it:** The open `sport 53` rule accepts any UDP
packet with source port 53, regardless of whether it's a response to
a query the container initiated. An attacker on the same network
could craft UDP packets from port 53 to inject data. Modern kernel
UDP conntrack works reliably for DNS — it tracks the outbound query
and only accepts matching responses. The SSH rule in the original
already relied on this mechanism for TCP, so extending it to UDP DNS
is consistent.

### /24 CIDR expansion for non-GitHub domains

**What changed:** Non-GitHub domains (api.anthropic.com, pypi.org,
and so on) are resolved to /24 CIDR blocks instead of individual IPs.

**Why the original used individual IPs:** Anthropic resolves each
domain once via `dig` and adds the exact IPs returned. This is the
most restrictive approach and works because the script reruns on
every container start (from `entrypoint.sh`), refreshing IPs each time.

**Why we broadened to /24:** CDN-backed services
(pypi.org and files.pythonhosted.org) rotate IPs constantly.
A `dig` at startup captures one set of IPs, but the CDN
may route subsequent requests to different IPs within the same
session, breaking downloads mid-session. Expanding to /24 covers the
CDN provider's nearby allocation block. This broadens each domain's
allowance from 1 IP to 256 IPs — acceptable for this threat model.
An attacker who can already execute code in the container has access
to the allowed domains regardless; the firewall's purpose is
preventing unauthorized *destinations*, not restricting within an
allowed provider's IP space.

The `allowed-domains` set uses `flags interval`, which matches CIDR
ranges natively — so each /24 is a single set element rather than
256 individual entries.

### GitHub API response caching

**What changed:** The GitHub `/meta` API response is cached to
`/var/cache/firewall/github-meta.json`. If the API call fails (rate
limit, network issue), the script falls back to the cached data.

**Why the original didn't cache:** Anthropic's approach — one
unauthenticated API call per container start — works fine for normal
usage (start a container, work for hours). Rate limiting (60
requests/hour for unauthenticated calls) only becomes an issue during
rapid iteration on the devcontainer configuration itself.

**Why we added caching:** During devcontainer development, it's
common to rebuild or restart the container many times in quick
succession. Hitting the rate limit causes the script to fail, which
with the ERR trap means a complete lockdown. The cache survives
container restarts (and rebuilds, since `/var/cache/firewall`
persists across container lifecycle within the same image instance).
The `-f` flag on curl ensures HTTP errors (like 403 rate limit
responses) cause curl to return non-zero instead of passing the error
JSON body through as if it were valid data. The cache directory is
`chmod 700` so unprivileged users can't pre-plant data a future run
would consume.

### Verification improvements

**What changed:** The positive connectivity test (checking that
allowed domains are reachable) now uses a TCP connect test via
`/dev/tcp` instead of a full `curl` to `api.github.com/zen`, and is
non-fatal (warning instead of `exit 1`). The negative test
(`8.8.8.8:443` must be unreachable) remains fatal.

**Why the original used curl:** Simple and intuitive — if `curl` to
GitHub works, the firewall is correctly allowing traffic.

**Why we changed it:** The `curl api.github.com/zen` test consumes a
GitHub API rate limit request on every container start. It could
also fail transiently if GitHub rotated IPs between when they were
fetched for the allowed-domains set and when verification runs. A TCP
connect test (`/dev/tcp/github.com/443`) verifies network-level
reachability without consuming API quota. Making it non-fatal
acknowledges that transient connectivity issues during verification
don't mean the firewall is misconfigured — the IPs are in the set
and will work once the CDN stabilizes.

### Bootstrap HTTPS rule

**What changed:** A temporary `tcp dport 443` rule is included in the
Phase 3 bootstrap ruleset and dropped in the Phase 5 final ruleset.
On non-first-start the rule is narrowed via a `bootstrap-gh` named
set to the GitHub CIDRs cached from the previous run; first-start
with no cache falls back to an unrestricted `tcp dport 443 accept`
and records the gap in `/run/container-degraded`.

**Why this is needed:** With chains defaulting to `policy drop`, the
script itself can't reach the GitHub API or resolve domains over
HTTPS without temporary outbound access. The bootstrap apply opens
443 for the fetch window; the final apply replaces it with the
allowed-domains set match. The window is small and runs early in
`entrypoint.sh`, before user code executes.

**Why narrow it with the cache:** Phase 4's only outbound HTTPS
request is `curl https://api.github.com/meta` — the per-domain digs
ride the DNS rules above, and the per-domain endpoints themselves
(`pypi.org`, `sentry.io`, and so on) aren't contacted until runtime
after Phase 5 has added their `/24` blocks to `allowed-domains`. So GitHub is
the only 443 destination the bootstrap window strictly needs. On a
non-first-start the previous run already cached those CIDRs, so the
bootstrap can grant 443 to them only and deny everything else for
the few seconds Phase 4 runs. That closes the
"bootstrap-window 443 wide-open" exposure for the high-frequency
case (every container restart) at the cost of a few extra lines in
Phase 3 and a `bootstrap-gh` named set. First-start has no cache
yet, so it keeps the original wide-open behavior; the gap is
visible via `mark_degraded` rather than silent.

### DNS restriction to configured resolver

**What changed:** DNS outbound (UDP and TCP port 53) is restricted to
the resolver addresses detected from `/etc/resolv.conf`, rather than
allowing port 53 to any destination.

**Why the original allowed any destination:** A blanket `--dport 53`
rule is the simplest approach and works for all Docker configurations
without needing to inspect the container's network setup.

**Why we restricted it:** An unrestricted port-53 rule is a DNS
tunneling vector — an attacker with code execution could exfiltrate
data by encoding it in DNS queries to an attacker-controlled
resolver. Restricting to the configured resolvers closes this without
affecting normal operation. Every `nameserver` line in
`/etc/resolv.conf` is read and validated, then rendered as an
nftables anonymous set in the DNS rule. Reading every line — not
just the first — keeps DNS working if the host configured a
secondary and the primary fails mid-session. Detection is dynamic
rather than hardcoded, so it adapts to whatever resolver the host
exposes — Docker Engine's embedded DNS is `127.0.0.11`. Both UDP and TCP
port 53 are allowed — TCP is needed for large DNS responses (DNSSEC,
large zone replies).

### VS Code domain removal

**What changed:** Removed the VS Code marketplace, extension CDN,
and update domains from the per-domain allowlist —
`marketplace.visualstudio.com`,
`vscode.blob.core.windows.net`,
`main.vscode-cdn.net`,
`ms-vscode.gallerycdn.vsassets.io`,
`ms-vscode.gallery.vsassets.io`,
and the already-omitted `update.code.visualstudio.com`.

**Why the original had them:** Anthropic's default flow runs a
VS Code server inside the container. The server needs marketplace
and CDN reachability to install and update extensions, and the
update endpoint to check for VS Code itself. Without those
allowances, every container start triggers a long extension-install
failure path with `EHOSTUNREACH` retries.

**Why we removed them:** This project decouples the editor from the
container. The host editor opens the workspace as a plain folder
over the bind mount; no VS Code server runs inside the container,
so marketplace and extension CDNs are unreachable destinations the
container has no reason to call. Removing them also drops the
`update.code.visualstudio.com` TTL-0 DNS flake that previously
caused spurious firewall failures at container startup. See
`dev_docs/container_use.md` for the decouple rationale and the
host↔container channels that remain.

### SSH blanket rule removal

**What changed:** Removed the unconditional `OUTPUT -p tcp --dport 22
-j ACCEPT` rule.

**Why the original had it:** SSH access to GitHub (`git@github.com`)
is a common workflow. A blanket port-22 rule is the simplest way to
enable it.

**Why we removed it:** A blanket port-22 rule allows SSH to *any*
host — not just GitHub. This is an unnecessary exfiltration vector
(SSH can tunnel arbitrary data). GitHub's SSH IPs are already in the
`allowed-domains` set via the `.git` CIDR ranges from the `/meta`
API, so `git@github.com` works without the blanket rule.
Additionally, `openssh-client` isn't installed in this image, so the
rule was never functional anyway. If SSH git remotes are ever needed,
add `openssh-client` to the Dockerfile; the firewall already covers
GitHub SSH destinations.

## What we kept unchanged

-   **CIDR-based allowlisting** — the right shape for this problem.
    The original used `ipset hash:net`; the port uses an nftables set
    with `flags interval`, which serves the same role.
-   **GitHub IP ranges from /meta API** — the only reliable way to
    get GitHub's IP ranges (they publish them specifically for
    firewall use)
-   **`aggregate` for CIDR deduplication** — reduces set entries and
    handles overlapping ranges
-   **Domain allowlist** — same set of domains (Anthropic services,
    PyPI)
-   **Reject with `icmpx admin-prohibited`** — gives immediate
    feedback instead of silent timeout
-   **`set -euo pipefail` and input validation** — strict error
    handling and IP/CIDR format checks
