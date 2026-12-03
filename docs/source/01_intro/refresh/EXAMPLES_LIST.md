# Refresh examples

## Ideal

## Static

Hz plus synced once

Sync puts the longest subinterval 0 latency
1/6 th from the right edge of the real window.

### Real > selected

-   Gaps
    -   The actual refresh period is longer than the tester's
        Hz based model
    -   The between subinterval gaps created are modest
        at twice the normal between transition gap,
        instead of matching the between transition gap.
-   From the 1/6 start spacing,
    Two of the dark-blue should wrap around to a later latency.

### Real >> selected

-   Subintervals collapse into three tight clumps.
    They don't need to be separately countable.
-   From the 1/6 spacing, no split of the dark-blue's as they clump too much.

### Real < selected

-   Slight double coverage at the subinterval borders,
    hopefully visible in the graph

### Real == selected

-   Matches the ideal on spacing, but phase shifted by the
    1/6.
-   The 1/6 phase puts four first then two split,
    which, if accurate, is what we should display.

## Adaptive

Real >> selected

### When period fit isn't good enough


### Learning the period fit

Same initial sync as static.

Resyncs to b goal each pass.

Gets good fit.

### Using earlier period fit

Has good fit at start from prior test and keeps it.
