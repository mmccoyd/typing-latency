# Container Firewall

`init-firewall.sh` runs as `postStartCommand` on every container start. It builds an
iptables allowlist that restricts outbound traffic to a known set of services, then
blocks everything else. This document describes what it does and how to extend it.

For the reasoning behind each design decision relative to the Anthropic upstream default,
see `docs/FIREWALL_HARDENING_WHY.md`.

## Threat model

The firewall prevents the sandboxed environment from making unauthorized outbound
connections — to exfiltrate data, reach attacker infrastructure, or consume external
services. It is not designed to defend against an attacker who already has code
execution inside the container; at that point the container is compromised regardless.

The allowlist is conservative but not paranoid. It favors usability over minimality
where the trade-off is acceptable (e.g. /24 CIDR blocks for CDN-backed services rather
than per-IP rules that break on CDN rotation).

## Startup sequence

1. **ERR trap installed** — if anything fails, all iptables/ip6tables policies are set
   to DROP before the script exits. No open window even during a partial failure.
2. **IPv6 locked down** — all IPv6 traffic dropped except loopback. The allowlist is
   IPv4-only.
3. **IPv4 filter and mangle tables flushed** — NAT table is left alone so Docker's
   internal DNS NAT rules keep working.
4. **DROP policies set immediately** — chains default to DROP right after the flush.
5. **Base rules added** — ESTABLISHED/RELATED, loopback, DNS out (restricted to
   configured resolver), host network. No blanket SSH rule — covered by GitHub ipset.
6. **Temporary HTTPS rule added** — allows outbound port 443 while the allowlist is built
   (needed to fetch GitHub IP ranges).
7. **ipset populated** — GitHub CIDRs from their `/meta` API (with cache fallback), plus
   /24 blocks for each domain in the allowlist.
8. **Temporary HTTPS rule removed** — replaced by the ipset match rule.
9. **Verification** — negative test (example.com must be blocked, fatal) and positive test
   (github.com must be reachable, non-fatal warning only).
10. **ERR trap cleared** — normal exit.

## Permanent rules

| Direction | Protocol | Match | Action | Purpose |
|-----------|----------|-------|--------|---------|
| IN + OUT  | any      | state ESTABLISHED,RELATED | ACCEPT | Return traffic for connections we initiated |
| IN + OUT  | any      | interface lo | ACCEPT | Loopback |
| OUT       | UDP+TCP  | dport 53, dst = configured resolver | ACCEPT | DNS queries outbound (resolver detected from /etc/resolv.conf) |
| IN + OUT  | any      | src/dst host network /24 | ACCEPT | Docker host and bridge network |
| OUT       | any      | dst in allowed-domains ipset | ACCEPT | Allowlisted services |
| OUT       | any      | (default) | REJECT icmp-admin-prohibited | Everything else |

SSH outbound (port 22) has no dedicated rule. `git@github.com` is reachable because
GitHub's SSH IPs are included in the `allowed-domains` ipset via the `.git` CIDRs
from the `/meta` API. There is no blanket port-22 rule — that would permit SSH to
arbitrary hosts. Note: `openssh-client` is not installed by default; add it to the
Dockerfile if SSH git remotes are needed.

## Domain allowlist

| Domain | Purpose |
|--------|---------|
| `api.anthropic.com` | Claude API |
| `sentry.io` | Error reporting (Claude Code) |
| `statsig.anthropic.com` | Feature flags (Claude Code) |
| `statsig.com` | Feature flags (Claude Code) |
| `marketplace.visualstudio.com` | VS Code extension installs |
| `vscode.blob.core.windows.net` | VS Code extension downloads (CDN) |
| `pypi.org` | Python package index |
| `files.pythonhosted.org` | Python package downloads (CDN) |

GitHub is handled separately: IP ranges are fetched from `https://api.github.com/meta`
(`.web`, `.api`, `.git` ranges) and added as CIDRs via `aggregate`. A cache at
`/tmp/github-meta-cache.json` is used if the API is unreachable (e.g. rate limited).

**Omitted: `update.code.visualstudio.com`** — present in the Anthropic upstream default but
excluded here. VS Code updates are managed by the host; the container server does not need
to reach the update endpoint. The domain also has TTL 0 (Azure Front Door) making DNS
resolution unreliable at container startup, which caused spurious firewall failures.

Non-GitHub domains are resolved at startup via `dig` and added as /24 CIDR blocks.
This handles CDN rotation within the same provider block without requiring a refetch.

## Adding a domain

Add the domain name to the `for domain in` loop in `init-firewall.sh`. The script
will resolve it at startup and add the /24 CIDR to the ipset. Rebuild the container
(or restart it — the firewall runs fresh on every start) to pick up the change.

If the domain fails to resolve at startup, the script exits and the ERR trap locks
down all traffic. Verify the domain resolves correctly before adding it.
