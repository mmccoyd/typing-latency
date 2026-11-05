# Creating `simple_log.json`

Recapture from the device as a config tweak, run, and move with scrub is easy.

Ideally with:

-   A 2040 with a clock that's a bit off, so the fit update shows better.
-   100 Hz screen, for a clean graph.

## Set `config.h` and flash

Enough passes for the adopted fit to be used in the last pass,
so start, final, and observed periods all differ.

```cpp
constexpr size_t kPasses = 4;           // was 10, with kSubIntervals left at 3
constexpr size_t kSamplesExtraTail = 5; // was 40
```

## Capture

-   `tlt-graph serial` arguments: Typical ones are fine,
    and all need not be filled in.
-   Bracing the sensor is fine and easier.
-   Use the first run after a boot or Hz change.
-   Select 100 Hz.
-   Select space or backspace.

## Copy to tests/data

Scrub machine details to more benign values on the way.
But leave the editor context, Neovim with no plugins.

## Restore `config.h`

Restore to the prior values.
