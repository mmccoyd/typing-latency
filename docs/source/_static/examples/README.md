# Example images

Examples graphs to explain what the latency results can look like.
With their original data files as well.

## Capturing

To capture in a sibling folder to the repository.

```sh
uv run \
  --project ../typing-latency \
  tlt-graph serial /dev/ttyACM0 \
  --note-b3 "Xeon E3 v3, Ubuntu 26.04" \
  --note-b2 "Wayland Sway, 100 Hz screen" \
  --note-b4 "App: Neovim with neither plugins nor user config" \
  --app "Neovim editor in Foot terminal"
```

Selected examples can then be moved into this user documentation folder.
