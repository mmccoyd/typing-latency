# Companion mount permissions

`/workspace-notes` and `/workspace-util` are companion mounts
that hold material outside the main repo —
working notes shared with AI agents,
ad-hoc tool config,
and similar.
Each can be backed by either a Docker named volume
(the released default)
or a host bind mount
(opt-in via `.devcontainer/compose.override.yaml`
plus the `TLT_NOTES_DIR` and `TLT_UTIL_DIR` host paths).

The container runs as user `dev` (uid 1000),
so dev needs write access to both paths.
Earlier revisions of this devcontainer ran a
`sudo /usr/local/bin/fix-notes-perms.sh`
step in the post-create flow
to chown the mount points to `dev:dev`.
That sudoers entry has been removed
in favor of two structural fixes that cover the common cases
without granting any standing root privilege to dev.

## Released default — named volumes

`.devcontainer/compose.yaml` declares two named volumes,
`tlt-notes` and `tlt-util`,
mounted at `/workspace-notes` and `/workspace-util` respectively.
The names are stable —
no per-container suffix —
so volumes survive `compose down && up` and image rebuilds.

The Dockerfile pre-creates `/workspace-notes` and `/workspace-util`
as empty directories owned by `dev:dev`.
When Docker mounts a *fresh* named volume onto a path
that already exists in the image,
it copies the image directory's contents and metadata
(including ownership and mode)
into the volume.
The volume therefore inherits `dev:dev` ownership on first mount,
and dev can write to it without any further setup.

This propagation only happens the first time an empty volume mounts.
A volume that already has content
(for example, one carried over from an older image
that didn't pre-create the directory)
keeps whatever ownership it already had.
If the volume is root-owned, either remove it and let it
re-initialize —

```bash
# On the host
./tlt down
docker volume rm tlt-notes
./tlt up -d
```

— or apply the manual fallback below.

## Bind mount — opt in via the override

To swap the named-volume defaults for host directories,
copy the override template and supply the host paths:

```bash
cp .devcontainer/compose.override.yaml.example \
   .devcontainer/compose.override.yaml
```

Then either export `TLT_NOTES_DIR` and `TLT_UTIL_DIR` in
your shell, or write them into `.devcontainer/.env`
(template at `.env.example`).
Both instantiated files are gitignored.
See `.devcontainer/README.md` for the full step-by-step.

When the override is active, Docker mounts the host
directory's contents directly,
preserving its host ownership.
On Linux,
the host user is typically uid 1000,
which maps to `dev` inside the container,
so the bind mount is writable out of the box.
On macOS,
Docker Desktop mediates filesharing
and presents files as the container user regardless of host uid,
so this also works.

The unusual case is a Linux host
where the directory pointed at by `TLT_NOTES_DIR` or
`TLT_UTIL_DIR` is owned by some other uid
(a uid other than 1000,
or a uid 1000 that doesn't map to the host user
because of subordinate uid mapping).
That's where the manual fallback below applies.

## Manual fallback (rare)

If you hit a permissions error writing to either mount,
fix ownership once from the host
(not from inside the container):

```bash
# On the host, for a bind-mount target
sudo chown "$(id -u):$(id -g)" "$TLT_NOTES_DIR"
sudo chown "$(id -u):$(id -g)" "$TLT_UTIL_DIR"
```

Or, for an existing root-owned named volume,
fix ownership inside the container as root via `docker exec`:

```bash
# On the host
docker exec -u 0 <container-id> chown dev:dev \
    /workspace-notes /workspace-util
```

Don't reintroduce a `sudo`-callable script inside the container
to do this.
The point of removing the previous mechanism
is to keep dev's standing privileges minimal:
a one-time host-side fix
or a `docker exec -u 0` invocation by the container's owner
is preferable to a permanent NOPASSWD entry.

## Why this matters for the trust boundary

The previous `fix-notes-perms.sh` was small and well-scoped —
a single `chown dev:dev /workspace-notes` with no flags.
The concern flagged in the security review
was drift over time:
a future edit that turned the chown into `chown -R`,
or that accepted an argument,
would create a privilege-escalation path
because dev controls the contents of the path
and could plant symlinks.
Removing the script removes that potential drift entirely.
The remaining sudoers entry is for `init-firewall.sh` only,
which has a fundamentally different shape
(it configures kernel networking,
which dev can't do without `CAP_NET_ADMIN`).
