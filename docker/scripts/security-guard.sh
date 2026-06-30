#!/bin/bash
# Build-time security regression test for the dev container.
#
# A regression test, not a proof: it re-checks the invariant that every
# install step is supposed to preserve, so a careless future change trips
# the build instead of shipping a writable system tree. Run last and as
# `dev`, so each check sees exactly what the real user can do after every
# install has run.
#
# Invariant, from inside the container:
# nothing in the root-only trees is writable by dev,
# and nothing on PATH resolves into dev-writable space.
# Except for starting from the ~/.local/bin addition to the head of `dev`'s
# PATH.

set -eu

# Paths to confirm are still symlinks into /usr. As Debian ships them.
GUARD_DEBIAN_USR_SYMLINKS=(/bin /sbin /lib)
# Trees that should be root-only.
GUARD_ROOT_ONLY_TREES=(/boot /etc /opt /root /srv /usr)
# PATH dirs whose symlinks must stay inside root-only space.
GUARD_DIRS=(/usr/local/bin /usr/local/sbin /usr/bin /usr/sbin)

# 1) Check that /bin, /sbin, and /lib are still symlinks into /usr,
# so scanning /usr alone covers them.
check_usr_merge_symlinks() {
    for d in "${GUARD_DEBIAN_USR_SYMLINKS[@]}"; do
        # Verify the resolved link points into /usr
        case "$(readlink -f "$d")" in
            /usr/*) ;;
            *)
                # Or print link and fail the build
                echo "SECURITY: $d is not a symlink into /usr; the scan below misses it" >&2
                exit 1
                ;;
        esac
    done
}

# 2) Check the system PATH dirs for symlinks that resolve outside
# the root-only trees.
# Any pointing outside the root-only trees could let dev change what an installed
# command does.
# Thus allowing toolchain tampering or a privesc if root runs it.
check_path_symlink_targets() {
    # Check each link target
    bad="$(for d in "${GUARD_DIRS[@]}"; do find "$d" -type l 2> /dev/null || true; done |
        while IFS= read -r l; do
            # Find the canonical target (-m), even for a dangling reference;
            # `|| continue` keeps a resolve failure from tripping set -e, as in check 4.
            t="$(readlink -m "$l" 2> /dev/null)" || continue
            [ -n "$t" ] || continue
            # Flag the link if its target isn't in some root-only tree.
            ok=
            for r in "${GUARD_ROOT_ONLY_TREES[@]}"; do case "$t" in "$r"/*) ok=1 ;; esac done
            [ -n "$ok" ] || printf '%s -> %s\n' "$l" "$t"
        done)"
    # If any failed, print them and fail the build
    if [ -n "$bad" ]; then
        echo "SECURITY: PATH symlinks resolve outside the root-only trees:" >&2
        echo "$bad" >&2
        exit 1
    fi
}

# 3) Check that nothing in the PATH-related and root-only trees is writable by dev,
# excluding ~dev/.local/bin.
check_no_dev_writable_files() {
    # `find -writable` uses dev's real uid and groups and access(2), so it's
    # exact. It skips Debian's root:shadow setgid binaries (chage, unix_chkpwd)
    # and files (/etc/shadow) that a "not root-owned" test would wrongly flag.
    # Symlinks dropped with ! -type l, which access() follows
    # (a /dev/null mask would read as writable).
    #
    # find exits non-zero on the root-only dirs dev can't traverse
    # (for example /root, 0700). Capture its stderr and tolerate only those
    # "Permission denied" lines, failing closed on any other error
    # instead of masking it with a bare || true.
    writable="$(find "${GUARD_ROOT_ONLY_TREES[@]}" ! -type l -writable \
        -print 2> /tmp/guard.err)" || true
    if grep -qv 'Permission denied' /tmp/guard.err; then
        echo "SECURITY: guard scan hit an unexpected error:" >&2
        cat /tmp/guard.err >&2
        exit 1
    fi
    rm -f /tmp/guard.err
    if [ -n "$writable" ]; then
        echo "SECURITY: dev-writable paths in root-only system trees:" >&2
        echo "$writable" >&2
        exit 1
    fi
}

# 4) Check the root-only trees for symlinks that resolve into a dev-writable
# file, directory, or ancestor directory.
# A link root reads or runs that points at a
# dev-controlled target runs dev-controlled content, one indirection past
# the original privesc.
# This is the symlink-aware complement to check 3,
# which has to drop symlinks (access() follows them).
check_root_tree_symlink_targets() {
    bad="$(for r in "${GUARD_ROOT_ONLY_TREES[@]}"; do find "$r" -type l 2> /dev/null || true; done |
        while IFS= read -r l; do
            # readlink -m canonicalizes even a dangling target.
            t="$(readlink -m "$l" 2> /dev/null)" || continue
            [ -n "$t" ] || continue
            # Skip /dev/*: a mask like foo.service -> /dev/null reads as
            # writable (0666) but is benign.
            case "$t" in /dev/*) continue ;; esac
            # Targets inside the root-only trees are check 3's job, so skip them.
            in_tree=
            for r in "${GUARD_ROOT_ONLY_TREES[@]}"; do case "$t" in "$r"/*) in_tree=1 ;; esac done
            [ -n "$in_tree" ] && continue
            # dev controls the resolved path if the target itself is
            # dev-writable, or if any ancestor directory is: directory write
            # lets dev rename the entry below it aside and recreate it, so a
            # dev-writable ancestor defeats a root-owned target or lets dev
            # create a missing one. Walk up to the first dev-writable ancestor,
            # skipping not-yet-existing components of a dangling target.
            w=
            if [ -w "$t" ]; then w="$t"; else
                d="$t"
                while [ "$d" != / ]; do
                    d="$(dirname "$d")"
                    if [ -d "$d" ] && [ -w "$d" ]; then
                        w="$d"
                        break
                    fi
                done
            fi
            if [ -n "$w" ]; then printf '%s -> %s (dev-writable: %s)\n' "$l" "$t" "$w"; fi
        done)"
    if [ -n "$bad" ]; then
        echo "SECURITY: symlinks in root-only trees resolve into dev-writable space:" >&2
        echo "$bad" >&2
        exit 1
    fi
}

check_usr_merge_symlinks
check_path_symlink_targets
check_no_dev_writable_files
check_root_tree_symlink_targets
