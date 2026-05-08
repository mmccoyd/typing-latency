#!/bin/bash
set -euo pipefail
IFS=$'\n\t'

# init-firewall.sh — devcontainer outbound allowlist firewall (nftables).
#
# Runs as postStartCommand on every container start. Builds an nftables
# inet filter table that restricts outbound traffic to a known set of
# services, then blocks everything else.
#
# See FIREWALL.md for the rule reference and the full domain allowlist.
# See docs/FIREWALL_HARDENING_WHY.md for the design rationale relative
# to the Anthropic upstream default.
#
# Phases:
#   1) Failsafe trap   — arm ERR trap that locks down on later failure
#   2) Detect network  — read resolver IP and host /24 for use in rules
#   3) Bootstrap       — atomic apply of base ruleset with a temp 443-out
#                        accept for the fetch window
#   4) Allowlist build — GitHub /meta + per-domain dig into a CIDR array
#   5) Finalize        — atomic apply of final ruleset (set match + reject)
#   6) Verify          — negative test (must block) + positive test (warn)

# ============================================================
# Helpers
# ============================================================

# Match a literal IPv4 address (four dotted octets, no CIDR suffix).
# Anything from DNS or `ip route` is sanity-checked before being fed
# to nft — a malformed value would either fail the apply or, worse,
# match unintended traffic.
# Octet 0-255: the four alternatives carve up the range without
# overlap. [1-9]?[0-9] also rejects leading-zero forms like "01" — not
# a concern in practice since dig and GitHub /meta emit canonical IPs.
validate_ipv4() {
    local oct='(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])'
    [[ "$1" =~ ^${oct}\.${oct}\.${oct}\.${oct}$ ]]
}

# Match a literal IPv4 CIDR (a.b.c.d/n, n in 0-32). Used on each entry
# from GitHub's /meta API before adding it to the allowlist.
validate_cidr() {
    local oct='(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])'
    local pfx='(3[0-2]|[12]?[0-9])'
    [[ "$1" =~ ^${oct}\.${oct}\.${oct}\.${oct}/${pfx}$ ]]
}

# Collapse an IPv4 address to its /24 block, e.g. 1.2.3.4 → 1.2.3.0/24.
# The /24 (vs. a single host) lets CDN rotation within the same provider
# block keep working mid-session.
to_slash24() {
    echo "$1" | sed 's/\.[0-9]*$/.0\/24/'
}

# Append a one-line degradation note to /run/container-degraded so the
# zsh login banner can surface it. Path is shared with any future start-up
# script that needs to flag non-fatal degradation. tmpfs — cleared each
# container restart, and reset at the top of this script for re-runs
# mid-session. chmod 644: every writer today (this script, its trap)
# runs as root, so world-write would just be a noise/spoofing surface
# any process running as `dev` could exploit to plant misleading banner
# lines. When a non-root appender actually lands, widen back to 664
# (with a shared group) or 666 at that point — not preemptively.
DEGRADED_FILE="/run/container-degraded"
mark_degraded() {
    echo "$1" >> "$DEGRADED_FILE"
    chmod 644 "$DEGRADED_FILE" 2> /dev/null || true
}

# ============================================================
# Phase 1 — Failsafe trap
# ============================================================

# Failsafe: on any error below, atomically replace inet filter with a
# deny-all-except-loopback ruleset. nft -f is atomic so a half-built
# ruleset can never be visible — but a script crash before the final
# apply would otherwise leave the bootstrap ruleset (with 443 open) in
# place. The trap guarantees a known-restrictive end state.
# Clean slate for the degraded-state marker. /run is tmpfs and empty at
# container start, but a manual mid-session re-run of this script could
# otherwise leak stale entries from the previous run.
rm -f "$DEGRADED_FILE"

