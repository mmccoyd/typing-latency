# VSCode on host

Some VSCode setting and core extensions for working with the code base
or its development container.
This isn't a full setup guide.

## Settings

VSCode *host*, not workspace, settings

We want the `clangd` extension to use the system `clangd`.
The `clangd` extension defaults to downloading its own `clangd` into
  `globalStorage`.

-   `clangd.path`: `"clangd"`
    use PATH-resolved binary rather than the extension's bundled download.
-   `clangd.checkUpdates`: `false`
    suppress mismatch prompts against the host's `clangd-22`.


## Extensions

Core

-   PlatformIO IDE: basic embedded build tools
-   (optional) VSCode Neovim: Neovim motions, but few packages active

Language smarts

-   C/C++: IntelliSense, debugging, code browsing. `ms-vscode.cpptools`
    -   IntelliSense Engine off in preference to `clangd`
-   `clangd` (LLVM): code navigate and refactor
    -   Requires `clangd` in path or accessible.

Container tools

The project's dev container is run from a host terminal via the
`tlt` wrapper around `docker compose`. VSCode no longer reaches
into the container — `.devcontainer/devcontainer.json` has been
removed so VSCode doesn't offer "Reopen in Container." If
VSCode still offers it for any reason, **decline**: opening a
server inside the container is the bridge the compose decouple
was built to remove. See `dev_docs/container_use.md` for the
daily flow.

The extensions below are useful for general container work or
remote development; for this project's dev container they're not
required.

-   Dev Containers (MS): use container as dev environment
-   Container Tools (MS): manage containers
-   Remote-SSH (MS): use remote machine as dev environment
-   Remote-SSH: Editing Config (MS): define host for explorer
-   Remote Explorer (MS): sidebar showing remote connections

Linting and formatting

-   `timonwong.shellcheck` (optional on host;
    pre-installed in the dev container).
    Lints `.sh` files inline as you edit, calling the `shellcheck`
    binary on PATH. Inside the dev container the binary is installed
    by the Dockerfile; on the host, install it from your package
    manager — see `host_tools.md`.

-   `foxundermoon.shell-format` (optional on host;
    pre-installed in the dev container).
    Formats `.sh` files on save by calling the `shfmt` binary on
    PATH. Pairs with `shellcheck`: format first to drop style noise,
    then lint for real bugs. Container ships `shfmt`; host install
    is from the upstream release (see `host_tools.md`).
    Project formatting flags are `-i 4 -ci -sr`
    (four-space indent, indent switch cases,
    space after redirect operators).

-   `exiasr.hadolint` (optional on host;
    pre-installed in the dev container).
    Lints `Dockerfile*` files inline as you edit, calling the
    `hadolint` binary on PATH. Project suppressions live in
    `/workspace/.hadolint.yaml`. Inside the dev container the
    binary is installed by the Dockerfile; on the host, install
    it from the upstream release (see `host_tools.md`).
