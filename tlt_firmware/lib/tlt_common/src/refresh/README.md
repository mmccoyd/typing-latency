# Monitor refresh

The tester's model of the computer monitor's refresh interval,
and the scheduling that spreads key presses evenly across it.
The model has a start, synced to the `B` goal crossing,
and a period, the user-selected Hz or a fit of observed crossings.

The user page `docs/source/01_intro/monitor_refresh.md`
describes the static and adaptive models and what each looks like in a graph.
Each header here documents its own mechanism and limits.
`kAdaptToMonitorRefresh` in `config.h` selects static or adaptive.

## Files

-   `model.{h,cpp}`: `RefreshModel`, the entry point: a run feeds it `B` goal
    crossings and pass ends, and it owns the lattice, the crossing window,
    and the fit below, adopting the fit once it's good enough.
    Its periods, their source, and the fit are what the `end` report sends.
-   `lattice.{h,cpp}`: `RefreshLattice`, the refresh period and a start
    tracked from observed `B` goal crossings; what the delay schedules onto.
-   `delay.{h,cpp}`: `RefreshDelay`, which spreads a run's AB transitions
    evenly across the refresh interval, in subintervals shifted a little
    each pass, and delays until each target.
-   `crossing_window.{h,cpp}`: `CrossingWindow`, a run's latest `B` goal
    crossings, and `FitCrossings`, the refresh period from a line fit of them.
-   `fit.{h,cpp}`: `RefreshFit`, the result of that fit,
    and whether it's good enough to adopt.
-   `user_hz_selection.h`: `UserHzSelection`, the refresh rate the user selected
    from `kMonitorHzOptions` in `config.h`, and the one place it becomes a
    period
