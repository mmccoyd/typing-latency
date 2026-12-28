# Verifying a release

These are checks you may want to run on a release before flashing it.
Each tests different things and each has limits.
The three form a chain:

-   Was the tagged source that GitHub has signed by the maintainer?
-   Did GitHub build the release firmware files from that tagged source?
-   Did a release firmware file reach your drive intact?

The commands below use release `v0.1.0-alpha.11` and one board's file
as the example.
Substitute the tag of the release you downloaded, and your filenames.
A filename carries the firmware's own version,
which might be older than the release tag
if the release left the firmware unchanged.

## Check the source tag

Each release tag, from `v0.1.0-alpha.10` on, is
signed with the maintainer's SSH key,
so you can check that the published tagged source is what the maintainer signed.

::::{tab-set}

:::{tab-item} Visually

The quickest check takes no tools.
If the release tag signature matches the signing key GitHub holds for
the maintainer,
GitHub adds a *Verified* badge to the release and
[tags pages](https://github.com/mmccoyd/typing-latency/tags),
next to the tag name.
If a tag has no badge, GitHub didn't find a signature it could verify.
:::

:::{tab-item} allowed_signers verify-tag

You can also check it yourself, rather than taking GitHub's word for it:

```bash
git clone https://github.com/mmccoyd/typing-latency.git
cd typing-latency
git config gpg.ssh.allowedSignersFile .github/allowed_signers
git verify-tag v0.1.0-alpha.11
```

A good result names the key that signed the tag:

```text
Good "git" signature for 4062658+mmccoyd@users.noreply.github.com
with ED25519-SK key SHA256:8aIv/3z9OXKZIZW2Vyn7SGwmM5tcxQZrilYeSmlPyTM
```

The `allowed_signers` file is provided inside the repository you're checking,
so on its own it could be as suspect as any other file.
But if it's trustworthy now,
downloading it and keeping a copy outside the repo
allows you to verify future releases against that protected copy.
Point `gpg.ssh.allowedSignersFile` at your saved copy.
A substituted key then shows up as a failure rather than passing quietly.
The same key is what GitHub holds for the maintainer, readable at
<https://api.github.com/users/mmccoyd/ssh_signing_keys>,
so the copy you keep and the badge above have a common witness.
:::

::::

The signature covers the source at that tag.
It says nothing about the prebuilt `.uf2` files,
which are built separately from that source.
The next check is the one that connects them.

## Check how the file was built

The firmware images are built by a GitHub Actions workflow that records
what it produced and the source it built from.
Each release, from `v0.1.0-alpha.11` on,
publishes that record beside the `.uf2` as
a Sigstore bundle named `tlt-<board>-<version>.uf2.sigstore.json`,
and checking it answers what the tag signature can't:
did this exact file come out of this project's release build?

::::{tab-set}

:::{tab-item} cosign

Check without needing to use a GitHub sign-in.
Download that bundle alongside the `.uf2`, then,
with `cosign` 3 or later:

```bash
cosign verify-blob-attestation \
    --bundle tlt-pimoroni_tiny2350-0.1.0-alpha.11.uf2.sigstore.json \
    --type slsaprovenance1 \
    --certificate-identity-regexp '^https://github\.com/mmccoyd/typing-latency/\.github/workflows/build\.yml@refs/tags/v' \
    --certificate-oidc-issuer https://token.actions.githubusercontent.com \
    tlt-pimoroni_tiny2350-0.1.0-alpha.11.uf2
```

The identity options are what pin the check to this project.
Without them a bundle verifies as signed by some GitHub workflow,
which any repository could produce.
The pattern also names the build workflow at a release tag,
so a trial build from a branch, which carries the same filenames,
doesn't pass as a release file.
The `--type` option names the kind of record the bundle holds,
a build provenance statement;
`cosign` expects a different kind unless told.

`sigstore-python` (`pip install sigstore`) verifies the same bundle
if you'd rather not install `cosign`.
:::

:::{tab-item} GitHub CLI

This shorter command needs the `gh` tool and signing in to a GitHub account,
and it reads the record from GitHub rather than from the bundle you
downloaded.

```bash
gh attestation verify tlt-pimoroni_tiny2350-0.1.0-alpha.11.uf2 \
    --repo mmccoyd/typing-latency \
    --source-ref refs/tags/v0.1.0-alpha.11
```

The `--source-ref` option holds the check to the build from that
release tag; change it to match the release you downloaded.
:::

::::

The trust root here is GitHub and the public Sigstore log,
not a key held by this project.
For the prebuilt firmware files,
you're trusting that GitHub built what it says it built.

## Check a downloaded file

The provenance check above answers whether the release page is honest.
As part of verifying the files,
it also hashes them on your disk.
So for firmware files whose provenance you've checked,
you don't need this final step.
But `SHA256SUMS` is a check that needs nothing installed,
and the only one covering the debug symbols.

The release publishes a `SHA256SUMS` file
listing a fingerprint for the firmware images and the debug symbols.
A direct HTTPS download rarely arrives damaged, since the transport
checks that already and a truncated one shows up as a failed download.
What this catches is what happens after: a bad copy onto a USB stick,
a file that reached you by some other route, or the wrong board's image.

The list isn't signed and sits on the same page as the files it
describes, so it allows confirming that a file matches the release page,
not that the release page is honest.

Download `SHA256SUMS` from the release Assets
into the same folder as the `.uf2`, then in that folder:

::::{tab-set}

:::{tab-item} Windows
:sync: windows

```powershell
Get-FileHash .\tlt-pimoroni_tiny2350-0.1.0-alpha.11.uf2 -Algorithm SHA256
Select-String -Path .\SHA256SUMS -Pattern 'tlt-pimoroni_tiny2350-0.1.0-alpha.11.uf2'
```

The two commands print the same fingerprint twice, once from your file
and once from the published list, for you to compare.
`Get-FileHash` prints uppercase and `SHA256SUMS` is lowercase,
so compare the characters and ignore the case.
:::

:::{tab-item} macOS
:sync: macos

```bash
shasum -a 256 -c --ignore-missing SHA256SUMS
```

Each file you downloaded is listed with `OK`.
:::

:::{tab-item} Linux
:sync: linux

```bash
sha256sum -c --ignore-missing SHA256SUMS
```

Each file you downloaded is listed with `OK`.
:::

::::

`--ignore-missing` is what makes this work on a normal download.
`SHA256SUMS` lists every board's firmware,
and without that option the boards you didn't download
are reported as failures alongside the one that passed.

A mismatch means the file changed between the release page and your
disk.
Download it again before flashing it.
