# Tool install scripts

One script per dev tool, each installing a pinned release binary that the
`Dockerfile` pulls in with a single `RUN --mount` line.
Factoring the installs out here keeps the Dockerfile's core readable and puts a
tool's version, checksums, architecture quirks, and install steps in one
auditable place.

Every release-binary tool now lives here, plus `pikchr.sh` — the one exception
to the fetch-verified pattern below, which compiles from pinned source instead.

## How a script is invoked

The Dockerfile bind-mounts each script into its own `RUN` instead of `COPY`ing
it, so no build layer holds the script and editing one script invalidates only
that tool's layer:

```dockerfile
RUN --mount=type=bind,source=docker/scripts/tool_installs/vale.sh,target=/tmp/install.sh \
    bash /tmp/install.sh
```

Mount each script individually.
Bind-mounting the whole directory would re-couple every tool's build cache and
undo that isolation.

## What a script assumes

-   `fetch-verified` is on `PATH`.
    The Dockerfile installs it before the tool installs; it downloads a release
    asset and checks it against a pinned SHA-256.
    See `../fetch-verified.sh`.
-   `TARGETARCH` is set in the environment (BuildKit populates it).
    A script passes the tool's per-architecture asset slugs to `fetch-verified`,
    which selects the slug and the matching pin.
-   The install runs in the Dockerfile's root region, so `install -o root`
    lands the binary root-owned in `/usr/local/bin`.

## Pin convention

Each script exports its version and both per-architecture checksums, named with
the tool's `fetch-verified` prefix, before calling `fetch-verified`:

```bash
export VALE_VERSION=3.14.1
export VALE_SHA256_AMD64=...
export VALE_SHA256_ARM64=...
```

`fetch-verified` reads `<PREFIX>_SHA256_AMD64` and `<PREFIX>_SHA256_ARM64` from
the environment, so the exported names must match the prefix passed on its
command line.
Index every pin across the directory with:

```bash
grep -HE 'export [A-Z0-9_]+_(VERSION|SHA256_)' docker/scripts/tool_installs/*.sh
```

## Bumping a pin

-   Change the tool's `*_VERSION`.
-   Update both architecture checksums to match. Where the project publishes a
    checksums file (most tools here), copy the sums from it; otherwise download
    each asset and compute its SHA-256. Each script notes which and where.
-   Rebuild the image.

## Adding a tool

-   Create `<tool>.sh` following `vale.sh`: export the pins, then call
    `fetch-verified` and install the binary.
-   Add the `RUN --mount` line to the Dockerfile's dev-tooling region.
-   Remove the tool's inline install `RUN` and its `ARG` pins from the
    `Dockerfile`.
