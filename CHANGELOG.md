# Changelog

Notable changes to the Typing Latency Tester project.

## [Unreleased]

### User-visible changes

#### Documentation

-   The home page and the basic use page, now titled
    "Measuring typing latency", say what the tester measures
    in the words people search with.
-   The home, basic use, and collect parts pages carry
    descriptions for search results.

## [v0.1.0-beta.1] — 2026-12-28

Covering: `firmware` 0.1.0-beta.1, `protocol` 0.2.0b1, `graph` 0.1.0b1

The first beta release.
The firmware, the protocol, and the graph utility
are unchanged from alpha.13, other than the move to beta.1.
The one change a user would see is the wire format's version name,
so update the firmware and the graph utility together.

### User-visible changes

#### Firmware 0.1.0-beta.1

-   `data_format_version` in each message is `0.2.0-beta.1`.
    The message shape is unchanged from `0.2.0-alpha.1`.
-   The firmware is otherwise unchanged from 0.1.0-alpha.11.

#### Protocol 0.2.0b1 (`tlt-protocol`)

-   `data_format_version` is `0.2.0-beta.1`, renamed from
    `0.2.0-alpha.1` for the beta.
    The schemas accept the same messages as 0.2.0a3.

#### Graph 0.1.0b1 (`typing-latency`)

-   Expects `data_format_version` `0.2.0-beta.1`.
    With alpha firmware, or a log saved from it, the utility warns once
    of a protocol version mismatch and then graphs as before.
-   Requires `tlt-protocol` 0.2.0b1 or later, so an upgrade brings
    the protocol package that names the same version.
-   The utility is otherwise unchanged from 0.1.0a13.

#### Documentation

-   The demo and example logs carry the new `data_format_version`.

## [v0.1.0-alpha.13] — 2026-12-28

Covering: `graph` 0.1.0a13

A documentation cleanup after the first public releases.
The graph utility installs from PyPI by name,
and its help and PyPI page are tidied.

### User-visible changes

#### Graph 0.1.0a13 (`typing-latency`)

-   The `tlt-graph` help uses consistent naming for the output
    files `latest.{json,png}` and `YYYY-MM-DDTHH-MM-SS.{json,png}`,
    and the `file` help says what the `.png` beside the log is named.
-   The PyPI page links the releases page and the PyPI project.
-   The utility's behavior is unchanged from 0.1.0a12.

#### Documentation

-   The basic use page installs the graph utility from PyPI,
    with `uv tool install typing-latency`, in place of a release tag,
    and gives the upgrade command for an existing install.
-   `INSTALL_GRAPH_UTILITY.md` drops wording from before the release.
-   The README links the releases page and the PyPI project.

## [v0.1.0-alpha.12] — 2026-12-27

Covering: `protocol` 0.2.0a3, `graph` 0.1.0a12

A graph `--short` option omits the usually unneeded queue and
acknowledgment graph.

### User-visible changes

#### Protocol 0.2.0a3 (`tlt-protocol`)

-   Version bumped only to pull in a package description cleanup.

#### Graph 0.1.0a12 (`typing-latency`)

-   A shorter graph that omits the queue and acknowledgment graph
    and uses a less tall brightness graph can be created by using
    the `--short` command line option, to `serial` or `file`.
    A bottom text `Refresh:` line reports the refresh fit.
    `GRAPH_SHORT` in `config.py` sets the default, which `--short`
    or `--no-short` overrides.

#### Documentation

-   Describes the `--short` graph option.
-   Uses a short graph for the index and basic use pages.
-   Clarifies the release verification steps.

## [v0.1.0-alpha.11] — 2026-12-26

Covering: `firmware` 0.1.0-alpha.11, `protocol` 0.2.0a2, `graph` 0.1.0a11

This release adds attestation to the build artifacts.
The firmware and both Python packages are the same code as alpha.10,
rebuilt so each file carries a signed record of the build that made it.

### User-visible changes

#### Firmware 0.1.0-alpha.11

-   Each prebuilt `.uf2` has a build provenance attestation,
    signed through Sigstore, naming the repository, workflow, and commit
    that built it.
    The release includes it as a `.uf2.sigstore.json` file beside the
    `.uf2`, so it can be checked with `cosign`, which needs no GitHub
    account, or with `gh attestation verify`.
-   The firmware is otherwise unchanged from alpha.10.

#### Protocol 0.2.0a2 (`tlt-protocol`)

-   The files on PyPI carry an attestation, shown as provenance on each
    file's page, naming the repository, workflow, and commit that built
    them.
-   The schemas and `data_format_version` are unchanged from 0.2.0a1.

#### Graph 0.1.0a11 (`typing-latency`)