cleanup_on_error() {
    echo "FATAL: Firewall setup failed — locking down all traffic." >&2
    # Let nft errors reach stderr so a failsafe-apply failure (kernel
    # module gap, table-ownership conflict, missing nft binary) is
    # visible rather than silent — otherwise the previous (likely
    # bootstrap) ruleset would stay live and the trap would look
    # successful. `|| true` still guards against a recursive trap loop.
    nft -f - << 'NFT' || true
table inet filter
delete table inet filter
table inet filter {
    chain input {
        type filter hook input priority filter; policy drop;
        iif "lo" accept
    }
    chain forward {
        type filter hook forward priority filter; policy drop;
    }
    chain output {
        type filter hook output priority filter; policy drop;
        oif "lo" accept
    }
}
NFT
}
trap cleanup_on_error ERR

# Fail closed: log the message, run the failsafe lockdown, and exit.
# Bash's ERR trap doesn't fire on the `exit` builtin — only on commands
# returning non-zero — so an explicit `exit 1` after the trap is armed
# would otherwise skip the lockdown. Pre-bootstrap callers get the
# failsafe in place of "no firewall"; post-bootstrap callers get it in
# place of "bootstrap with 443 open."
die() {
    echo "ERROR: $*" >&2
    cleanup_on_error
    exit 1
}

# ============================================================
# Phase 2 — Detect network
# ============================================================

# Detect every resolver in /etc/resolv.conf so the Phase 3/5 DNS rules
# can pin to all of them (closes the DNS-tunneling vector). Works on
# Docker Desktop (192.168.x.x) and Docker Engine (127.0.0.11) alike.
# Reading every `nameserver` line — not just the first — keeps DNS
# working if the host configured a secondary and the primary fails
# mid-session. Responses ride the conntrack established/related rule.
DNS_SERVERS=()
while read -r ns; do
    validate_ipv4 "$ns" ||
        die "Invalid nameserver IP from /etc/resolv.conf: $ns"
    DNS_SERVERS+=("$ns")
done < <(awk '/^nameserver/ {print $2}' /etc/resolv.conf)
[ "${#DNS_SERVERS[@]}" -gt 0 ] ||
    die "Failed to detect DNS server from /etc/resolv.conf"
# Render as an nftables anonymous set: `{ a, b }`. Single-element form
# `{ a }` is also valid syntax, so no special case for the common
# one-resolver host.
DNS_SERVERS_SET="{ $(
    IFS=,
    echo "${DNS_SERVERS[*]}"
) }"
echo "DNS servers detected as: ${DNS_SERVERS[*]}"

# Detect the host network. /24 derived from the default route covers
# the host and the Docker bridge in a single rule. Parse `ip route`'s
# JSON output rather than its text format — `ip -j` is structured and
# stable across iproute2 versions, where `grep default | cut` depended
# on the exact column layout.
HOST_IP=$(ip -j route show default | jq -r '.[0].gateway // empty')
[ -n "$HOST_IP" ] || die "Failed to detect host IP"
validate_ipv4 "$HOST_IP" || die "Invalid host IP: $HOST_IP"
HOST_NETWORK=$(to_slash24 "$HOST_IP")
echo "Host network detected as: $HOST_NETWORK"

# ============================================================
# Phase 3 — Bootstrap
# ============================================================

# Apply the bootstrap ruleset: the standard chain skeleton (loopback,
# conntrack, host network, DNS accepts) plus a temporary tcp/443 rule
# so Phase 4 can fetch GitHub /meta and dig the per-domain allowlist.
# The Phase 5 final apply drops the bootstrap 443 rule and gates
# outbound on the allowed-domains set instead.
#
# SSH outbound has no dedicated rule — git@github.com is reachable via
# the GitHub /meta .git CIDRs added to the set in Phase 4. A blanket
# port-22 rule would let SSH tunnel to arbitrary hosts.
#
# Cache-restricted bootstrap: on non-first-start, the previous run's
# /var/cache/firewall/github-meta.json holds the GitHub CIDRs that
# Phase 4's curl needs, so the bootstrap 443 rule is narrowed to those
# CIDRs only. Per-domain digs ride the DNS rules above and don't need
# 443 in the bootstrap. First-start (no cache) falls back to wide-open
# 443 for the fetch window, with mark_degraded surfacing the gap. The
# cache directory itself is root-only (chmod 700) so an unprivileged
# process can't pre-plant data the bootstrap would consume.
GITHUB_META_CACHE="/var/cache/firewall/github-meta.json"
mkdir -p /var/cache/firewall
chmod 700 /var/cache/firewall

