# Container firewall

`init-firewall.sh` runs as `postStartCommand` on every container start.
It builds an nftables allowlist that restricts outbound traffic to a
known set of services, then blocks everything else. This document
describes what it does and how to extend it.

For the reasoning behind each design decision relative to the
Anthropic upstream default, see `docs/FIREWALL_HARDENING_WHY.md`.

## Threat model

The firewall prevents the sandboxed environment from making
unauthorized outbound connections — to exfiltrate data, reach attacker
infrastructure, or consume external services. It isn't designed to
defend against an attacker who already has code execution inside the
container; at that point the container is compromised regardless.

The allowlist is conservative but not paranoid. It favors usability
over minimality where the trade-off is acceptable (for example, /24
CIDR blocks for CDN-backed services rather than per-IP rules that
break on CDN rotation).

## Startup sequence

The script runs in six phases. Each `nft -f` apply is atomic — the
whole ruleset succeeds or fails together, and the previous good
ruleset stays live until replaced.

1.  **Failsafe trap installed** — an ERR trap is armed that, on any
    later failure, atomically replaces the `inet filter` table with a
    deny-all-except-loopback ruleset. This guarantees a known-
    restrictive end state even if the script crashes mid-build.
2.  **Network detected** — every resolver IP in `/etc/resolv.conf` is
    read, and the host network /24 is derived from the default route.
    Both are validated as IPv4 literals.
3.  **Bootstrap ruleset applied** — atomic apply of the standard chain
    skeleton (loopback, conntrack, host network, DNS accepts) plus a
    temporary `tcp dport 443` rule so the next phase can fetch GitHub
    `/meta` and resolve domains over HTTPS. On non-first-start the
    rule is narrowed to the cached GitHub CIDRs in
    `/var/cache/firewall/github-meta.json`; first-start with no
    cache uses an unrestricted `tcp dport 443 accept` and records
    the gap in `/run/container-degraded`.
4.  **Allowlist built** — GitHub CIDRs from the `/meta` API (with
    cache fallback) are aggregated, then each domain in the per-domain
    list is resolved with `dig` and the /24 of every returned address
    is collected into a bash array.
5.  **Final ruleset applied** — atomic apply of the production
    ruleset, which drops the bootstrap 443 rule, populates the
    `allowed-domains` set with the collected CIDRs, gates outbound on
    `ip daddr @allowed-domains accept`, and rejects everything else
    with `icmpx type admin-prohibited`.
6.  **Verification** — negative test (`8.8.8.8:443` must be blocked,
    fatal) and positive test (`github.com:443` must be reachable, non-
    fatal warning only). On success the ERR trap is cleared.

## Permanent rules

The final ruleset uses the `inet` family, which covers IPv4 and IPv6
in a single table. All chains have `policy drop`.

| Chain  | Match                                            | Action       | Purpose                                           |
| ------ | ------------------------------------------------ | ------------ | ------------------------------------------------- |
| input  | `ct state established,related`                   | accept       | Return traffic for connections we initiated       |
| input  | `iif "lo"`                                       | accept       | Loopback                                          |
| input  | `ip saddr <host /24>`                            | accept       | Docker host and bridge network                    |
| output | `ct state established,related`                   | accept       | Return traffic for connections we initiated       |
| output | `oif "lo"`                                       | accept       | Loopback                                          |
| output | `ip daddr <host /24>`                            | accept       | Docker host and bridge network                    |
| output | `ip daddr <resolvers> udp dport 53`              | accept       | DNS queries (every resolver from `/etc/resolv.conf`) |
| output | `ip daddr <resolvers> tcp dport 53`              | accept       | DNS queries over TCP (DNSSEC, large responses)    |
| output | `ip daddr @allowed-domains`                      | accept       | Allowlisted services (interval set of /24 blocks) |
| output | (default)                                        | reject icmpx | Everything else                                   |

SSH outbound (port 22) has no dedicated rule. `git@github.com` is
reachable because GitHub's SSH IPs are in the `allowed-domains` set
via the `.git` CIDRs from the `/meta` API. There's no blanket port-22
rule — that would permit SSH to arbitrary hosts. Note: `openssh-
client` isn't installed by default; add it to the Dockerfile if SSH
git remotes are needed.

## Domain allowlist

| Domain                              | Purpose                            |
| ----------------------------------- | ---------------------------------- |
| `api.anthropic.com`                 | Claude API                         |
| `sentry.io`                         | Error reporting (Claude Code)      |
| `statsig.com`                       | Feature flags (Claude Code)        |
| `marketplace.visualstudio.com`      | VS Code extension installs         |
| `vscode.blob.core.windows.net`      | VS Code extension downloads (CDN)  |
| `main.vscode-cdn.net`               | VS Code marketplace.json (CDN)     |
| `ms-vscode.gallerycdn.vsassets.io`  | Extension manifests (Akamai CDN)   |
| `ms-vscode.gallery.vsassets.io`     | Extension gallery API (MS Edge)    |
| `pypi.org`                          | Python package index               |
| `files.pythonhosted.org`            | Python package downloads (CDN)     |

