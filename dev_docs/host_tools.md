# Host setup outside of editors

This describes terminal tools useful on the host.
Tools within editors are discussed in the editor files.
Setting up Docker on the host is in the `tl-codev`
co-development container repository.

The tool versions derive from two things,
which we've kept in sync:

-   We used them and they work.
    Though others might as well.
-   The `tl-codev` container uses them.
    So if you use that container, staying in sync with it
    for some tools will make life easier.

## Tools where a container version sync would matter

If you're using the container,
the tools here should be kept in sync version wise
with those in the `tl-codev` container
so that settings created on the host or container still work
in the other.

### Git

-   Ubuntu 26.04 default: 2.53
-   Container current: 2.53.0
-   Host and container need to match.

Check status

```sh
which git
git --version
```

### Clang suite

-   Host default: 21 (in Ubuntu 26.04)
-   Container uses 22.
-   Host needs to match.
-   Ubuntu has 22 in universe, so install is simple.

These steps assume a clean Ubuntu 26.04 with no clang.

Check status

```sh
apt-cache policy clangd               # Check default version available in repo
apt-cache policy clang-22 clangd-22 clang-format-22 clang-tidy-22  # 22 in repo?
update-alternatives --display clangd  # Check current alt setup
```

Install `clang-22` on host and point unversioned tool names to it.

```sh
sudo apt install clang-22 clangd-22 clang-format-22 clang-tidy-22
sudo update-alternatives \
    --install /usr/bin/clangd     clangd       /usr/bin/clangd-22 220 \
    --slave /usr/bin/clang        clang        /usr/bin/clang-22 \
    --slave /usr/bin/clang++      clang++      /usr/bin/clang++-22 \
    --slave /usr/bin/clang-format clang-format /usr/bin/clang-format-22 \
    --slave /usr/bin/clang-tidy   clang-tidy   /usr/bin/clang-tidy-22
```

Verify

```sh
clangd --version        # expect 22.x.y
clang-format --version  # expect 22.x.y
update-alternatives --display clangd
```

## Tools that need not be in sync

### Serial port

For microcontroller serial port traffic

```sh
sudo apt install tio
```

### Shell lint and format

For shell script linting on the host
(optional; only needed when editing `.sh` files
in a host editor outside the dev container).
The container ships `shellcheck`.

```sh
sudo apt install shellcheck
```

For shell script formatting on the host
(optional; same caveat as `shellcheck`).
Install from the upstream release if needed.
The container ships `shfmt` via the Dockerfile.

### File manager

[Yazi](https://github.com/sxyazi/yazi)
is the in-container file manager,
which is lightweight, fast, and has built-in image preview.
It's also a powerful choice for the host.
Void, Gentoo Guru, and Arch have it.
Ubuntu and Debian don't, except for snaps.

For Ubuntu/Debian, the non-snap option is to
download the `.deb` and have apt install it,
pulling in any missing helper apps as dependencies.
Yazi doesn't provide an attestation or checksum on GitHub,
so a first download is trust-on-first-use.

```sh
VER=26.5.6
wget https://github.com/sxyazi/yazi/releases/download/v${VER}/\
yazi-x86_64-unknown-linux-gnu.deb
sudo apt install ./yazi-x86_64-unknown-linux-gnu.deb
```

For Void

```sh
# With just core optional extras
sudo xbps-install -S yazi jq fd ripgrep fzf zoxide
# More extras
sudo xbps-install ffmpeg7 p7zip poppler ImageMagick
```