-   The files on PyPI carry an attestation, the same way as `tlt-protocol`.
-   The utility is otherwise unchanged from 0.1.0a10.

#### Documentation

-   The "Verifying a release" page's check of how a file was built
    applies from this release, the first with published provenance,
    and its `cosign` command is corrected.

### Internal changes

#### Repository

-   A GitHub workflow publishes both Python packages by PyPI trusted
    publishing when a release tag is pushed, with no stored token,
    after a maintainer approves the run.
-   `CITATION.cff` links the documentation site and the PyPI page.

### AI use

Work is still AI or human done with human review.
A co-development workflow, not an AI orchestrated agent tree workflow.

## [v0.1.0-alpha.10] — 2026-12-25

Covering: `firmware` 0.1.0-alpha.10, `protocol` 0.2.0a1, `graph` 0.1.0a10,
`fake` 0.1.0-alpha.1

This is the first public release. The tester:

-   Types only printable keys and Backspace, with no modifier other than left
    Shift, as a guard against running commands with Tab, Enter, a shortcut,
    or other control actions.
-   Reports latency as the nearest millisecond, not rounded up to the next.
-   Uses the observed monitor refresh interval for a more uniform sampling
    distribution.
-   Uses continuous 50-microsecond subsamples that are the trimmed mean
    of 25 12-bit ADC readings, and optionally reports those subsample means.
-   Per millisecond, reports the mean of the subsamples for more precision,
    in addition to the median.
-   Reports measures it doesn't take as null with a reason, instead of using
    a stand-in number.

The release tag is now signed by a maintainer key.

### User-visible changes

#### Firmware 0.1.0-alpha.10

-   The tester types only the keys on an allow list:
    letters, digits, and symbols, each bare or with left Shift,
    and Backspace and Space, bare only.
    It logs and drops any other key or modifier in a custom pattern,
    where it used to refuse only Enter and Tab.
    So a pattern can't send Control+M, Control+J, or Control+I
    in their place, nor Escape, a function key, or a shortcut.
    A custom pattern can no longer use the arrow keys or Delete.
    The built-in patterns are unchanged and have used only
    `#`, Space, and Backspace.
-   Brightness
    -   Has a finer resolution from a trimmed mean of 12-bit reads,
        instead of the median of a few 10-bit reads.
    -   Each 1 ms sample reports the mean brightness,
        not just the median and MAD.
    -   A transition whose sensor stream failed says how,
        and one with no brightness at all sends `[null]` for it.
-   Latency
    -   Is timed from the press queue, as documented,
        not from a clock read about 10 μs before it,
        so the tester's own lag and jitter no longer add to the result.
    -   Is optionally reported as the `B` goal crossing,
        interpolated in microseconds.
    -   Is the millisecond whose `[-0.5, +0.5)` window holds the
        interpolated `B` goal line crossing, the nearest ms.
        It used to be the first whole ms at or after the crossing,
        `(-1, 0]`, which read about 0.5 ms higher on average.
    -   Is sent as `null` beside a reason when a transition has no valid
        latency, instead of a stand-in number,
        such as 0 when the brightness was already past the goal.
    -   Is still the last sample's ms when the brightness never crossed
        the goal, now beside a `never_crossed` reason,
        so a long latency stays in the results rather than dropping out.
    -   Is summarized at the end, and in the typed report,
        over only the transitions that have one,
        which includes those that never crossed.
        With none, the typed range reads `--- --- ---`.
-   Baseline
    -   The `A` and `B` ranges span the subsample values,
        the same type of values the `B` goal crossing is judged on.
        This shifts the goal and thus the reported latency.
    -   A test whose A and B ranges are too close stops before its
        transitions, as before, and `start` now says why,
        with a `goal_fail_reason` of `low_separation`.
        If the ranges overlap in whole codes, no goal is created,
        and `bright_b_goal` is `null`
        instead of reporting the B range edge.
    -   A baseline cut short by a sensor stream failure stops the test,
        and `start` gives the stream failure and `sampling_failed`.
        An A or B with no brightness at all sends `[null]` and a null range.
        Before, its range read as zeros,
        which could set a made-up goal the test went on to time against.
-   The `B` goal line is judged against the trimmed-mean subsample values
    staying at or past it, not just the whole-millisecond summary brightness.
    This makes the crossings stricter.
-   HID acks are stamped in the USB interrupt, closer to the hardware ack.
    On a Tiny 2350, the earlier stamp from the TinyUSB callback trailed it
    by 5 to 18 μs on press and 5 to 10 μs on release.
