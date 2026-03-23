# Firewall Rationale

This document explains the design decisions in `init-firewall.sh` — why each hardening measure exists and how it relates to the original Anthropic implementation.

## Origin

This script was inherited from [Anthropic's default Claude Code devcontainer](https://github.com/anthropics/claude-code/tree/main/.devcontainer). The original is a pragmatic V1 firewall optimized for simplicity and happy-path correctness. Every issue addressed here exists in Anthropic's upstream. Their design choices were reasonable for an initial release; the changes below add defense-in-depth and robustness without changing the fundamental approach.

## Threat model

The firewall prevents Claude Code and other sandboxed processes from making unauthorized outbound network requests. It is **not** designed to withstand active network adversaries or defend against an attacker who already has code execution inside the container. The allowlist is intentionally conservative but not paranoid — it favors usability over minimality where the security trade-off is acceptable.

## Changes from the Anthropic original

### ERR trap (failsafe lockdown)

**What changed:** Added an ERR trap that sets all iptables/ip6tables policies to DROP if the script fails at any point.

**Why the original didn't have this:** Anthropic's script is linear — flush everything, build rules, set DROP policies at the end. This structure is the simplest way to write a firewall script and works when the happy path succeeds, which it almost always does (DNS and GitHub API are available at container startup).

**Why we added it:** The flush at the top of the script resets chain policies to ACCEPT (iptables behavior when chains are flushed). If anything between the flush and the policy-set fails — a DNS resolution timeout, GitHub API rate limit, a typo in a new domain — `set -e` causes the script to exit with policies still at ACCEPT. The container would have no firewall at all. The ERR trap costs one function definition and closes this window completely.

### IPv6 lockdown

**What changed:** Added ip6tables rules to DROP all IPv6 traffic except loopback.

**Why the original didn't have this:** Docker's default bridge network is IPv4-only. Enabling IPv6 requires explicit daemon configuration (`--ipv6` flag or `enable_ipv6: true` in compose). In the standard devcontainer/Codespaces environment Anthropic targets, IPv6 connectivity simply isn't available.

**Why we added it:** Defense in depth. The ip6tables rules cost nothing (six commands, no maintenance burden) and close a potential bypass if the Docker daemon configuration ever changes, if the container runs on a host with IPv6 enabled, or if a future Docker version changes the default. The allowlist is IPv4-only, so there is no reason to permit any IPv6 egress.

### Skip NAT flush (Docker DNS preservation)

**What changed:** Removed the NAT table flush and the Docker DNS save/restore logic. Only the filter and mangle tables are flushed.

**Why the original did it the other way:** Anthropic's script flushed all tables (filter, nat, mangle) for a clean slate, then restored Docker's internal DNS NAT rules by capturing them with `iptables-save`, parsing the output, and replaying it through `xargs -L 1 iptables -t nat`. This works because `iptables-save` has a well-defined output format and Docker's DNS rules are simple (no special characters).

**Why we changed it:** The save/restore dance is unnecessary complexity. This script never adds NAT rules — the only NAT rules in the container are Docker's DNS NAT entries. By simply not flushing the NAT table, Docker's rules remain intact with zero risk of replay failure. If a future version of the script needs to add NAT rules, the flush can be reintroduced with the save/restore logic.

### Rule ordering (ESTABLISHED,RELATED first)

**What changed:** Moved ESTABLISHED,RELATED to the first position in both INPUT and OUTPUT chains.

**Why the original had them last:** Anthropic's script appends rules with `-A` as it goes through the script logic. ESTABLISHED,RELATED was appended after the ipset match and before the REJECT, which is where it naturally ended up in the linear script flow. For a single-user container with minimal traffic, the performance difference is immeasurable.

**Why we changed it:** Correct ordering is free. Every packet on an established TCP connection (which is most traffic — ongoing SSH sessions, HTTP downloads, API calls) traverses every rule before it until it hits ESTABLISHED. Putting it first means the hot path matches on the first rule. More importantly, it's the idiomatic iptables pattern and makes the rule set easier to audit.

### DNS inbound rule removal

**What changed:** Removed the explicit DNS inbound rule (`-A INPUT -p udp --sport 53 -j ACCEPT`). DNS responses are now handled by the ESTABLISHED,RELATED rule.

**Why the original had it:** Anthropic used an open source-port-53 rule for DNS while using stateful matching for SSH on the very next line. This inconsistency was likely caution about UDP conntrack — UDP "connections" in the kernel's connection tracker are synthetic (based on source/dest IP+port tuples and timeouts, not protocol handshakes). Some operators avoid stateful UDP rules to prevent edge cases.

**Why we removed it:** The open `sport 53` rule accepts ANY UDP packet with source port 53, regardless of whether it's a response to a query the container initiated. An attacker on the same network could craft UDP packets from port 53 to inject data. Modern kernel UDP conntrack works reliably for DNS — it tracks the outbound query and only accepts matching responses. The SSH rule in the original already relied on this mechanism for TCP, so extending it to UDP DNS is consistent.

### /24 CIDR expansion for non-GitHub domains

**What changed:** Non-GitHub domains (api.anthropic.com, pypi.org, etc.) are resolved to /24 CIDR blocks instead of individual IPs.

**Why the original used individual IPs:** Anthropic resolves each domain once via `dig` and adds the exact IPs returned. This is the most restrictive approach and works because the script reruns on every container start (`postStartCommand`), refreshing IPs each time.

**Why we broadened to /24:** CDN-backed services (pypi.org, files.pythonhosted.org, vscode.blob.core.windows.net) rotate IPs constantly. A `dig` at startup captures one set of IPs, but the CDN may route subsequent requests to different IPs within the same session, breaking downloads mid-session. Expanding to /24 covers the CDN provider's nearby allocation block. This broadens each domain's allowance from 1 IP to 256 IPs — acceptable for this threat model. An attacker who can already execute code in the container has access to the allowed domains regardless; the firewall's purpose is preventing unauthorized *destinations*, not restricting within an allowed provider's IP space.

### GitHub API response caching

**What changed:** The GitHub `/meta` API response is cached to `/tmp/github-meta-cache.json`. If the API call fails (rate limit, network issue), the script falls back to the cached data.

**Why the original didn't cache:** Anthropic's approach — one unauthenticated API call per container start — works fine for normal usage (start a container, work for hours). Rate limiting (60 requests/hour for unauthenticated calls) only becomes an issue during rapid iteration on the devcontainer configuration itself.

**Why we added caching:** During devcontainer development, it's common to rebuild or restart the container many times in quick succession. Hitting the rate limit causes the script to fail, which with the new ERR trap means a complete lockdown. The cache survives container restarts (though not rebuilds, since `/tmp` is ephemeral). The `-f` flag on curl ensures HTTP errors (like 403 rate limit responses) cause curl to return non-zero instead of passing the error JSON body through as if it were valid data.

### Verification improvements

**What changed:** The positive connectivity test (checking that allowed domains are reachable) now uses a TCP connect test via `/dev/tcp` instead of a full `curl` to `api.github.com/zen`, and is non-fatal (warning instead of `exit 1`). The negative test (example.com must be unreachable) remains fatal.

**Why the original used curl:** Simple and intuitive — if `curl` to GitHub works, the firewall is correctly allowing traffic.

**Why we changed it:** The `curl api.github.com/zen` test consumes a GitHub API rate limit request on every container start. It could also fail transiently if GitHub rotated IPs between when they were fetched for the ipset and when verification runs. A TCP connect test (`/dev/tcp/github.com/443`) verifies network-level reachability without consuming API quota. Making it non-fatal acknowledges that transient connectivity issues during verification don't mean the firewall is misconfigured — the IPs are in the ipset and will work once the CDN stabilizes.

### Bootstrap HTTPS rule

**What changed:** A temporary `OUTPUT -p tcp --dport 443 -j ACCEPT` rule is added before domain resolution and deleted afterward.

**Why this is needed:** With DROP policies set immediately after flush (the ERR trap fix), the script itself can't reach the GitHub API or resolve domains over HTTPS without temporary outbound access. This rule is inserted before resolution begins and deleted as soon as the ipset is populated. The window is small and runs during `postStartCommand` before user code executes.

### DNS restriction to configured resolver

**What changed:** DNS outbound (UDP and TCP port 53) is now restricted to the resolver
address detected from `/etc/resolv.conf`, rather than allowing port 53 to any destination.

**Why the original allowed any destination:** A blanket `--dport 53` rule is the simplest
approach and works for all Docker configurations without needing to inspect the container's
network setup.

**Why we restricted it:** An unrestricted port-53 rule is a DNS tunneling vector — an
attacker with code execution could exfiltrate data by encoding it in DNS queries to an
attacker-controlled resolver. Restricting to the configured resolver closes this without
affecting normal operation. The resolver is detected dynamically (`awk '/^nameserver/'
/etc/resolv.conf`) rather than hardcoded, so it works for both Docker Desktop
(`192.168.x.x`) and Docker Engine (`127.0.0.11`). Both UDP and TCP port 53 are allowed —
TCP is needed for large DNS responses (DNSSEC, large zone replies).

### SSH blanket rule removal

**What changed:** Removed the unconditional `OUTPUT -p tcp --dport 22 -j ACCEPT` rule.

**Why the original had it:** SSH access to GitHub (`git@github.com`) is a common workflow.
A blanket port-22 rule is the simplest way to enable it.

**Why we removed it:** A blanket port-22 rule allows SSH to *any* host — not just GitHub.
This is an unnecessary exfiltration vector (SSH can tunnel arbitrary data). GitHub's SSH
IPs are already in the `allowed-domains` ipset via the `.git` CIDR ranges from the
`/meta` API, so `git@github.com` works without the blanket rule. Additionally,
`openssh-client` is not installed in this image, so the rule was never functional anyway.
If SSH git remotes are ever needed, add `openssh-client` to the Dockerfile; the firewall
already covers GitHub SSH destinations.

## What we kept unchanged

- **ipset with hash:net** — correct tool for CIDR-based allowlisting
- **GitHub IP ranges from /meta API** — the only reliable way to get GitHub's IP ranges (they publish them specifically for firewall use)
- **`aggregate` for CIDR deduplication** — reduces ipset entries and handles overlapping ranges
- **Domain allowlist** — same set of domains (Anthropic services, VS Code marketplace, PyPI)
- **REJECT with icmp-admin-prohibited** — gives immediate feedback instead of silent timeout
- **`set -euo pipefail` and input validation** — strict error handling and IP/CIDR format checks
