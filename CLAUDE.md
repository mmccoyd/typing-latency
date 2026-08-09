# Typing latency tester

Covers what the project does, repo layout, and the firmware-host JSON protocol.

## Project overview

Typing Latency Tester measures most of the latency experienced while typing
by measuring the time from a microcontroller queuing a keypress for USB until
a light sensor detects a physical brightness change on screen.

The microcontroller acts as a USB keyboard,
types and deletes characters in the editor under test,
samples brightness with a light sensor,
and streams results as concatenated JSON over a second USB serial port.
The Python host utility reads that stream, logs it, and produces Altair graphs.

Building and testing the project depends on the tools described in
`TOOLING_*.md` files.

The project has an accompanying co-development Docker container,
but needs to remain self-contained without that container,
for use with a non-container development environment or building on GitHub.

## Repository structure

```
tlt_firmware/        Embedded C++ firmware (PlatformIO project)
tlt_protocol/        Schemas + tlt-protocol Python package (uv workspace member)
src/typing_latency/  Python host utility
docs/                User documentation in Sphinx (MyST markdown, PyData theme)

dev_docs/            Developer overview documents
docker/              Containerized AI-assisted development environment
tests/               Test code for Python utility
tlt_fake_computer/   Known latency "computer" from microcontroller and LED for tests
```

See `tlt_firmware/CLAUDE.md` and `src/CLAUDE.md` for details on each.
See `docker/CLAUDE.md` for details on the Docker development container,
including **commit conventions**.
Read that file before making any commits, even if another agent is actively
working in `docker/`.

## Firmware → host JSON protocol

Documents are concatenated JSON streamed over USB CDC serial at 115200 baud.

| `type` field  | When sent |
|---|---|
| `board_boot`  | When microcontroller tester board is started |
| `pre_start`   | Before each test run (host adds context info in serial mode) |
| `start`       | Test start metadata |
| `ab`          | Each timed A→B brightness transition result |
| `end`         | Test completion |
| `post_end`    | After test (host adds CPU% during serial mode) |