-   Refresh interval resync and fit allow distribution of presses
    across the refresh interval.
    -   The tester syncs to the monitor's refresh start before each test,
        from untimed `AB` transitions, and resyncs after each pass.
        This replaces randomizing the initial keypress time.
    -   The tester fits the monitor's refresh period from the times
        the brightness crossed the `B` goal,
        and uses that period for its keypresses.
        This keeps long tests evenly spanned across the refresh interval.
        It adopts a fit with enough crossings and low enough error,
        within 1,500 ppm of the selected rate.
        Clean runs have adopted the fit after the third timed pass.
    -   A good fit is used in later tests, until power-off or the
        **Hz** button is used, so the later tests avoid the larger press gap
        the first test can show when it adopts its fit.
    -   If the monitor isn't running near the user selected Hz,
        the crossings won't fit
        and the test stays on the selected rate.
    -   The per-pass resync and the period fit's use can be
        turned off together,
        with `kAdaptToMonitorRefresh` in the firmware's `config.h`.
        A test then uses the selected Hz and the sync before its first pass
        throughout.
        The `end` message reports the period the test observed either way.
-   Subsample reporting
    -   `start` sends the `subsamples_per_ms`, `subsample_scale`, and
        `bright_b_goal_subsample` fields.
    -   `ab` sends `bright_subsample_mean` based on the build parameter,
        `kRecordSubSamples`, which defaults to false.
-   Patterns
    -   The tester starts on the `hash1` pattern, because the one-key
        patterns provide the most accurate report of latency.
        The other one-key patterns follow it in the **Pattern** button order,
        (`backspace1`, and `space1`)
        and then the multi-key patterns,
        (`hash3`, `backspace3`, `space3`, and `drag3`).
    -   The **Pattern** button's patterns and their order can be changed
        in `kPatternsActive` in the firmware's `config.h`.
        A build can list a subset, in any order.
    -   A pattern's key sequence holds up to 16 keys.
        The longest built-in sequence is 6.

-   The default **Hz** options replace 75 with 165.
-   The hardware report includes the firmware version, build date,
    and build commit.
-   The status LED colors are enabled on the Tiny, QT Py, and XIAO boards,
    not just the ProMicro.
-   The keyboard advertises HID boot protocol support,
    with the same bytes on the wire.
-   The sampling tail is trimmed to the 10 ms hold plus only a 20 ms tail,
    so traces show more detail instead of a long tail.
-   On a fatal error the tester turns its status LED red and may
    send a `fatal_error` document, which the schema doesn't yet
    define, so a validating reader stops on it.

#### Protocol 0.2.0a1 (`tlt-protocol`)

Protocol reports the brightness mean per time sample
and may optionally report
the `B` goal crossing as a finer resolution latency
and the observed fit of the refresh interval.

-   Brightness
    -   `start`'s pretest `A` and `B` brightness arrays,
        `bright_a_base_mean` and `bright_b_base_mean`,
        have changed from per-millisecond brightness medians
        to the per-millisecond mean of the subsamples,
        the same statistic as `ab`'s new `bright_mean`.
    -   The pretest `A` and `B` ranges,
        `bright_a_base_range` and `bright_b_base_range`,
        have changed from the span of the per-millisecond samples
        to the span of the 50-microsecond subsamples,
        the same type of values that the `B` goal line crossing is judged on.
        So the range for `A` or `B` can be wider than the millisecond values
        in its sample array.
    -   Brightness values range to 4095, from 1023, in finer steps.
-   `data_format_version` is `0.2.0-alpha.1`.
    Streams at an older `data_format_version` no longer validate.
-   The schema now allows a pre-release suffix.
-   `tlt-protocol` declares its `jsonschema` and `referencing` dependencies,
    so a standalone install no longer fails on import.
-   `pre_start`'s host `cpu_freq` may be null,
    for a computer that reports no CPU frequency.
-   Host `time` values in `pre_start` are ISO 8601 extended,
    such as `2026-12-08T07:39:58`, in place of `2026-12-08-073958`.
    They remain local time with no time zone.
-   A measurement with no valid data is null, not a stand-in number,
    as the `tlt_protocol/README.md`'s "Failures" section describes.
    `ab`'s `latency_ms` may be null,
    and its brightness arrays may hold null entries.
    A latency that never crossed the goal isn't null:
    it's the last sample's ms, with a `never_crossed` reason.
    `end`'s `latencies_ms` may hold null entries,
    and its `min_median_max` and `histogram` are null with no latency.
    `start`'s baseline arrays may hold null entries,
    and its ranges and goal may be null.

New required fields

-   `pre_start` requires `device_test_start_ms`, the tester's uptime
    at test start, as a lightweight test ID.
