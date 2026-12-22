# VSCode on host

Some VS Code settings and core extensions for working with the codebase
on the host, or with its development container.
This isn't a full setup guide.

The project's development container, in the `tl-codev` repository,
is run from a host terminal via the
`codev` wrapper around `docker compose`.
VS Code no longer reaches into the container
— `devcontainer.json` has been
removed so VS Code doesn't offer "Reopen in Container".
If VS Code still offers it for any reason, **decline**: opening a
server inside the container is the bridge the compose decouple
was built to remove.
See the `tl-codev` repository for the daily container flow.

## Settings

VS Code *host*, not workspace, settings.

You want the `clangd` extension to use the system `clangd`.
The `clangd` extension defaults to downloading its own `clangd` into
  `globalStorage`.

-   `clangd.path`: `"clangd"`
    use PATH-resolved binary rather than the extension's bundled download.
-   `clangd.checkUpdates`: `false`
    suppress mismatch prompts against the host's `clangd-22`.


## Extensions

Core

-   PlatformIO IDE: basic embedded build tools
-   (optional) VS Code Neovim: Neovim motions, but few packages active

Language smarts

-   C/C++: IntelliSense, debugging, code browsing. `ms-vscode.cpptools`
    -   IntelliSense Engine off in preference to `clangd`
-   `clangd` (LLVM): code navigate and refactor
    -   Requires `clangd` in path or accessible.


The extensions below are useful for general container work or
remote development.
For this project's development container they're
not required, and may not be of much use.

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

