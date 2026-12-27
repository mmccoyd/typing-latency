<!-- Shared description of the three graph panels.
     Included by 01_intro/how_we_measure.md, 04_use/basic.md,
     and 06_examples/index.md, each with its own lead-in sentence. -->

-   The top summary shows
    the latency of the transitions that satisfy the `B` goal.
    Transitions that never satisfied the goal
    use the max sampling time as their latency.
    Transitions at or past the goal before the press are excluded.
    The minimum, median, and maximum latency are labeled.
-   The middle plots
    the pretest `A` and `B` brightness values and ranges,
    the mean brightness and median absolute deviation
    of each AB transition vs. time, and
    the `B` goal line.
    Optionally, instead of the millisecond brightness,
    it shows the 50-microsecond
    [subsample brightness](#ex-pwm-dimming-example)
    for a few transitions.
-   The bottom optionally shows the queue and acknowledgment times of the
    first keypress of each transition, placed within the refresh interval.
    The press times are colored in three shades of blue that match
    corresponding brightness lines in the middle graph.
