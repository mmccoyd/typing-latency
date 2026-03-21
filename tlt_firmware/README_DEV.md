# Firmware Development Notes

## Dev container scope

The dev container is focused on **native builds and tests**.
PlatformIO is pre-installed to support native test builds. Arduino board
builds are not supported — they require downloading board packages and the ARM
toolchain from the PlatformIO registry, which is outside the runtime firewall
allowlist.

## Native workflow in the container

Run the native unit tests:
```bash
pio test -e native_test
```

Generate `compile_commands.json` for full clangd support:
```bash
pio run -e native_test --target compiledb
```

Regenerate `compile_commands.json` after adding libraries or changing build flags.

## Arduino builds and uploads

Require PlatformIO on the host machine (outside the container):
```bash
pio run                            # build (default: pimoroni_tiny2040)
pio run -e rpipico2                # build for a specific board
pio run -e pimoroni_tiny2040 --target upload
```

See `AGENTS.md` for the full command reference and supported boards.
