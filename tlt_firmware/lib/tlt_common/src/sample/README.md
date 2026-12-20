# Sampling

Turns the sensor's ADC reads into 1 ms samples and finds when a
transition crosses the B goal among the subsamples.
Also describes the reference times the `ab` message reports against.

## Measurements and collections

-   **Sensor read:** one ADC conversion, every 2 μs, 500 to a millisecond.
-   **Subsample:** 25 reads, 50 μs, 20 to a millisecond.
    The crossing is found among these.
-   **Sample:** the 500 reads in a millisecond window centered on its
    time, so sample `n` covers `n × 1,000 ± 500` μs from the sample
    start.

The ADC stream runs continuously and keeps its recent history,
so a window can be copied after the fact.
That lets sampling start at the press,
though the code only gets to sampling after the key's release is
acknowledged.

## Files

-   `ms_window.{h|cpp}`: copies one millisecond of reads from the ADC
    stream and reduces it to a `Sample` and its subsamples.
-   `sample.h`: `Sample`, one millisecond's mean, median, and MAD,
    stamped with the window's center.
-   `sample_array.{h|cpp}`: `SampleArray`, a transition's samples
    and its `Latency`.
-   `latency.h`: `Latency`, the latency result of a `SampleArray`.
-   `crossing_tracker.{h|cpp}`: `CrossingTracker`, the first subsample past the
    goal that stays there, and the crossing before it.
-   `interpolate.h`: places the crossing between two subsamples.
-   `util.h`: `Direction` and `MinMax`, the brightness range a baseline
    and the crossing wait compare against.

## The times in an `ab` message

Every time is on the device's microsecond clock,
except the USB frame number, which counts the host's milliseconds.
There are three absolute reference times, of which two are reported:
the end of the refresh delay that schedules the press `S` and when
the press was queued `Q`.
The current presumed monitor refresh start `R` is computed
and appears as `Q`'s offset from `R`.

The tester reports the computer's latency, not the tester's own.
The start of the latency is when the tester puts the first key
in the USB HID queue array, time `Q`.
The time the refresh delay returns,
a little after the time it schedules the press for
to span the refresh interval, is time `S`.
The tester's latency and jitter in setting up the press
for the computer is `Q` minus `S`,
plus any oversleep by the refresh delay.

```text
device μs ─────────────────────────────────────────────────🡆

==== Location within the interval ====

schedule                 S: refresh delay's end, at the schedule (reported)
                         │
            R: refresh start
refresh     ├──────────────┤ hid_press_que_from_refresh_us


==== Transition Latency ====

queue                      Q: queue in USB HID array (reported, ~10 μs after S)
                           │  a: ack                     C: cross
                           │  │                          │
HID press ack              ├──┤ hid_press_ack_from_press_us
                       ┌───────┬───────┬───────┬───────┬───────┬───────┬───────┐
                       │ ms 0  │ ms 1  │ ms 2  │   …   │ ms n  │   …   │ ms z  │
                       └───────┴───────┴───────┴───────┴───────┴───────┴───────┘
Bright mean               20      20      20              49              60
`B` goal line cross        ├─────────────────────────────┤ cross_from_press_us
Latency reported           ├───────────────────────────────┤ latency_ms × 1,000


==== Extra data ====
                                 r  k
HID release                      │  │
                           ├─────┤ hid_release_que_from_press_us
                           ├────────┤ hid_release_ack_from_press_us

Bright median             20      21      20              50              61
       MAD                 0       1       0               3               1
       time                0       1       2               n               z

```

Not to scale: `S` to `Q` is ~10 μs, `Q` to the release ack about a
millisecond, and `Q` to `C` the latency.
The brightness readings are from the protocol's `ab.example.json`,
where `n` is 10 and the last sample, `z`, is 13.

-   `R`: the refresh start, as the tracker's lattice places it for this
    pass.
-   `S`: the end of the refresh delay, just after the schedule intended
    for the press queue.
-   `Q`: the actual queue time and sample start;
    window `ms 0` is centered on it, so it opens 500 μs before.
-   `a`, `r`, `k`: the press ack, release queue, and release ack.
-   `C`: the B goal crossing, inside window `ms n`, whose center is
    `latency_ms` × 1,000 μs after `Q`.

| JSON key | Base | Meaning |
|---|---|---|
| `press_delay_end_us` | device boot | `S`, when the refresh delay ended; `Q` − `S`, plus oversleep, is the tester's own lag |
| `hid_press_que_us` | device boot | `Q`, when the press began queuing |
| `hid_press_que_from_refresh_us` | `R`, modulo the period | where the press sat in the refresh, as the tracker saw it |
| `hid_press_ack_from_press_us` | `Q` | when the host polled the press |
| `hid_press_ack_frame` | host USB frames | the frame of that poll, on the host's clock |
| `hid_release_que_from_press_us` | `Q` | when the release began queuing, right after the press ack |
| `hid_release_ack_from_press_us` | `Q` | when the host polled the release, a frame or more later |
| `bright_ms` | `Q` | each sample's window center, in ms |
| `latency_ms` | `Q` | the sample whose window holds the B goal crossing, its nearest ms |
| `cross_from_press_us` | `Q` | `C`, the B goal crossing, interpolated |
| `device_message_us` | device boot | when the message was written |

Why each base:

-   **`R`, the refresh start,** is where the tracker puts the start of
    a refresh.
    The unreported sync transitions set it to their mean crossing,
    and each pass end moves it by the pass's mean crossing residual,
    or onto the fitted line once that fit is good enough.
    It's sent only through `hid_press_que_from_refresh_us`;
    `Q` minus that offset recovers it, modulo the period.
-   **`S`, the refresh delay's end,**
    is a clock read taken when the refresh delay returns,
    just before `Board::Type`, in `ABSampler::Sample`.
    It trails the time the delay aimed at by the delay's oversleep:
    a median of about 6 μs and at most 10 μs, on both a 2350 and a 2040.
    It's sent as `press_delay_end_us`,
    so the host can see the tester's own lag from there, `Q` − `S`.
-   **`Q`, the press queue,** is the moment the measurement starts.
    `Type` blocks until the release is acknowledged, so `Q` is known
    only a millisecond or more after it;
    the samples are copied from the ADC stream's history,
    so they still start from `Q`.
    It's absolute, so the host can line a transition up with other
    times: the refresh lattice, the USB frames, a host-side log.
    The other HID times are offsets from it, which keeps them small.
-   **The USB frame** is the host's clock, the one time here not on
    the device's crystal.

### Where `latency_ms` and the crossing agree

They're the same event at two resolutions.
`CrossingTracker` finds the first subsample at or past the goal that
stays there for the satisfying wait,
and interpolates the crossing between it and the subsample before.
`latency_ms` is the sample whose window holds the crossing.
When the run starts a window, the pair straddles the window's edge, so
the crossing can land in the window before the run's.

Because a window is centered on its ms, `latency_ms` is the crossing
rounded, not floored:
a crossing at 9,612 μs from `Q` is `latency_ms` 10.

