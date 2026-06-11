# Host setup outside of editors

This describes terminal tools useful on the host.
Tools within editors are discussed in the editor files.

## Tools that should stay in sync with the container

The tools here should be kept in sync version wise
with those in the Dockerfile
so that settings created on the host or container still work
in the other.

-   `git`

Symlink pointers

-   `clangd` → `clangd-22`
-   `clang-format` → `clang-format-22`
-   `clang-tidy` → `clang-tidy-22`
-   `clang` → `clang-22`
-   `clang++` → `clang++-22`

Check with

```sh
update-alternatives --display clangd
```

## Tools that need not be in sync

For microcontroller serial port traffic

```sh
sudo apt install tio
```

For shell script linting on the host
(optional; only needed when editing `.sh` files
in a host editor outside the dev container).
The container ships its own `shellcheck` for in-container editing.

```sh
sudo apt install shellcheck
```

For shell script formatting on the host
(optional; same caveat as `shellcheck`).
`shfmt` isn't packaged for Debian trixie;
install from the upstream release if needed.
The container ships `shfmt` via the Dockerfile.

For Dockerfile linting on the host
(optional; only needed when editing the Dockerfile
in a host editor outside the dev container).
`hadolint` isn't packaged for Debian trixie;
install from the upstream release if needed.
The container ships `hadolint` via the Dockerfile.
