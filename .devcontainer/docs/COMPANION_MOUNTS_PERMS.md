# Companion mount permissions

`/workspace-notes` and `/workspace-util` are companion mounts
that hold material outside the main repo —
working notes shared with AI agents,
ad-hoc tool config,
and similar.
Each can be backed by either a Docker named volume
(the released default)
or a host bind mount
(opt-in via the `TLT_NOTES_DIR` and `TLT_UTIL_DIR` env vars).

The container runs as user `dev` (uid 1000),
so dev needs write access to both paths.
Earlier revisions of this devcontainer ran a
`sudo /usr/local/bin/fix-notes-perms.sh`
step in `postCreateCommand`
to chown the mount points to `dev:dev`.
That sudoers entry has been removed
in favor of two structural fixes that cover the common cases
without granting any standing root privilege to dev.

## Released default — named volumes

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
If you're upgrading from an older image and the volume is root-owned,
either remove the volume and let it re-initialize —

```bash
# Inside container (as dev): list and remove on the host
docker volume ls --filter "name=workspace-notes-"
docker volume rm workspace-notes-<devcontainerId>
```

— or apply the manual fallback below.

## Bind mount — host uid 1000

When `TLT_NOTES_DIR` or `TLT_UTIL_DIR` points at a host directory,
Docker mounts that directory's contents directly,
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
where the `TLT_NOTES_DIR` directory is owned by some other uid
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
docker exec -u 0 <container-id> chown dev:dev /workspace-notes /workspace-util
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
