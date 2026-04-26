# Firmware development notes

Firmware-specific companion to the top-level `README_DEV.md`.
Covers PlatformIO commands and `compile_commands.json`
generation for both host and container work.

-   For adapting to a new board via GitHub Actions, with no local
    toolchain at all, see the user docs at
    [`docs/source/02_build/others.md`](../docs/source/02_build/others.md).
-   For the container side, see
    [`dev_docs/firmware_in_container.md`](dev_docs/firmware_in_container.md).

## Where things run

| Task                              | Host | Container               |
|---                                |---   |---                      |
| Edit source                       | yes  | yes                     |
| Native unit tests (`native_test`) | yes  | yes                     |
| Arduino board builds              | yes  | yes                     |
| Flashing (`--target upload`)      | yes  | no — no USB passthrough |

## Host PlatformIO setup

Install PlatformIO and link the `pio` command:

```sh
curl -fsSL -o get-platformio.py \
  https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py
python3 get-platformio.py
ln -s ~/.platformio/penv/bin/pio ~/.local/bin/pio
```

VS Code users can also install the PlatformIO IDE extension,
which wraps the same commands behind toolbar buttons. Open
`tlt_firmware/` (not the project root) so the extension finds
`platformio.ini` at the workspace root.

## Common commands

Run from `tlt_firmware/`:

```bash
pio test -e native_test                       # native unit tests
pio run                                       # build default (pimoroni_tiny2350)
pio run -e pimoroni_tiny2040                  # build a specific board
pio run -e pimoroni_tiny2040 --target upload  # flash (host only)
pio run -e native_test --target compiledb     # regen compile_commands.json
```

The full env list — boards and `-debug` variants — is in
[`CLAUDE.md`](CLAUDE.md) and [`platformio.ini`](platformio.ini).

## `clangd`

Regenerate `compile_commands.json` after any library or
build-flag change; clangd picks it up automatically. Both VS Code
clangd and Neovim LSPs read the same file. The "same-file
references only" symptom that comes up when a host-generated
`compile_commands.json` is reused inside the container is
documented in [`CLAUDE.md`](CLAUDE.md).