-   `start` requires the subsample settings
    (`subsamples_per_ms` and `subsample_scale`)
    and goal (`bright_b_goal_subsample`).
-   `start` requires `monitor_period_start_us`, the period the test starts
    from: the selected rate's, or a fit carried from an earlier test.
-   `ab` requires `press_delay_end_us`, when the refresh delay that
    schedules the press returned; its gap to `hid_press_que_us` is the tester's own lag.
-   `ab` requires `hid_press_ack_frame`,
    which allows easier verification of the tester's accuracy
    with the fake computer.
-   `ab` requires `bright_mean`, the per-sample mean brightness,
    in whole sensor units like the median and MAD.
-   `end` requires `monitor_period_final_us`,
    the period the test's last presses used,
    and `monitor_period_final_source`, which names it as `selected`,
    `earlier_fit`, or this test's `fit`, so a reader needn't compare periods
    that can coincide.

New optional fields

-   `ab` may include `cross_from_press_us`, the B goal crossing in μs,
    the finer latency beside `latency_ms`.
-   `ab` may include the means of each subsample, `bright_subsample_mean`.
-   `ab` may include `latency_fail_reason`, present whenever
    `latency_ms` is null, and as `never_crossed` beside the last sample's ms,
    and `bright_fail_reason`, when the sensor stream failed.
-   `end` may include `latency_fail_reason`, present when any transition
    failed, so whenever `latencies_ms` has a null entry:
    the reason those transitions share, or `multiple`.
-   `start` may include `goal_fail_reason`, `sampling_failed` or
    `low_separation`, advising against timing the test,
    and present whenever `bright_b_goal` is null.
    Some cases keep a goal, so one that isn't null may still be unfit.
    `start` may include `bright_fail_reason`, when the sensor stream
    failed during the baseline.
-   `end` may include `observed_refresh_period_us`, `observed_refresh_resid_us`,
    `observed_refresh_frames`, and `observed_refresh_crossings`, all or none,
    describing the test's own fit.
    Tester board clocks differ, so two boards can read the same monitor
    about 100 ppm apart.

Renames

-   `start`'s `monitor_assumed_refresh_hz` became `monitor_rate_selected_hz`.
-   The brightness keys share a `bright_` prefix, and name quantity then statistic:

    | Message | Was | Now |
    |---|---|---|
    | `ab` | `bright_samples` | `bright_median` |
    | `ab` | `mad_samples` | `bright_mad` |
    | `ab` | `time_ms_samples` | `bright_ms` |
    | `start` | `a_base_brights`, `b_base_brights` | `bright_a_base_mean`, `bright_b_base_mean` |
    | `start` | `a_separation`, `b_separation` | `bright_a_base_range`, `bright_b_base_range` |
    | `start` | `b_goal` | `bright_b_goal` |

-   `ab`'s `sub_interval` became `subinterval`.
-   Time keys end in their unit: `ab`'s `hid_press_que_timestamp_us`
    became `hid_press_que_us`, and `end`'s `latencies` became `latencies_ms`.

#### Graph 0.1.0a10 (`typing-latency`)

-   Brightness traces use the per-sample mean.
-   The refresh period used in the last few presses is
    named in the USB queue and acknowledge subtitle,
    marked as selected, fit, or earlier fit.
    It adds the rate this test observed where that differs,
    or says there was no refresh fit if the test found none.
    Fitted rates show 2 decimals;
    live graphs name no period until the test ends.
-   The selected Hz is shown with up to three decimals.
-   The histogram bin size is configurable, `HISTOGRAM_STEP_SIZE_MS`.
-   When the tester sends subsample data,
    the normal pretest traces, goal line, and brightness traces
    are replaced by the subsample goal line and first six
    subsample traces.
-   The resolution of saved PNG images is halved to 72 ppi, for space.
-   Minor latency grid lines are fainter.
-   Serial mode no longer stops at the first test on a computer
    that reports no CPU frequency, such as some virtual machines
    and ARM boards.
    The graph shows `---` for the frequency there.
-   A transition with no latency or missing brightness is graphed
    and logged, rather than stopping the run.
    Nulls keep the log's columns aligned.
    -   The histogram and summary cover only the transitions with a
        latency; with none, the status line reads `--- | --- | ---`.
    -   A brightness trace breaks where a sample has no brightness,
        and the rolling mean treats each side of the gap as an end.
    -   With no latency, the goal line spans the sample times,
        rather than the latency range.
-   A test stopped at its baseline, with null entries, ranges, or goal,
    is read, and serial mode goes on to the next test.
    As before, it isn't graphed.
