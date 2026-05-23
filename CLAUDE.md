# Typing latency tester

**Scope:** what the project does, repo layout, and the firmware-host
JSON protocol.

## Project overview

Typing Latency Tester measures most of the latency experienced while typing
by measuring the time from a microcontroller queuing a keypress for USB until
a light sensor detects a physical brightness change on screen.

The microcontroller acts as a USB keyboard, types and deletes characters in the
editor under test, samples brightness with a light sensor, and streams results
as concatenated JSON over a second USB serial port. The Python host utility
reads that stream, logs it, and produces Altair graphs.

## Repository structure

```
tlt_firmware/        Embedded C++ firmware (PlatformIO project)
src/typing_latency/  Python host utility
tlt_protocol/        Schemas + tlt-protocol Python package (uv workspace member)
docs/                Sphinx documentation (MyST markdown, PyData theme)
```

See `tlt_firmware/CLAUDE.md` and `src/CLAUDE.md` for details on each.
See `docker/CLAUDE.md` for details on the Docker development container,
including **commit conventions** — read that file before making any commits,
even if another agent is actively working in `docker/`.

## Firmware → host JSON protocol

Documents are concatenated JSON streamed over USB CDC serial at 115200 baud.

| `type` field  | When sent |
|---|---|
| `pre_start`   | Before each test run |
| `start`       | Test start metadata |
| `ab`          | Each timed A→B brightness transition result |
| `end`         | Test completion |
| `post_end`    | After test (host adds CPU% during serial mode) |