# Read the cache if it exists and parses. A malformed cache is treated
# as "no cache" so a corrupted file doesn't brick the bootstrap — the
# fallback path stays available and Phase 4 will overwrite it on the
# next successful live fetch.
BOOTSTRAP_GH_CIDRS=()
if [ -f "$GITHUB_META_CACHE" ] &&
    jq -e '.web and .api and .git' < "$GITHUB_META_CACHE" > /dev/null 2>&1; then
    while read -r cidr; do
        validate_cidr "$cidr" ||
            die "Invalid CIDR in cached GitHub meta: $cidr"
        BOOTSTRAP_GH_CIDRS+=("$cidr")
    done < <(jq -r '(.web + .api + .git)[]' < "$GITHUB_META_CACHE" |
        aggregate -q)
fi

# Build the bootstrap-443 rule fragments. Restricted form uses a named
# set with flags interval so mixed-prefix GitHub CIDRs (/20, /24, ...)
# can coexist; wide-open form keeps the legacy unrestricted rule.
if [ "${#BOOTSTRAP_GH_CIDRS[@]}" -gt 0 ]; then
    bootstrap_gh_csv=$(
        IFS=,
        echo "${BOOTSTRAP_GH_CIDRS[*]}"
    )
    bootstrap_set_decl="set bootstrap-gh {
        type ipv4_addr
        flags interval
        elements = { ${bootstrap_gh_csv} }
    }"
    bootstrap_443_rule="tcp dport 443 ip daddr @bootstrap-gh accept"
    echo "Bootstrap 443 restricted to ${#BOOTSTRAP_GH_CIDRS[@]} cached GitHub CIDRs"
else
    bootstrap_set_decl=""
    bootstrap_443_rule="tcp dport 443 accept"
    mark_degraded "firewall WARN: no GitHub /meta cache; bootstrap 443 was wide-open during the Phase 4 fetch window"
    echo "No GitHub /meta cache; bootstrap 443 wide-open for the fetch window"
fi

nft -f - << NFT
table inet filter
delete table inet filter
table inet filter {
    ${bootstrap_set_decl}
    chain input {
        type filter hook input priority filter; policy drop;
        ct state established,related accept
        iif "lo" accept
        ip saddr ${HOST_NETWORK} accept
    }
    chain forward {
        type filter hook forward priority filter; policy drop;
    }
    chain output {
        type filter hook output priority filter; policy drop;
        ct state established,related accept
        oif "lo" accept
        ip daddr ${HOST_NETWORK} accept
        ip daddr ${DNS_SERVERS_SET} udp dport 53 accept
        ip daddr ${DNS_SERVERS_SET} tcp dport 53 accept
        # bootstrap 443: removed in the Phase 5 final apply. Restricted
        # to cached GitHub CIDRs when available; wide-open otherwise.
        ${bootstrap_443_rule}
    }
}
NFT

# ============================================================
# Phase 4 — Allowlist build
# ============================================================

# Collect CIDRs into a bash array, then template them into the final
# ruleset's set elements. One atomic apply yields a fully populated set.
ALLOWED_CIDRS=()

