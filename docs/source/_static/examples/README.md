# Example images

This directory has the graphs for the examples page,
including their source data files.

Most are deliberately very clean to help explain graph elements.
They're not meant to be strictly representative of some system's results.

## Capture setup

The normal capture setup aims for reproducible conditions to find the
examples we need for the explanations.
The editor-under-test, Neovim, is powerful,
but we kept it to just its core for the simple examples.

-   Ubuntu 26.04 with Wayland and Sway, on an old workstation.
-   100 Hz monitor, to simplify the graph's HID timing display, holding
    -   Foot terminal: Yazi file manager for image preview
    -   Foot terminal: Graphing app
    -   Foot terminal: Editor-under-test `nvim -u NONE scratch`
        -   Editing a scratch text file
        -   Timing capture at the last line of that buffer.
-   Usually only a few other busy processes.

## Capture

Done into a folder outside the repository.
Selected examples are then moved into this folder.

Graphing app

```sh
uv run \
  --project ../typing-latency \
  tlt-graph serial /dev/ttyACM0 \
  --note-b3 "Xeon E3 v3, Ubuntu 26.04" \
  --note-b2 "Wayland Sway, 100 Hz screen" \
  --note-b4 "App: Neovim with neither plugins nor user config" \
  --app "Neovim editor in Foot terminal"
```

Editor

```sh
neovim -u NONE scratch
```
