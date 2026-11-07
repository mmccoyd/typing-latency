# Monitor refresh

The monitor's refresh interval as the tester sees it:
which rate is assumed, where each interval starts,
and when within one to press the next key.

## Files

-   `model.{h|cpp}`: `RefreshModel`, the entry point: a run feeds it `B` goal
    crossings and pass ends, and it owns the lattice, the crossing window,
    and the fit below, adopting the fit once it's good enough.
    Its periods, their source, and the fit are what the `end` report sends.
-   `lattice.{h|cpp}`: `RefreshLattice`, the refresh period and a start
    tracked from observed `B` goal crossings; what the delay schedules onto.
-   `delay.{h|cpp}`: `RefreshDelay`, which spreads a run's AB transitions
    evenly across the refresh interval, in sub intervals shifted a little
    each pass, and delays until each target.
-   `crossing_window.{h|cpp}`: `CrossingWindow`, a run's latest `B` goal
    crossings, and `FitCrossings`, the refresh period from a line fit of them.
-   `fit.{h|cpp}`: `RefreshFit`, the result of that fit,
    and whether it's good enough to adopt.
-   `user_hz_selection.h`: `UserHzSelection`, the refresh rate the user selected
    from `kMonitorHzOptions` in `config.h`, and the one place it becomes a
    period