####
# GitHub IP ranges, fetched from the /meta API with cache fallback.
# GITHUB_META_CACHE and the cache directory are set up in Phase 3 so
# the bootstrap can read the cache to narrow its 443 rule.
echo "Fetching GitHub IP ranges..."
gh_ranges=$(curl -sf https://api.github.com/meta 2> /dev/null) || true

# Use the live response if it parses cleanly, else fall back to cache,
# else fail. -f on curl ensures HTTP errors don't pass through as if
# they were valid JSON.
if [ -n "$gh_ranges" ] && echo "$gh_ranges" | jq -e '.web and .api and .git' > /dev/null 2>&1; then
    echo "$gh_ranges" > "$GITHUB_META_CACHE"
    echo "GitHub meta fetched successfully (cached)"
elif [ -f "$GITHUB_META_CACHE" ]; then
    # Cache age guards against silently allowlisting retired ranges and
    # missing new ones if the live API stays down for a long stretch.
    # > 90 days: refuse — too stale to trust as a fallback.
    # > 30 days: use, but surface in the degraded banner.
    cache_age_days=$((($(date +%s) - $(stat -c %Y "$GITHUB_META_CACHE")) / 86400))
    if [ "$cache_age_days" -gt 90 ]; then
        die "GitHub /meta cache is $cache_age_days days old (> 90); refusing stale fallback"
    fi
    echo "WARNING: GitHub API request failed, using cached data ($cache_age_days days old)"
    if [ "$cache_age_days" -gt 30 ]; then
        mark_degraded "firewall WARN: GitHub /meta cache is $cache_age_days days old (> 30, < 90)"
    fi
    gh_ranges=$(cat "$GITHUB_META_CACHE")
else
    die "Failed to fetch GitHub IP ranges and no cache available"
fi

# Aggregate the .web/.api/.git arrays into a deduplicated CIDR list,
# validate each entry, and stash for the final apply. nftables sets
# with `flags interval` also handle interval merging, but `aggregate`
# shrinks the input first.
echo "Processing GitHub IPs..."
while read -r cidr; do
    validate_cidr "$cidr" ||
        die "Invalid CIDR range from GitHub meta: $cidr"
    ALLOWED_CIDRS+=("$cidr")
done < <(echo "$gh_ranges" | jq -r '(.web + .api + .git)[]' | aggregate -q)

# Healthy /meta yields hundreds of CIDRs. Zero here means .web/.api/.git
# all parsed as empty arrays — truthy to `jq -e` above, so the schema
# check let it through. Catch it now; otherwise the final ruleset would
# omit GitHub ranges silently and break `git push` next session.
[ "${#ALLOWED_CIDRS[@]}" -gt 0 ] ||
    die "GitHub /meta yielded zero CIDRs — possible schema change"

####
# Per-domain allowlist: resolve each name and add the /24 of every
# returned address. /24 covers same-provider CDN rotation without
# per-IP refetches mid-session.
#
# A failed resolve is non-fatal: a transient resolver flake at
# container start would otherwise either trip the ERR trap (locking
# down everything) or leave the script half-applied. The block below
# splits severity — NXDOMAIN logs as ERROR (the name doesn't exist;
# the allowlist entry is rotten and needs removing), other failures
# (SERVFAIL/timeout/empty) log as WARN (likely transient). Both
# surface in the zsh banner via /run/container-degraded.
# VS Code's extension install path actually fans out across three
# CDNs beyond marketplace.visualstudio.com. main.vscode-cdn.net serves
# marketplace.json (Azure Front Door, distinct /24). The two
# *.vsassets.io families are publisher-prefixed (anthropic.gallerycdn…,
# ms-python.gallery…) but every publisher shares the same upstream
# CDN /24 today — Akamai for gallerycdn, Microsoft Edge for gallery —
# so resolving one stable publisher covers them all via /24 collapse.
# ms-vscode is picked as the representative because Microsoft's primary
# publisher is least likely to go away. Without these, the first
# extension-install pass at every container start fails with
# EHOSTUNREACH for ~25 s before VS Code's relay path retries via
# marketplace.visualstudio.com directly; one extension per boot also
# slips through the relay budget and goes silently uninstalled.
for domain in \
    "api.anthropic.com" \
    "sentry.io" \
    "statsig.com" \
    "marketplace.visualstudio.com" \
    "vscode.blob.core.windows.net" \
    "main.vscode-cdn.net" \
    "ms-vscode.gallerycdn.vsassets.io" \
    "ms-vscode.gallery.vsassets.io" \
    "pypi.org" \
    "files.pythonhosted.org"; do
    echo "Resolving $domain..."
    # Resolve the domain, distinguishing structural rot from transient flakes.
    # One dig call, parsed twice: the answer section yields A records,
    # the comments section yields the response status. Status splits
    # NXDOMAIN (the name truly doesn't exist — allowlist rot, needs a
    # human to remove or fix the entry) from SERVFAIL/timeout/empty
    # (transient resolver flake — likely self-heals). dig exits 0 on
    # NXDOMAIN, so the status string is the only signal.
    #
    # Retry up to 3 times with 1 s backoff to absorb the cold-resolver
    # race seen on container restart. Early-exit on success or any
    # terminal answer — NXDOMAIN ("name doesn't exist") and NOERROR
    # with an empty A-record set (structural, almost always AAAA-only).
    # Only SERVFAIL/timeout fall through to the next attempt.
    for attempt in 1 2 3; do
        dig_output=$(dig +noall +comments +answer A "$domain")
        dig_status=$(awk '/->>HEADER<<-/ {
            for (i=1; i<=NF; i++) if ($i == "status:") {
                gsub(",", "", $(i+1)); print $(i+1); exit
            }
        }' <<< "$dig_output")
        # Validate at the trust boundary (raw dig/awk output) so the
        # downstream /24 form is canonical by construction and doesn't
        # need re-checking after `to_slash24`. `sort -u` collapses
        # duplicate /24s up front so the per-domain log isn't noisy
        # when DNS returns several addresses in the same block (common
        # for CDN-fronted services).
        ips=$(echo "$dig_output" | awk '$4 == "A" {print $5}' |
            while read -r ip; do
                validate_ipv4 "$ip" ||
                    die "Invalid IP from dig for $domain: $ip"
                to_slash24 "$ip"
            done | sort -u)
        [ -n "$ips" ] && break
        [ "$dig_status" = "NXDOMAIN" ] && break
        # NOERROR + empty answer: the resolver authoritatively returned
        # no A records. Retrying won't change a structural fact, so
        # break out and let the post-loop dispatch report it.
        [ "$dig_status" = "NOERROR" ] && break
        [ "$attempt" -lt 3 ] && sleep 1
    done
    if [ -z "$ips" ]; then
        # Log at split severity so allowlist rot stands out from a flake.
        # Severity surfaces in the zsh banner so structural failures —
        # NXDOMAIN (name truly absent) and NOERROR-empty (almost always
        # AAAA-only, which this IPv4-only script can't allowlist) —
        # stand out from a transient flake. All three keep the container
        # running — the affected service is unreachable for this session
        # but everything else still works.
        if [ "$dig_status" = "NXDOMAIN" ]; then
            echo "ERROR: NXDOMAIN for $domain — bad allowlist entry, skipping"
            mark_degraded "firewall ERROR: NXDOMAIN for $domain (bad allowlist entry — remove or fix)"
        elif [ "$dig_status" = "NOERROR" ]; then
            echo "ERROR: no A record for $domain (likely AAAA-only) — skipping"
            mark_degraded "firewall ERROR: no A record for $domain (likely AAAA-only — IPv4-only script can't allowlist)"
        else
            echo "WARN: Failed to resolve $domain after 3 attempts (status=${dig_status:-none}), skipping"
            mark_degraded "firewall WARN: failed to resolve $domain after 3 attempts (transient, status=${dig_status:-none})"
        fi
        continue
    fi

    # Add the collected /24s for this domain to the allowlist.
    # Each /24 is canonical by construction (validated as IPv4 upstream
    # at the dig/awk boundary, then transformed by to_slash24).
    while read -r cidr; do
        echo "Adding $cidr for $domain"
        ALLOWED_CIDRS+=("$cidr")
    done < <(echo "$ips")
done

# ============================================================
# Phase 5 — Finalize
# ============================================================

# Format the collected CIDRs as the elements of an inline set. `flags
# interval` lets /24 (and any other prefix) entries match a range, not
# just an exact address. Empty-array case is unreachable in practice
# (GitHub /meta is fatal-on-empty above) but still produces valid syntax.
if [ "${#ALLOWED_CIDRS[@]}" -eq 0 ]; then
    elements_line=""
else
    elements_csv=$(
        IFS=,
        echo "${ALLOWED_CIDRS[*]}"
    )
    elements_line="elements = { ${elements_csv} }"
fi

# Atomic apply of the final ruleset: drops bootstrap 443, adds the set
# match, and leaves a reject default. If this apply fails, the ERR trap
# fires and the failsafe lockdown takes over.
nft -f - << NFT
table inet filter
delete table inet filter
table inet filter {
    set allowed-domains {
        type ipv4_addr
        flags interval
        ${elements_line}
    }
    chain input {
        type filter hook input priority filter; policy drop;
        ct state established,related accept
        iif "lo" accept
        ip saddr ${HOST_NETWORK} accept
    }
    chain forward {
        type filter hook forward priority filter; policy drop;
    }
    chain output {
        type filter hook output priority filter; policy drop;
        ct state established,related accept
        oif "lo" accept
        ip daddr ${HOST_NETWORK} accept
        ip daddr ${DNS_SERVERS_SET} udp dport 53 accept
        ip daddr ${DNS_SERVERS_SET} tcp dport 53 accept
        ip daddr @allowed-domains accept
        reject with icmpx type admin-prohibited
    }
}
NFT

# ============================================================
# Phase 6 — Verify
# ============================================================

echo "Firewall configuration complete"
echo "Verifying firewall rules..."

# Negative test (fatal): a non-allowlisted IP must be unreachable.
# Literal IP skips DNS — tests the firewall, not the resolver. 8.8.8.8
# normally TCP-connects in milliseconds, so a drop here means the
# allowlist actually denied it (vs. example.com, where DNS or upstream
# trouble could mask a misconfigured firewall as a "pass").
if timeout 5 bash -c "echo >/dev/tcp/8.8.8.8/443" 2> /dev/null; then
    die "Firewall verification failed — TCP-connected to 8.8.8.8:443"
fi
echo "PASS: blocked TCP/443 to 8.8.8.8 as expected"

# Positive test (non-fatal): an allowlisted host should be reachable.
# TCP-connect via /dev/tcp avoids consuming a GitHub API rate-limit
# slot and tolerates transient CDN flakes. Resolve up front and feed
# the literal IP to the connect test so a DNS hiccup at verification
# time produces a DNS-specific WARNING instead of looking like a
# firewall block. `dig +short` returns plain IP lines (CNAMEs first
# if any), so filter to IP-shaped lines and take the first; `|| true`
# keeps a non-zero dig from tripping set -e while the trap is still
# armed (cleared a few lines down).
gh_ip=$(dig +short A github.com 2> /dev/null |
    awk '/^([0-9]+\.){3}[0-9]+$/ {print; exit}') || true
if [ -z "$gh_ip" ] || ! validate_ipv4 "$gh_ip"; then
    echo "WARNING: Could not resolve github.com for verification (DNS flake?)"
elif timeout 5 bash -c "echo >/dev/tcp/${gh_ip}/443" 2> /dev/null; then
    echo "PASS: able to reach github.com (${gh_ip}) as expected"
else
    echo "WARNING: Could not TCP-connect to github.com at ${gh_ip} (may be transient)"
fi

# Done — clear the ERR trap so any later non-zero exit (none expected)
# doesn't trigger lockdown.
trap - ERR
