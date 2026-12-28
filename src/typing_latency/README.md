<!-- Images of tester use and graph result.
    Absolute URLs (raw.githubusercontent) used so they render on PyPI, not just GitHub.
    -->
<p align="center">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/v0.1.0-alpha.13/docs/source/_static/demo_simple/laptop_test3_pre.jpeg"
       width="48%"
       alt="Typing Latency Tester below a laptop screen, its light sensor over a line in the editor, plugged into the laptop over USB">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/v0.1.0-alpha.13/docs/source/_static/demo_simple/test_2.png"
       width="48%"
       alt="Graphical report from the most recent test run">
</p>

This optional graph and log utility runs on the computer and
gives a detailed and readable view of the latency results.
It expands on the bare summary line typed into the editor.
For each test, it provides
a live status during the test, a short summary after,
and a graph and log on disk.
The brightness vs. time graph provides an important check that the
summary results are sane and not thrown off by
sensor movement or noise during the trials.

It:

-   Adds host or user-provided metadata.
-   Provides a progress and error display to the user of:
    -   Header showing the serial port used plus the user provided
        app and note information.
    -   Live per test line with latest latency.
    -   Final per test line with minimum, median, and maximum latency.
    -   Error dialog reports.
-   Creates a graph of the latency and of the brightness vs. time,
    saving that to disk.
-   Logs the data from the serial port to disk for any further analysis.

In the directory you run it from, it:

-   Creates or replaces `latest.png` showing one test's latency histogram
    and a plot of brightness vs. time for each AB transition within the test.
    It can update that after every five AB transitions, if desired.
-   Copies that to `YYYY-MM-DDTHH-MM-SS.png` when the test ends.
-   Writes the serial port data to `latest.json` and copies it
    to `YYYY-MM-DDTHH-MM-SS.json` when the test ends.

Running involves:

-   A terminal to start the graph and log utility from,
    in the directory where you want the image and log files to go.
-   An image previewer or file browser to view the graphs with.
-   Running a test with the tester microcontroller to get the test data,
    or reading prior test data from a logfile.

## Details

Filename timestamps include seconds to disambiguate them
but omit the time zone, such as `2026-12-08T07-39-58.json`.
That's the log's ISO 8601 `time` with a `-` for each `:`,
which a filename can't use on Windows.
Local time is usually more useful,
and cross-time-zone reconciliation is rarely needed.

The serial data is concatenated JSON
with extra whitespace inside each record,
chosen as a compromise between machine and human readability.

## Main dependencies

See `pyproject.toml` for the versions.

-   [Python](https://python.org)
    -   [What's New](https://docs.python.org/3/whatsnew/)
-   [`altair`](https://altair-viz.github.io/)
    -   For graphing
    -   [Release Notes](https://github.com/vega/altair/releases)
-   [`numpy`](https://numpy.org)
    -   For array storage and string parsing
    -   [News](https://numpy.org/news)
-   [`pyarrow`](https://arrow.apache.org/docs/python/)
    -   To accumulate data in batches
    -   [News](https://arrow.apache.org/blog/),
        [Release](https://arrow.apache.org/release/)
-   [`pyserial`](https://pyserial.readthedocs.io/en/latest/)
    -   To read serial port data from the microcontroller
    -   [Release Notes](https://pyserial.readthedocs.io/en/latest/changelog.html)
-   [`ijson`](https://github.com/ICRAR/ijson)
    -   To parse that data
    -   [Change Log](https://github.com/ICRAR/ijson/blob/master/CHANGELOG.md)
-   [`typer`](https://typer.tiangolo.com/)
    -   For the command-line interface
    -   [Releases](https://github.com/fastapi/typer/releases)