The two `vsassets.io` entries use a publisher-prefixed hostname
(`ms-vscode.…`) as a stable representative — each extension publisher
gets its own subdomain (`anthropic.gallerycdn.…`, `ms-python.gallery.…`,
and so on), but every publisher shares the same upstream CDN /24, so
one resolution covers them all via the script's /24 collapse.

GitHub is handled separately: IP ranges are fetched from
`https://api.github.com/meta` (`.web`, `.api`, `.git` ranges) and
added as CIDRs via `aggregate`. The cache at
`/var/cache/firewall/github-meta.json` plays two roles. As a
fallback, it provides the CIDR list when the live fetch fails (rate
limit, network blip), with a refuse-if-older-than-90-days /
warn-if-older-than-30-days band. As a bootstrap narrowing source,
it's read at the top of Phase 3 so the bootstrap `tcp dport 443`
rule can be restricted to GitHub destinations only — without it
(first-start, or after a failed run wiped the cache), the bootstrap
window opens 443 to any IP and a `firewall WARN` line lands in
`/run/container-degraded`. The cache directory is root-only
(`chmod 700`) so unprivileged users can't pre-plant data that a
future run would pick up.

**Omitted: `update.code.visualstudio.com`** — present in the Anthropic
upstream default but excluded here. VS Code updates are managed by the
host; the container server doesn't need to reach the update endpoint.
The domain also has TTL 0 (Azure Front Door) making DNS resolution
unreliable at container startup, which caused spurious firewall
failures.

Non-GitHub domains are resolved at startup via `dig` and added as /24
CIDR blocks. The `allowed-domains` set uses `flags interval`, which
matches address ranges natively. This handles CDN rotation within the
same provider block without requiring a refetch.

## Adding a domain

Add the domain name to the `for domain in` loop in `init-firewall.sh`.
The script resolves it at startup and adds the /24 CIDR to the
`allowed-domains` set. Rebuild the container (or restart it — the
firewall runs fresh on every start) to pick up the change.

If the domain fails to resolve at startup, the script skips that
domain rather than locking down all traffic, and records the skip in
`/run/container-degraded`. A yellow banner listing the missed domains
is printed at the start of every interactive zsh session so the
affected service doesn't fail mysteriously later.
Verify the domain resolves correctly before adding it.

The marker line tags the failure by severity:

-   `firewall ERROR: NXDOMAIN for <domain> (bad ... entry — remove or fix)` 
    — the name doesn't exist in DNS, so it won't self-heal across
    restarts. Remove or fix the entry in the `for domain in` loop
    in `init-firewall.sh`.
-   `firewall ERROR: no A record for <domain> (likely AAAA-only —
    IPv4-only script can't allowlist)` — the resolver answered
    NOERROR but returned no A records. Almost always means the
    domain is AAAA-only. The script's IPv4-only posture means the
    entry can't be allowlisted as-is; either drop it from the loop,
    front it with a proxy that has an A record, or pin a literal IP.
-   `firewall WARN: failed to resolve <domain> after 3 attempts
    (transient, status=...)` — SERVFAIL or timeout on three
    back-to-back tries with 1 s backoff. The retry loop absorbs the
    cold-resolver race common at container start, so seeing the WARN
    means the resolver was unhappy for ~2 s straight.
    Usually still a flake that self-heals on the next container
    restart. If the same domain keeps appearing across restarts,
    treat it as semi-permanent and investigate the resolver, the
    domain's DNS, or upstream provider state.

To test an allowlist change without waiting for a container rebuild,
run the script directly and inspect the marker file:

```bash
sudo bash .devcontainer/scripts/init-firewall.sh
cat /run/container-degraded   # empty on a fully clean run
```

Mid-session re-runs reuse the cached GitHub CIDRs from the previous
run, so the Phase 3 bootstrap stays narrowed to GitHub during the
re-fetch window — the same posture as a normal container start.

## Verifying fail-closed behavior

The script's `die` helper runs `cleanup_on_error` before exiting,
so any error branch — pre-bootstrap, post-bootstrap, or
post-final — leaves the container in the deny-all-except-loopback
failsafe ruleset.
To verify the failsafe still triggers after changes to the script,
inject a `die` call at the top of the phase you want to test:

```bash
# Edit init-firewall.sh and add at the top of Phase 2, 4, or 6:
die "test injection"

# Rebuild the container, then inspect the resulting ruleset.
# A working failsafe shows only the loopback chain — no
# `tcp dport 443 accept`, no @allowed-domains set match.
sudo nft list ruleset
```

Each phase exercises a different class:
Phase 2 covers a pre-bootstrap failure
(without the trap, this would leave no firewall);
Phase 4 covers a post-bootstrap failure
(without the trap, the wide-open-443 bootstrap rules would stay live);
Phase 6 covers a post-final failure
(verification reaching a destination that should have been blocked).
All three should produce the same loopback-only ruleset.

For an end-to-end check that exercises the real verification path
rather than an injected failure,
add `"dns.google"` to the `for domain in` loop and rebuild.
That brings `8.8.8.8` into the allowlist,
so Phase 6's negative test connects, fires `die`,
and applies the failsafe.
Revert the change after the test.