-   Input that isn't a message stream gets a message, not a traceback:
    a log file that's cut off, isn't JSON, or is a directory,
    and a serial port opened while the tester is partway through a message.
    Serial mode then stops; start it again.
-   The lockfile runtime dependencies are updated to their current versions:
    altair 6.3, numpy 2.5, pyarrow 26, ijson 3.6,
    and typer 0.29, which brings in pydantic.
-   Log and graph files
    -   Are named as `2026-12-08T07-39-58.json`,
        in place of `2026-12-08-073958.json`.
    -   Capture logs end with a newline,
        so line-based tools read the last document.

#### Documentation

-   The safety page
    -   Is organized by theme, not a list of bullets.
        It lists every key the tester can type, by keycode.
    -   Names the files that set what the tester types,
        `patterns_defined.cpp` and `config.h`.
-   Describes how long-test refresh interval issues are resolved.
-   A dimmed PWM display example is shown, with full bright as the solution.
-   The refresh model includes sketches of the models with various mismatches.
-   Graphs were recaptured with the new firmware and graphing features.
-   The tester buttons are named **Test**, **Pattern**, and **Hz**,
    instead of **Run Test**, **Change Pattern**, and **Change Hz**.
-   The board wiring pages
    -   Were reworked for clarity, with pinout links added.
    -   Describe the UART wiring for debug log monitoring.
-   The accuracy page describes the incomplete reference-latency system.
-   Failure reporting was added.
-   A `CITATION.cff` file was added.
-   `ISSUES.md` has a "Known problems" section.

### Internal changes

#### Firmware

Change

-   Time ranges are kept as 32-bit spans, `SpanUs` and `SpanMs`,
    as they're short:
    a sample's or crossing's time since the press, a latency,
    a HID ack delay, a refresh offset, or a delay to wait.
    Clock readings stay 64-bit `Microseconds` and `Milliseconds`.
    The hand casts at every print site and the 64-bit histogram constants
    are eliminated, and a `-Wconversion` build of the project's own code
    is clean.
-   `Pin` is a `uint8_t`, wide enough for the RP2350's 48 GPIO pins.
-   The HID ack flag is named `tinyusb_report_ack`.
-   Board pin definitions and RGB LED code were moved to
    `tlt_device/src/board` in `pins.h` and `rgb_led.cpp`.
-   `benchmark/` boot metrics time how long processing the ADC stream
    takes, and log it to UART.
-   A fourth `Dev` button was added. It does nothing by default,
    but can be set to do a raw ADC capture and log.
-   The firmware builds as C++23, as `gnu++23`, up from C++17.
    The earlephilhower pico-core moved its PlatformIO builds to `gnu++23`,
    and the native test build now matches it.
    Several parts of the code were migrated to C++23 style,
    including more use of compile-time constants.
-   Errors use the standard library's `std::expected`,
    replacing the vendored `tl::expected`.
-   The code for fatal errors is in `tlt_device`,
    so `tlt_common` includes no device header.
-   The PlatformIO platform is pinned to a commit.
-   clang-tidy checks the `CPP.md` rules, run by `tidy.py` over
    both the native and device builds.
    The tree passes clang-format and cpplint,
    and clangd reads the device build.


#### Graph

-   Each message is parsed once into its own record in `data/`,
    such as `Start` and `Ab`, so the protocol's key names are read
    in one place per message.
    `Trial` holds the records and the per-transition series,
    `Brightness` and `HidTimes`, as attributes, in place of its accessors,
    and each graph takes just the parts it draws.
-   An `ab` message that arrives before its `start` is logged and dropped.
-   Tests report coverage.

#### Python tooling

