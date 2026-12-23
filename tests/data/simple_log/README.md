# Creating `simple_log.json`

Simple log is a short sample that demos the fields.

Recapture from the device:

-   Tweak config as below
-   Run
-   Move with a PII scrub

Ideally with:

-   A 2040 with a clock that's a bit off, so the fit update shows better.
-   100 Hz screen, for a clean graph.

## Set `config.h` and flash

Enough passes for the adopted fit to be used in the last pass,
so start, final, and observed periods all differ.

```cpp
// This may cause issues with adopting the fit
// as it isn't many passes. Normal 10 gives a much longer lever arm
constexpr size_t kPasses = 6;           // was 10, with kSubIntervals left at 3
constexpr auto kSamplingTailAfterHold = impl::SpanMs{5}; // was 20

// Leave subsamples off, they make the file lines unwieldy.
// We can test them from the local notes folder capture.
// off allows all transitions to be plotted as an easy check of the capture.
constexpr bool kRecordSubSamples = false;
```

## Capture

-   `tlt-graph serial` arguments: Typical ones are fine,
    and all need not be filled in.
-   Bracing the sensor is fine and easier.
-   Use the first run after a boot or Hz change.
-   Select 100 Hz.
-   Select `backspace1` or `space1`.

## Copy to tests/data

Scrub machine details to more benign values on the way.
But leave the editor context, Neovim with no plugins.

## Restore `config.h`

Restore to the prior values.
