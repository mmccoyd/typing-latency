# Example images

This directory has the graphs for the examples page,
including their source data files.

Most are deliberately very clean to help explain graph elements.
They're not meant to be strictly representative of some system's results.

The capture setup aims for reproducible conditions to create the
examples we need for the explanations.
The editor-under-test, Neovim, is powerful,
but we kept it to just its core for the simple examples.

## Capture setup

Done into a folder outside the repository.
Selected examples are then moved into this folder.

-   Machine
    -   Ubuntu 26.04 with Wayland and Sway, on an old workstation.
    -   With usually only a few other busy processes.
-   Monitors:
    -   100 Hz to simplify the graph's HID timing display
    -   60 Hz, PWM 80%, CCFL backlight to show PWM effect on pretest ranges
-   Foot terminals full screen wide.

-   Terminals for graph utility in `tl_log*/xyz`.
    -   Yazi file manager for image preview (top)
    -   Graphing app (middle)
-   Terminal with Editor-under-test (bottom)
    -   `nvim -u NONE scratch` for most of the examples
    -   Editing a scratch text file
    -   Timing capture at the last line of that buffer.

## Capture list

`nvim -u NONE scratch`, quiet machine.

-   Tidy: `backspace1`. tight spread, shows `ACK` clock lag.
-   Multi-key patterns: `backspace3`. Some lucky, rest two stage change.
-   Sensor moved: `backspace1`
-   PWM: one pass only, `space1`, CCFL PWM display at brightness 80%

`nvim` with normal full editor config, `nvim scratch.md`

-   Latency tail: `backspace1`. Full editor config, markdown file.

## Capture

Graphing app

```sh
uv run \
  --project ../../typing-latency \
  tlt-graph serial /dev/ttyACM0 \
  --note-b3 "Xeon E3 v3, Ubuntu 26.04" \
  --note-b2 "Wayland Sway, 100 Hz screen" \
  --note-b4 "App: Neovim with neither plugins nor user config" \
  --app "Neovim editor in Foot terminal" \
  --note ""
```

Editor

```sh
nvim -u NONE scratch
```
