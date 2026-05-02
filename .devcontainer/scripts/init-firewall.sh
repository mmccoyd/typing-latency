#!/bin/bash
set -euo pipefail
IFS=$'\n\t'

# See FIREWALL.md for rule reference; docs/FIREWALL_HARDENING_WHY.md for design rationale.

# --- Failsafe: lock down on any unhandled error ---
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

# --- IPv6: block everything except loopback ---
ip6tables -F
ip6tables -X
ip6tables -P INPUT DROP
ip6tables -P FORWARD DROP
ip6tables -P OUTPUT DROP
ip6tables -A INPUT -i lo -j ACCEPT
ip6tables -A OUTPUT -o lo -j ACCEPT

# --- IPv4: flush filter and mangle (preserve NAT for Docker DNS) ---
iptables -F
iptables -X
iptables -t mangle -F
iptables -t mangle -X
ipset destroy allowed-domains 2>/dev/null || true

# Set DROP policies immediately — no open window
iptables -P INPUT DROP
iptables -P FORWARD DROP
iptables -P OUTPUT DROP

# --- Rules: ESTABLISHED first (hot path), then specific allows ---

# Established connections (handles return traffic for DNS, SSH, HTTPS, etc.)
iptables -A INPUT -m state --state ESTABLISHED,RELATED -j ACCEPT
iptables -A OUTPUT -m state --state ESTABLISHED,RELATED -j ACCEPT

# Loopback
iptables -A INPUT -i lo -j ACCEPT
iptables -A OUTPUT -o lo -j ACCEPT

# DNS outbound — restricted to the configured resolver to prevent DNS tunneling.
# Detect from /etc/resolv.conf; works for both Docker Desktop (192.168.x.x)
# and Docker Engine (127.0.0.11). Responses handled by ESTABLISHED above.
DNS_SERVER=$(awk '/^nameserver/ {print $2; exit}' /etc/resolv.conf)
if [ -z "$DNS_SERVER" ]; then
    echo "ERROR: Failed to detect DNS server from /etc/resolv.conf"
    exit 1
fi
if [[ ! "$DNS_SERVER" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]; then
    echo "ERROR: Invalid DNS server IP: $DNS_SERVER"
    exit 1
fi
echo "DNS server detected as: $DNS_SERVER"
iptables -A OUTPUT -p udp --dport 53 -d "$DNS_SERVER" -j ACCEPT
iptables -A OUTPUT -p tcp --dport 53 -d "$DNS_SERVER" -j ACCEPT

# SSH outbound: covered by the GitHub ipset (.git CIDRs from /meta API).
# No blanket port-22 rule — that would allow SSH to arbitrary hosts.

# Host / Docker network
HOST_IP=$(ip route | grep default | cut -d" " -f3)
if [ -z "$HOST_IP" ]; then
    echo "ERROR: Failed to detect host IP"
    exit 1
fi
if [[ ! "$HOST_IP" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]; then
    echo "ERROR: Invalid host IP: $HOST_IP"
    exit 1
fi
HOST_NETWORK=$(echo "$HOST_IP" | sed "s/\.[0-9]*$/.0\/24/")
echo "Host network detected as: $HOST_NETWORK"
iptables -A INPUT -s "$HOST_NETWORK" -j ACCEPT
iptables -A OUTPUT -d "$HOST_NETWORK" -j ACCEPT

# Temporary: allow outbound HTTPS for GitHub API fetch during setup
iptables -A OUTPUT -p tcp --dport 443 -j ACCEPT

# --- Build the ipset allowlist ---

ipset create allowed-domains hash:net

# GitHub: fetch CIDR ranges from their API (with cache fallback)
# Cache in a root-only directory so unprivileged users cannot pre-plant data.
GITHUB_META_CACHE="/var/cache/firewall/github-meta.json"
mkdir -p /var/cache/firewall
chmod 700 /var/cache/firewall

echo "Fetching GitHub IP ranges..."
gh_ranges=$(curl -sf https://api.github.com/meta 2>/dev/null) || true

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

echo "Processing GitHub IPs..."
while read -r cidr; do
    if [[ ! "$cidr" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}/[0-9]{1,2}$ ]]; then
        echo "ERROR: Invalid CIDR range from GitHub meta: $cidr"
        exit 1
    fi
    echo "Adding GitHub range $cidr"
    ipset -exist add allowed-domains "$cidr"
done < <(echo "$gh_ranges" | jq -r '(.web + .api + .git)[]' | aggregate -q)

# Other domains: resolve to /24 CIDRs for CDN rotation resilience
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
        if [[ ! "$ip" =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]; then
            echo "ERROR: Invalid IP from DNS for $domain: $ip"
            exit 1
        fi
        cidr=$(echo "$ip" | sed 's/\.[0-9]*$/.0\/24/')
        echo "Adding $cidr for $domain"
        ipset -exist add allowed-domains "$cidr"
    done < <(echo "$ips")
done

# --- Finalize: remove temp HTTPS rule, add ipset match + reject ---

iptables -D OUTPUT -p tcp --dport 443 -j ACCEPT
iptables -A OUTPUT -m set --match-set allowed-domains dst -j ACCEPT
iptables -A OUTPUT -j REJECT --reject-with icmp-admin-prohibited

# --- Verification ---

echo "Firewall configuration complete"
echo "Verifying firewall rules..."

# Negative test: must NOT reach non-allowlisted domains (fatal)
if curl --connect-timeout 5 https://example.com >/dev/null 2>&1; then
    echo "ERROR: Firewall verification failed - was able to reach https://example.com"
    exit 1
fi
echo "PASS: blocked traffic to example.com as expected"

# Positive test: should reach allowlisted domains (non-fatal)
if timeout 5 bash -c "echo >/dev/tcp/github.com/443" 2>/dev/null; then
    echo "PASS: able to reach github.com as expected"
else
    echo "WARNING: Could not verify github.com connectivity (may be transient)"
fi

# Done — clear the ERR trap
trap - ERR
