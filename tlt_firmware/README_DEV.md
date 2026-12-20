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
(cd tlt_firmware; pio run -e native_test --target compiledb)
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

The firmware compiles two ways, so clangd reads two compile databases.
`.clangd` picks one by the file's path:

-   **Native:** `compile_commands.json`, for `tlt_common`, `tlt_native`,
    and the tests.
-   **Device:** `.pio/tidy/pimoroni_tiny2350/compile_commands.json`,
    for `lib/tlt_device/` and `src/`.
    `tidy.py` writes it whenever it checks a device file.

Regenerate both after any library or build-flag change,
from `tlt_firmware/`:

```sh
pio run -e native_test --target compiledb
python3 tidy.py src/main.cpp
```

### Editor setup

For the device files, clangd has to ask the Arm compiler where its
standard headers are, and it only runs a compiler you allow.
Add this to clangd's command line, then restart the editor:

```sh
--query-driver=**/arm-none-eabi-*
```

In Neovim, that's the `cmd` list of the clangd config.
In VS Code, it's the `clangd.arguments` setting.

### When clangd goes wrong

-   **A device file can't find `<cstdint>` or `size_t`:**
    clangd is running without `--query-driver`.
-   **A device file can't find its own header, such as `board/board.h`:**
    the device database is missing, so run `tidy.py` as shown earlier.
-   **A test can't find `gtest/gtest.h`, or "Find References" goes quiet:**
    `compile_commands.json` may have been written for a board.
    PlatformIO writes that one file for whichever env you name.
    Check which, and regenerate it for `native_test`:

    ```sh
    jq '.[0].command' compile_commands.json
    ```

The host and container share both files through the bind mount,
and each holds absolute paths from the side that wrote it.
If the paths differ between the two, regenerate on the side you edit from.
Plain `pio run`, `pio test`, and `--target upload` don't write either one.