-   uv 0.13 is required, and Read the Docs builds on Python 3.14.
-   Linters and tests are current:
    ruff 0.17.5, mypy 2.4, pylint 4.1, pytest 9.2, and ty 1.5.0.
    ty's checks on altair chart chains are suppressed,
    pending a ty fix for its signature-copying decorator
    ([ty#2520](https://github.com/astral-sh/ty/issues/2520)).
-   The docs build is current:
    Sphinx 9.2, MyST-Parser 5.2, PyData theme 0.24,
    sphinx-autodoc-typehints 3.17, and sphinx-design 0.8.

#### Repository

-   An `.editorconfig` sets indents and final newlines,
    and `shfmt` reads its format from it.
-   The Sphinx Pikchr extension shares chunks between diagrams.

#### AI

-   The firmware's C++ conventions are in `tlt_firmware/CPP.md`.
-   The fake computer's Rust conventions are in `tlt_fake_computer/RUST.md`.

#### Fake reference latency computer 0.1.0-alpha.1

-   Has a detailed specification and internals as Sphinx documentation.
-   Boots and exercises parts of the HID to LED path with synthetic data.
-   Enumerates the HID and CDC USB interfaces from the tester.
-   Shifted to Rust on a Pi Pico 2 plus a Pi Debug Probe.
-   Has a wider Clippy floor and a release Clippy job.
-   Has its documents marked as stale in their description of
    how the tester times things.

### AI use

Work is still AI or human done with human review.
A co-development workflow, not an AI orchestrated agent tree workflow.

## [v0.1.0-alpha.9] — 2026-09-13

Covering: `firmware` 0.1.0-alpha.9, `protocol` 0.1.0a9, `graph` 0.1.0a9

For the safety of the user's computer, the firmware guards against
the `return` or `tab` keys being sent over its HID keyboard connection.
The user's computer would often interpret those as a request
to run a command or to shift the input focus.
The AI container setup was moved to a separate repository,
and the firmware gained its own version number.

### User-visible changes

#### Firmware 0.1.0-alpha.9

-   For the user's computer security, `return` and `tab` were removed
    from the tester's typed strings and guarded against in the USB send path.
-   The initial keypress time is randomized for each run,
    de-syncing it from the host's 1 ms USB polling phase.
-   Three sub intervals are used, not four, so the graph shades are distinct.
-   Has its own version number, which is sent at boot and test start
    and used for the firmware `.uf2` file names on GitHub.
    Decoupling firmware version bumps from other components.
-   `device_message_us` and `hid_press_que_timestamp_us` are
    sent as holding unsigned 64-bit values,
    removing wrap issues.
-   The default Hz list drops `59.95`.

#### Protocol 0.1.0a9 (`tlt-protocol`)

-   Required fields `firmware_version` and `b_goal` added.
-   `device_message_us` and `hid_press_que_timestamp_us` are documented
    as holding unsigned 64-bit values, removing wrap issues.
-   License text added.
-   Version 0.1.0a9 used for the initial release test, not 0.1.0.
    No versions had been released yet,
    so this and the above protocol changes don't bump the protocol version.

#### Graph 0.1.0a9 (`typing-latency`)

-   The tester's brightness goal line is shown, not a re-derived one.
-   More distinct brightness trace colors from firmware's fewer sub intervals.
-   `py.typed` markers added.
-   Package metadata prepared for PyPI.

#### Documentation

-   User documentation
    -   Intro starts with use and graph images, showing the graph utility CLI.
    -   Computer and data safety is updated.
    -   Issues page is a diagnostic troubleshooting guide.
    -   Accuracy is discussed briefly.
    -   Windows serial ports and cursor settings are described.
    -   Verification page covers checking the prebuilt firmware downloads.
    -   Operation diagram is improved and shows above the overview index.
    -   Graph examples show a latency tail separate from a multi-key pattern.
    -   Figures have captions and improved alt text.
    -   Clock drift is explained with the HID `ack` graph.
    -   Demo and example captures redone with new protocol fields and firmware.
    -   Bare data capture with `tio` is described.
-   Issue templates added.
-   Signing key added in `.github/allowed_signers`.
-   README_DEV editing tool tiers are better described; CONTRIBUTING is updated.
-   arch/timing.md describes the three clocks that interact.
-   Serial ports discussion in `tlt_firmware` updated for recent class changes.

### Internal changes

#### Firmware

Changes

-   64-bit times are used, eliminating 71-minute wrap worries.
-   Pattern list API is infallible, allowed by the data's static assert.

Fixes

-   `SampleArray` count is accurate when sampling runs to capacity,
    not over by one.
-   Pattern table init is deferred to first use, not an unspecified ordering.
-   The debug UART's `Clock now, ms` prints at full width, a true
    uptime past 49 days rather than a wrapped one.
-   Overrunning the `DelayUntil` compute budget clamps the extra delay to zero,
    preventing a hang under heavy debug logging.

#### Protocol

-   The capture check path was fixed, and the user documentation examples
    were added to the test.

#### Fake computer

-   Design and notes tidied. Still only a bare skeleton.

#### AI and Docker

-   The AI co-development containment setup was moved
    to the `tl-codev` repository, which will be public shortly.
-   Guidance and commit tooling improved.
-   An AI container privilege escalation route was removed.

### AI use

Work is still AI or human done with human review.
A co-development workflow, not an AI orchestrated agent tree workflow.

## [v0.1.0-alpha.8] — 2026-05-26

The firmware-to-host JSON transport is a formal, versioned protocol.
Users can build firmware from GitHub, and the Python graph utility shows
live measurement feedback and has a more spec-tested core.

### Added

- **JSON protocol** with a published JSON Schema and an importable
  `tlt-protocol` package, so downstream tools consume the stream on a stable
  contract. Adds a `board_boot` message.
- **Users can build firmware from GitHub**: a version tag builds the prebuilt
  boards and stages a draft release; custom `my_*` boards build on every push.
  A fork can download its own firmware without a local toolchain,
  starting from the `my_foo_board` env template.
- **Live status UI** in the host utility during latency measurement.
- Backspace one and three typing patterns, for light to dark AB shift.

### Changed

- **Protocol messages reshaped**: a shared envelope (`data_format_version`,
  `device_message_us`) now wraps every message, and `ab` adopts a less confusing
  naming schema.
- **Stream validation**: the host checks each message against the schema, from a
  version-mismatch warning up to stopping the run.
- User documentation improvements.
- Default board is now the Pimoroni Tiny 2350.
- The AI development environment moves to a bare rootful Docker container
  instead of a host VSCode connected dev container to tighten security.
- Library dependencies bumped to more recent versions.

### Fixed

- Duplicate graph output files are no longer overwritten.
- `rolling_mean` corrected for the two-element case.
- The firmware's typed median now matches the host's `np.median`.

### AI use

Built with the container's AI-assisted workflow,
with pinned dependencies and bounded network egress for more confidence that
the release was committed and built as intended.
Now with a `/verify` test validation step gating commits before they're drafted.
The AI environment was hardened further,
including by disconnecting it from VSCode IPC.
The protocol, host, and CI work were AI-drafted and human-reviewed.
This release broadens the AI-use disclosure.


## [v0.1.0-alpha.7] — 2026-05-11

Development moves to AI-assisted in a VSCode dev container.
Some measurement math is fixed and user documentation improved.

### Added

- **Documentation site** in Sphinx (Read the Docs) with a system
  operation overview diagram, board-neutral firmware and other-board
  wiring guidance, and data-safety guidance up front.
- Code and prose checkers: Pylance, ty, MyPy, gitlint, shellcheck, shfmt,
  hadolint, Typos, Harper, CSpell, Vale, and LTeX.
- Test: C++ test cases for sampling code.
- Test: Initial fake-computer to check latency measurements on.
- Move to **AI-assisted** VSCode dev container and tighten its security
  and code setup.

### Fixed

- Timing is stored in microseconds rather than milliseconds.
- `SampleArray` aligns on elapsed time, with an off-by-one corrected.
- HID timestamps initialize to zero.
- Python host-utility quality pass corrected bugs, graph-module imports,
  and type errors.
- User documentation grammar and spelling fixes.

### AI use

The first release built with substantial AI assistance.
Alpha.6 was the last light-assist version.
Much of the work in this phase was groundwork to do AI-assisted development
safely: a pinned container with some network egress controls, commit-message
gates, agent guidance and permission limits, and a review workflow.
More of the changes and commits are AI-drafted with human-review.


## [v0.1.0-alpha.6] — 2026-03-18

The first version that's fairly polished for the user.
Adds the Python graphing utility and Sphinx documentation.
Multi-pass sampling, C++17 modernization, and strong types.
The last version created with more limited AI assist.

### Added

- **User documentation** in Sphinx (MyST, PyData theme) for future ReadTheDocs
- **Graphing utility** for host shows latency histogram and brightness vs time.
  Based on JSON from microcontroller. Installable as a Python package.
- **Board support**: Adafruit QT Py RP2040; Raspberry Pi Pico 2, not Pico 2W
- **Multi-pass sampling** with sub-intervals for reduced noise
- **Button selectable monitor Hz** for assumed refresh rate
- **Host load reporting** of load prior and CPU during
- **Strong types**: `Brightness`, `Pin`, chrono duration aliases with
  `_ms`/`_us` suffixes
- **Data transport as JSON** `post_end` message for host-side reporting
- **Data transport as JSON** version field; sub-interval and pass IDs in reports
- **Error handling**: adopted `tl::expected` instead of our hand rolled version
- **Platform abstraction**: `TltPrint` replaces direct `Serial.print`
- README, CONTRIBUTING, and issue templates
- AI use disclosure

### Changed

- **C++17 Modernization** : `constexpr`, `[[nodiscard]]`, nested namespaces,
  digit separators, type templates
- **Refresh delay** avoids drift within the interval
- JSON field names clarified
- Clearer class names: `KeySeq` not `Keys`, `RefreshDelay` not `DelayUntil`
- Outer library renamed `tlt_micro/` → `tlt_device/`
- Report code moved into `report/` subdirectory
- Board types `Key` sequences directly, not `Pattern`, reducing linkage
- `Pattern` simplified to struct; `PatternList` uses vector construction
- HID ack timestamp recorded sooner, within the callback

### Fixed

- CDC flush before next typing cycle

### AI use

Last no or light AI assistance version.
Everything through this tag was written
manually or with light GPT-5 mini in IDE support with GitHub Copilot
and web search via Gemini 3.
With the exception of this ChangeLog summary,
which Opus generated the details of.


## [v0.1.0-alpha.5] — 2026-02-22

Shifted to PlatformIO, dropping Arduino IDE support.
Hardware dependencies abstracted and injected to ease testing.
JSON data transport. Library reorganization.

### Added

- **PlatformIO build system** replacing and dropping the Arduino IDE.
- **Native unit test** environment using GoogleTest
- **CI**: Initial GitHub Actions workflow to build board's firmware
- **Board support**: Pimoroni Tiny 2040/2350,
  Seeed Studio XIAO 2040/2350,
  Raspberry Pi Pico 2W, with Pi debug probe variants
- **Data transport as JSON** over USB CDC serial, replacing YAML —
  message types: `pre_start`, `start`, `ab`, `end`
- **HID timing**: reports queue and ack timestamps per A→B transition
- **Refresh-rate sync**: first key queuing covers the monitor interval
- **Dependency injection**: injectable `Sensor`, `IKeyboard` interface,
  `BoardFake` for testing with fake clock
- **Platform abstraction layer** (`pal/`): `Board`, `RgbLed`,
  isolating Arduino/TinyUSB dependencies
- **Hardware metrics** reported as structured JSON over UART0
- **Debug builds** with Pi Debug Probe (CMSIS-DAP)
- License file and SPDX headers
- USB product name set to "Typing Latency Tester"

### Changed

- Firmware renamed from `typing_latency/` → `firmware/` → `tlt_firmware/`
- Libraries reorganized into `tlt_common/`, `tlt_micro/`, `tlt_native/`
- Keyboard merged into `Board`; sensor merged into `Board`
- Logging moved to ArduinoLog
- `Print&` used throughout for output destinations (CDC, UART)
- JSON data format field names changed to snake_case
- `Baseline` renamed from `Probe`
- Arduino namespace references removed; `SerialTinyUSB` used directly

### Fixed

- Static `keycode[]` for HID (was incorrectly local)
- `snprintf` format specifier mismatches
- TinyUSB flush before message sends
- Elapsed time offset calculation corrected to reduce drift


## [v0.1.0-alpha.4] — 2025-11-17

Migrate to TinyUSB for USB keyboard and serial. Last version before
PlatformIO adoption.

### Added

- TinyUSB-based USB HID keyboard and CDC serial
- Histogram of latencies output to user and serial
- `drag3` typing pattern
- `hash3` pattern for easier contrast detection
- Secondary button to cycle through patterns
- `PatternList` managing multiple patterns
- `own::expected` error type (no `<exception>` dependency)
- RGB status indicator and serial wait timer
- Multi-transition measurement (five A→B transitions)
- Over-sampling with median for noise reduction
- SparkFun Pro Micro RP2040 board config
- Pi Pico 2 configuration
- USB HID boot protocol option
- AUnit testing framework
- `Millisecond` and `Microsecond` strong types
- `KeyDelta` class for key sequence validation

### Changed

- Keyboard implementation switched from Arduino to TinyUSB
- Pins shifted to QT Py M0 microcontroller
- C++ files moved into `src/`
- Full clang-format pass (Google style base)
- Patterns defined by `Key` vectors instead of procedural code
- Board config moved to separate header
- Probing uses `SampleBurstArray` for reduced noise
- `Pattern` converted to struct; `PatternList` uses vector construction

### Fixed

- Cursor movement for delete corrected to zero
- Status messages sent to keyboard, not serial
- `snprintf` type mismatches
- `our::expected` placed in top namespace
- Light-to-dark A→B transition handling


## [v0.1.0-alpha.3] — 2025-09-22

Stable final-brightness detection

### Added

- Block and underline cursor typing patterns
- Stable brightness requirement before accepting final reading

### Changed

- `Probe` refactored to accept a `Pattern`
- `MinMax.Overlap` comparison operator cleaned up


## [v0.1.0-alpha.2] — 2025-09-18

Pattern abstraction

### Added

- Wider character pattern for wiping a line area

### Changed

- `Pattern` generalized to handle arbitrary A-to-B typing sequences
- Logging helpers refactored in main loop


## [v0.1.0-alpha.1] — 2025-09-15

First working version. Detects ambient light, types characters,
and measures brightness change timing.

### Added

- Light sensor detection and clock-based timing
- Character selection by greatest brightness change from cursor
- Basic string construction for typing patterns
