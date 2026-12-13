# Firmware development notes

This is a Firmware-specific companion to the top-level `README_DEV.md`,
covering PlatformIO commands and the `compile_commands.json`
generation for both host and companion `tl-codev` container work.

-   For adapting to a new board via GitHub Actions, with no local
    toolchain at all, see the user docs at
    [`typing-latency/docs/source/02_build/others.md`](../docs/source/02_build/others.md).
-   For the container side, see
    [`tlt_firmware/dev_docs/firmware_in_container.md`](dev_docs/firmware_in_container.md).
-   For what PlatformIO installs to build the firmware, and what chooses
    each version, see
    [`tlt_firmware/TOOLING_PLATFORMIO.md`](TOOLING_PLATFORMIO.md).

## Commonly needed

`compiledb` needs to exist and reflect current changes.
Otherwise, LSP results will be incomplete.

```sh
cd tlt_firmware
pio run -e native_test --target compiledb  # regen compile_commands.json
```

## Where things can be done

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

tio --list | grep by-id

# Capture UART log
tio -b 921600 --log --log-strip --log-file uart.txt /dev/serial/by-id/usb-Raspberry_Pi_Debug_Probe*

# Capture CDC log
tio --log --log-file cdc.txt /dev/serial/by-id/usb-Pimoroni_Typing_Latency_Tester*
```

The full env list — boards and `-debug` variants — is in
[`CLAUDE.md`](CLAUDE.md) and [`platformio.ini`](platformio.ini).

## `clangd`

Regenerate `compile_commands.json` after any library or
build-flag change; clangd picks it up automatically.
Both VS Code clangd and Neovim LSPs read the same file.

`compile_commands.json` lives at the PlatformIO project root and
is shared between host and container via the bind mount. PlatformIO
writes a single file per project, so a `--target compiledb` run on
either side replaces whatever the other side last generated. Plain
`pio run`, `pio test`, and `--target upload` don't touch the file —
only `--target compiledb` writes it. If "Find References" suddenly
goes quiet, check which env the file was last generated for:

    head -1 tlt_firmware/compile_commands.json   # quick eyeball
    jq '.[0].command' tlt_firmware/compile_commands.json  # if jq is around

and regenerate for the env you're actually editing against.
