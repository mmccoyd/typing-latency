#!/bin/bash
set -euo pipefail
IFS=$'\n\t'

# init-firewall.sh — devcontainer outbound allowlist firewall.
#
# Runs as postStartCommand on every container start. Builds an iptables
# allowlist that restricts outbound traffic to a known set of services,
# then blocks everything else.
#
# See FIREWALL.md for the rule reference and the full domain allowlist.
# See docs/FIREWALL_HARDENING_WHY.md for the design rationale relative
# to the Anthropic upstream default.
#
# Phases:
#   1) Lockdown        — ERR trap, IPv6 down, IPv4 flush, default DROP
#   2) Base rules      — ESTABLISHED, loopback, DNS, host network
#   3) Bootstrap       — temporary HTTPS-out rule for the setup window
#   4) Allowlist build — GitHub /meta + per-domain dig into ipset
#   5) Finalize        — drop temp rule, add ipset match + REJECT default
#   6) Verify          — negative test (must block) + positive test (warn)

# ============================================================
# Helpers
# ============================================================

# Match a literal IPv4 address (four dotted octets, no CIDR suffix).
# Anything we got from DNS or `ip route` is sanity-checked before being
# fed to iptables — a malformed value would either fail the rule or,
# worse, match unintended traffic.
validate_ipv4() {
    [[ "$1" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]
}

# Match a literal IPv4 CIDR (a.b.c.d/n). Used on each entry from
# GitHub's /meta API before adding it to the ipset.
validate_cidr() {
    [[ "$1" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}/[0-9]{1,2}$ ]]
}

# Collapse an IPv4 address to its /24 block, e.g. 1.2.3.4 → 1.2.3.0/24.
# The /24 (vs. a single host) lets CDN rotation within the same provider
# block keep working mid-session.
to_slash24() {
    echo "$1" | sed 's/\.[0-9]*$/.0\/24/'
}

# ============================================================
# Phase 1 — Lockdown
# ============================================================

# Failsafe: if any step below fails, slam every chain to DROP before
# exiting. The flush further down resets policies to ACCEPT, so a
# mid-script error without this trap could leave the container fully
# open.
cleanup_on_error() {
    echo "FATAL: Firewall setup failed — locking down all traffic."
    iptables -P INPUT DROP 2>/dev/null || true
    iptables -P OUTPUT DROP 2>/dev/null || true
    iptables -P FORWARD DROP 2>/dev/null || true
    ip6tables -P INPUT DROP 2>/dev/null || true
    ip6tables -P OUTPUT DROP 2>/dev/null || true
    ip6tables -P FORWARD DROP 2>/dev/null || true
}
trap cleanup_on_error ERR

# IPv6: block everything except loopback. The allowlist is IPv4-only,
# so any IPv6 egress would be unconstrained.
ip6tables -F
ip6tables -X
ip6tables -P INPUT DROP
ip6tables -P FORWARD DROP
ip6tables -P OUTPUT DROP
ip6tables -A INPUT -i lo -j ACCEPT
ip6tables -A OUTPUT -o lo -j ACCEPT

# IPv4: flush filter and mangle but leave NAT alone — Docker's internal
# DNS NAT entries live there and this script never adds NAT rules of
# its own.
iptables -F
iptables -X
iptables -t mangle -F
iptables -t mangle -X
ipset destroy allowed-domains 2>/dev/null || true

# Set DROP policies immediately after flush — no open window.
iptables -P INPUT DROP
iptables -P FORWARD DROP
iptables -P OUTPUT DROP

# ============================================================
# Phase 2 — Base rules
# ============================================================

# ESTABLISHED first (hot path): handles return traffic for every
# outbound connection initiated below, including DNS responses.
iptables -A INPUT -m state --state ESTABLISHED,RELATED -j ACCEPT
iptables -A OUTPUT -m state --state ESTABLISHED,RELATED -j ACCEPT

# Loopback.
iptables -A INPUT -i lo -j ACCEPT
iptables -A OUTPUT -o lo -j ACCEPT

# DNS outbound, restricted to the configured resolver — prevents DNS
# tunneling to an attacker-controlled resolver. The resolver is detected
# from /etc/resolv.conf, so this works on Docker Desktop (192.168.x.x)
# and Docker Engine (127.0.0.11) alike. Responses ride ESTABLISHED above.
DNS_SERVER=$(awk '/^nameserver/ {print $2; exit}' /etc/resolv.conf)
if [ -z "$DNS_SERVER" ]; then
    echo "ERROR: Failed to detect DNS server from /etc/resolv.conf"
    exit 1
fi
if ! validate_ipv4 "$DNS_SERVER"; then
    echo "ERROR: Invalid DNS server IP: $DNS_SERVER"
    exit 1
fi
echo "DNS server detected as: $DNS_SERVER"
iptables -A OUTPUT -p udp --dport 53 -d "$DNS_SERVER" -j ACCEPT
iptables -A OUTPUT -p tcp --dport 53 -d "$DNS_SERVER" -j ACCEPT

# SSH outbound has no dedicated rule — git@github.com is reachable via
# the GitHub /meta .git CIDRs added to the ipset in Phase 4. A blanket
# port-22 rule would let SSH tunnel to arbitrary hosts.

# Host / Docker network: allow the bridge subnet so the container can
# talk to the host (and vice versa).
HOST_IP=$(ip route | grep default | cut -d" " -f3)
if [ -z "$HOST_IP" ]; then
    echo "ERROR: Failed to detect host IP"
    exit 1
fi
if ! validate_ipv4 "$HOST_IP"; then
    echo "ERROR: Invalid host IP: $HOST_IP"
    exit 1
