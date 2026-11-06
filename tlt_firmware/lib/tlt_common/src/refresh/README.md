# Monitor refresh

The monitor's refresh interval as the tester sees it:
which rate is assumed, where each interval starts,
and when within one to press the next key.

-   `lattice.{h|cpp}`: `RefreshLattice`, the refresh period and a start
    tracked from observed `B` goal crossings; what the delay schedules onto.
-   `delay.{h|cpp}`: `RefreshDelay`, which spreads a run's AB transitions
    evenly across the refresh interval, in sub intervals shifted a little
    each pass, and delays until each target.
-   `fit.{h|cpp}`: `FitRefresh`, the refresh width from a line fit of a run's
    `B` goal crossings.
-   `user_hz_selection.h`: `UserHzSelection`, the refresh rate the user selected
    from `kMonitorHzOptions` in `config.h`, and the one place it becomes a
    period