fi
HOST_NETWORK=$(to_slash24 "$HOST_IP")
echo "Host network detected as: $HOST_NETWORK"
iptables -A INPUT -s "$HOST_NETWORK" -j ACCEPT
iptables -A OUTPUT -d "$HOST_NETWORK" -j ACCEPT

# ============================================================
# Phase 3 — Bootstrap
# ============================================================

# Temporary HTTPS-out allow so script can fetch needed domain info.
#
# Needed for the GitHub /meta fetch and the per-domain dig loop.
# Removed in Phase 5 once the ipset is populated; the window is
# brief and runs before any user code.
iptables -A OUTPUT -p tcp --dport 443 -j ACCEPT

# ============================================================
# Phase 4 — Allowlist build
# ============================================================

# Build list of addresses that can be connected to.

ipset create allowed-domains hash:net

####
# GitHub IP ranges, fetched from the /meta API with cache fallback.
# Cache lives in a root-only directory so unprivileged users can't
# pre-plant data that a future run would pick up.
GITHUB_META_CACHE="/var/cache/firewall/github-meta.json"
mkdir -p /var/cache/firewall
chmod 700 /var/cache/firewall

echo "Fetching GitHub IP ranges..."
gh_ranges=$(curl -sf https://api.github.com/meta 2>/dev/null) || true

# Use the live response if it parses cleanly, else fall back to cache,
# else fail. -f on curl ensures HTTP errors don't pass through as if
# they were valid JSON.
if [ -n "$gh_ranges" ] && echo "$gh_ranges" | jq -e '.web and .api and .git' >/dev/null 2>&1; then
    echo "$gh_ranges" > "$GITHUB_META_CACHE"
    echo "GitHub meta fetched successfully (cached)"
elif [ -f "$GITHUB_META_CACHE" ]; then
    echo "WARNING: GitHub API request failed, using cached data"
    gh_ranges=$(cat "$GITHUB_META_CACHE")
else
    echo "ERROR: Failed to fetch GitHub IP ranges and no cache available"
    exit 1
fi

# Aggregate the .web/.api/.git arrays into a deduplicated CIDR list,
# validate each entry, and add it to the ipset.
echo "Processing GitHub IPs..."
while read -r cidr; do
    if ! validate_cidr "$cidr"; then
        echo "ERROR: Invalid CIDR range from GitHub meta: $cidr"
        exit 1
    fi
    echo "Adding GitHub range $cidr"
    ipset -exist add allowed-domains "$cidr"
done < <(echo "$gh_ranges" | jq -r '(.web + .api + .git)[]' | aggregate -q)

####
# Per-domain allowlist: resolve each name and add the /24 block of
# every returned address. /24 covers same-provider CDN rotation
# without per-IP refetches mid-session.
#
# A failed resolve is WARN-not-fatal: a transient resolver flake at
# container start would otherwise either trip the ERR trap (locking
# down everything) or leave the script half-applied. The trade is
# that the affected service is silently unreachable for the session
# — see notes/dev_container/firewall-cdn-fragility-options.md for
# the planned retry + visible-degradation patch.
for domain in \
    "api.anthropic.com" \
    "sentry.io" \
    "statsig.anthropic.com" \
    "statsig.com" \
    "marketplace.visualstudio.com" \
    "vscode.blob.core.windows.net" \
    "pypi.org" \
    "files.pythonhosted.org"; do
    echo "Resolving $domain..."
    ips=$(dig +noall +answer A "$domain" | awk '$4 == "A" {print $5}')
    if [ -z "$ips" ]; then
        echo "WARN: Failed to resolve $domain, skipping"
        continue
    fi

    while read -r ip; do
        if ! validate_ipv4 "$ip"; then
            echo "ERROR: Invalid IP from DNS for $domain: $ip"
            exit 1
        fi
        cidr=$(to_slash24 "$ip")
        echo "Adding $cidr for $domain"
        ipset -exist add allowed-domains "$cidr"
    done < <(echo "$ips")
done

# ============================================================
# Phase 5 — Finalize
# ============================================================

# Swap the bootstrap blanket-443 rule for the ipset match, then add
# the catch-all REJECT. Order matters: ESTABLISHED (Phase 2) and the
# ipset match come before REJECT.
iptables -D OUTPUT -p tcp --dport 443 -j ACCEPT
iptables -A OUTPUT -m set --match-set allowed-domains dst -j ACCEPT
iptables -A OUTPUT -j REJECT --reject-with icmp-admin-prohibited

# ============================================================
# Phase 6 — Verify
# ============================================================

echo "Firewall configuration complete"
echo "Verifying firewall rules..."

# Negative test (fatal): a non-allowlisted domain must be unreachable.
# If example.com responds, the firewall is misconfigured.
if curl --connect-timeout 5 https://example.com >/dev/null 2>&1; then
    echo "ERROR: Firewall verification failed - was able to reach https://example.com"
    exit 1
fi
echo "PASS: blocked traffic to example.com as expected"

# Positive test (non-fatal): an allowlisted host should be reachable.
# TCP-connect via /dev/tcp avoids consuming a GitHub API rate-limit
# slot and tolerates transient CDN flakes.
if timeout 5 bash -c "echo >/dev/tcp/github.com/443" 2>/dev/null; then
    echo "PASS: able to reach github.com as expected"
else
    echo "WARNING: Could not verify github.com connectivity (may be transient)"
fi

# Done — clear the ERR trap so any later non-zero exit (none expected)
# doesn't trigger lockdown.
trap - ERR
