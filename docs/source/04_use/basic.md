---
myst:
  html_meta:
    "description": "To measure typing latency: connect the tester like any keyboard, place the light sensor over the cursor in your editor, press Test, and read the typed report."
---

# Measuring typing latency

With the [latency tester](../index.rst)
acting as a keyboard
and its light sensor detecting the change from the typing,
you can measure the typing latency
with just the tester hardware.
For a more detailed latency histogram
and a graph of the brightness changes the light sensor sees,
install and run the Python graph utility to
read the data from the latency tester.

````{warning}
If you measure your terminal's latency with the tester,
redirect the tester's typing to some benign file,
so your shell doesn't interpret it as commands,
such as with an echo command appended to a log.
Or cancel the command after getting the latency
measurements, instead of pressing Enter.

```sh
echo '
quote>  ... typing latency test
quote> ' >> typing_latency_log
```
````

## If graphing: Install graph utility

A simple way to install the graph utility
is with [`uv`](https://docs.astral.sh/uv/),
the popular Python package and project manager,
which also fetches a matching
Python interpreter if you don't have that.

To use `uv`, ensure you have it installed. If you don't, follow its
[install page](https://docs.astral.sh/uv/getting-started/installation/).
The one-line shell installer is the quickest, and the same page
covers `pip` and `homebrew` alternatives.

Then install the typing-latency graph utility from
[PyPI](https://pypi.org/project/typing-latency/):

```sh
uv tool install typing-latency
```

For more install details, see [INSTALL_GRAPH_UTILITY.md](
https://github.com/mmccoyd/typing-latency/blob/main/INSTALL_GRAPH_UTILITY.md)
in the repository.

Confirm that `tlt-graph` is now on your PATH by running its help:

```sh
tlt-graph --help
```

```{note}
If your shell can't find `tlt-graph`, the `uv` tools `bin` directory
isn't on PATH yet. Use `uv tool dir --bin` to see where it is. Running
`uv tool install` prints a one-time hint with the line to
add to your shell's startup file.
```

To upgrade an existing graph utility install,
use `uv tool upgrade typing-latency`.

The rest of this page writes commands as `tlt-graph ...`, to use
the utility as an installed `uv` tool.
If you'd rather not install the graph utility, yet still use it,
substitute\
`uvx --from typing-latency tlt-graph ...`
everywhere you see `tlt-graph ...`.

## Set up test

### Plug the tester in like any USB keyboard

Plug the latency tester into a USB port just like any keyboard.
It will register as a human interface device (HID) keyboard.
This means that the keystrokes the tester sends over HID
appear where your active cursor is.
The tester won't type anything unless you press a button.

### If graphing: Pick a folder and listen to the serial port

The graph utility stores its output in the folder it's run from.

Create and `cd` into the folder you want:

```sh
mkdir my_latency_results
cd my_latency_results
```

Next you need to connect to the USB serial port data from the tester.
The graph utility uses that to graph and log the test data.

```sh
tlt-graph list
```

The tester should be in the list, though the output differs by platform.

```text
...
COMX                  USB Serial Device (COMX)
/dev/cu.usbmodemXXX   Typing Latency Tester
/dev/ttyACMX          Typing Latency Tester
...
```

Windows names standard USB serial devices itself,
so the tester shows up under a generic name rather than its own.
If more than one serial port is listed,
unplug the tester and run the command again
to see which entry disappears.

From within your results folder,
start the `tlt-graph serial` command on that serial port.

```sh
tlt-graph serial <your port from above>   # e.g.: tlt-graph serial /dev/ttyACM7
```

### Put your cursor focus in your editor window

The next few steps cause the tester to type confirmation messages
if the default settings are changed.
You want that typing to happen in the editor you intend to run the test in,
not in a different window.

### Select the monitor Hz rate

The tester needs to know the monitor refresh Hz rate, defaulting to 60 Hz.
It uses the rate to space out the AB repetitions within a test,
so the initial queuing times are spread evenly across the
monitor refresh interval.
Press the **Hz** button to cycle through the configured common
values until you see the one for your monitor.
A message is typed identifying each new Hz as it's selected,
appending to the current line.
Less common Hz values can be [added](options.md).

### Set the AB pattern to type

By default, the tester types and deletes `#`,
as that's a one-character pattern similar to normal typing.
But other [patterns](patterns.md)
have advantages as well.
Press the **Pattern** button to cycle to the one you would
like to use.
A message is typed identifying each new pattern as it's selected,
appending to the current line.
You can [modify](options.md) or add to the pattern list.

In this example,
we use the `backspace1` pattern, which places a `#` in the editor
and then measures the latency for typing Backspace to remove it.
It goes through editor line contents of:

-   `Pre`: `...▏` — before the test,
-   `A  `: `...#▏` — after the tester adds `#` to set up the AB transition
    (by typing `#`),
-   `B  `: `...▏` — after the tester types Backspace to remove the `#`.
    The latency from `A` to `B` is measured.

### Use a HUGE font (at first)

Positioning the sensor where the typing will change the light
can initially be challenging.
That's simplified by making your editor's font huge.
With familiarization, you likely don't need to do that,
but it makes the first few uses much easier.

### Position your cursor

Put your cursor in your editor where you want the tester to type.
A good place is at the bottom of the screen,
where it can be easily held steady.
Ideally with a blank line above it to reduce other brightness influences.
But with a small bit of text at the start of its line,
to prevent it from deleting spaces as tabs and jumping to the prior line.
Testing is more difficult with
a blinking cursor, a bright sunlit room, or a variable-width
font.
For how to change your cursor if needed, see [Cursor blinking off](cursor.md).

```{literalinclude} /_static/demo_simple/editor_0_pre.txt
:class: editor-block
:language: text
```

Keep focus on that editor window.
Clicking in some other window while the test is running
sends all the tester's typing into that other window.
Once started, the default test only takes about 20 seconds.

### Put the light sensor over the cursor's position

The tester assumes the brightness sensor is measuring
at the spot on the line where the cursor was when the tester started
its test.
For a block cursor, positioning is easy:
cover the cursor with the sensor.
For the other cursors: cover where typing would next change the brightness the most.
That might be biased toward one edge of the cursor area.

```text
       ▁   underscore cursor
text...▏   bar cursor   <- Sensor goes on this line,
       █   block cursor
       ^               aligned left to right with the caret.
```

You want the light sensor to be over the part of the line
that changes the most in the `A` to `B` transition.

```{image} /_static/demo_simple/laptop_test1_pre.jpeg
---
width: 500px
align: center
class: dark-light
alt: >-
  The tester is plugged into USB with the light sensor covering the text
  cursor in the text editor.
---
```


In our example, we use the `backspace1` pattern.
The editor line has initial text `...` followed by the cursor `▏`.
Below, we represent the sensor by a circle.
The `backspace1` pattern first adds a `#` to the line,
pushing the cursor over, creating screen state `A`.
Then it measures the latency of typing Backspace to remove the `#`,
creating screen state `B`.
Put the sensor over where the hash and cursor will be.
That gives the best contrast when the hash is removed and the cursor
moves back to the left.


```{pikchr}
---
class: pikchr-three-line
align: left
alt: >-
  Three lines of Pre, A, and B text lines with a common sensor circle
  along them. The sensor circle is just the size to cover the A to B
  difference. The lines are: "Pre ...▏", "A   ...#▏", and "B   ...▏".
---

T1a: text "Pre ...▏" ljust mono
circle radius 0.05 at T1a.c + (0.52, 0.00) thin   # sensor outer body
T1b: text ""  mono at last text.e + (0.22, 0)

T2a: text "A   ...#▏" ljust mono at T1a + (0, -0.15)
circle radius 0.05 at T2a.c + (0.52, 0.00) thin   # sensor outer body
T2b: text ""  mono at last text.e + (0.22, 0)

T3a: text "B   ...▏" ljust mono at T2a + (0, -0.15)
circle radius 0.05 at T3a.c + (0.52, 0.00) thin   # sensor outer body
T3b: text ""  mono at last text.e + (0.22, 0)

```


````{note}
If the positioning isn't working well, increase the font size,
at least when initially figuring out the tester.

Alternatively, use a multi-key pattern, such as `hash3`.
`hash3` measures typing `###` to the line,
so its `A` to `B` transition changes a wide area around the cursor's start position.
Its disadvantage is that it usually types more keys before
changing what's under the sensor,
artificially measuring the latency as higher.
Its graph is also much busier
with the multiple `#` presses and releases percolating through the system.

```{pikchr}
---
class: pikchr-three-line
align: left
alt: >-
  Three lines of Pre, A, and B text lines with a common sensor circle
  along them. The A and B lines are very different around the sensor. The
  lines are: "Pre ...▏", "A   .▏", and "B   . ###▏".
---

T1a: text "Pre ...▏" ljust mono
circle radius 0.05 at T1a.c + (0.52, 0.00) thin   # sensor outer body
T1b: text ""  mono at last text.e + (0.22, 0)

T2a: text "A   .▏" ljust mono at T1a + (0, -0.15)
circle radius 0.05 at T2a.c + (0.52, 0.00) thin   # sensor outer body
T2b: text ""  mono at last text.e + (0.22, 0)

T3a: text "B   . ###▏" ljust mono at T2a + (0, -0.15)
circle radius 0.05 at T3a.c + (0.52, 0.00) thin   # sensor outer body
T3b: text ""  mono at last text.e + (0.22, 0)
```

````

Some screens change brightness when pressed on,
so steady your hand on the frame around the screen
or just lightly on the screen.

## Run test, holding the sensor still

Press the **Test** button on the tester.
The tester repeatedly types the few keystrokes it needs
to make and then undo its AB change
around the starting cursor position on the line.
Typically, the patterns contain only `#`, Space, and Backspace.
It first leaves a long delay between the pattern's `A` and `B` parts
to judge what brightness it should expect from each.
Then it alternates between the `A` and `B` parts more rapidly.
If the sensor moves very far between the pre-measurement and later
testing stages, the results can be inaccurate,
seeing the `B` pattern brightness instantly, early, very late, or never.
For details on the brightness collection,
see <project:../01_intro/how_we_measure.md>.

```{literalinclude} /_static/demo_simple/editor_3_during.txt
:class: editor-block
:language: text
```

If the microcontroller can't distinguish between the initial brightness
of parts `A` and `B`, it types a diagnostic and cancels the test.

```{literalinclude} /_static/demo_simple/editor_4_not_enough.txt
:class: editor-block
:language: text
```

Here the `A` range is brighter `[30 40]`,
but separated by only ten from the `B` range `[10 20]`.
For possible causes and solutions, see the [issues](#issue-ab-separation) page.

To stop the test early, press reset on the microcontroller or unplug it
from the computer.

## Results

### Quick typed results

When finished, the tester types a summary of its results on that editor line.
It shows the minimum, median, and maximum latencies,
and a latency histogram with 10-millisecond-wide bins,
using `9` for many in a bin, `1` for few, and `_` for almost none.

```{literalinclude} /_static/demo_simple/editor_t1_post.txt
:class: editor-block
:language: text
```

### If graphing: Detailed graph results

It's usually better to
look at the result graph `latest.png`
than to rely on just the typed summary report.
It's more detailed
and can show if the results
were thrown off by sensor movement or a bright environment.
If the typed report shows
unexpectedly low or high latencies,
use the graph to check the source readings.

The graph is in the folder you started the utility from;
use your system's image viewer or file manager to view it.

```{include} /01_intro/_graph_structure.md
```


```{figure} /_static/demo_simple/test_1.png
---
width: 500px
align: center
name: fig-basic-quiet
class: dark-light
alt: >-
  The histogram is a cluster, with one outlier at 43.
  The latencies are labeled 22, 31, and 43 milliseconds for
  the minimum, median, and maximum.
  The brightness traces start their
  fall between about 18 and 40 milliseconds.
  The bottom panel spreads the presses across a 17 millisecond interval.
---

A quiet machine with a 60 Hz screen:
latencies run from 22 to 43 ms,
the core of which is a 17 ms range (22–39 ms)
matching the 60 Hz refresh period.
The traces fall as one evenly spaced band,
apart from one late outlier.
```

The raw data is stored in [`latest.json`](/_static/demo_simple/test_1.json)
using
[concatenated JSON](https://en.wikipedia.org/wiki/JSON_streaming#Concatenated_JSON).
Copies are stored with date time filenames such as
`2026-12-08T07-39-56.{json,png}`.

If your machine is doing things while you type,
you're likely to get results closer to {numref}`Fig. %s <fig-basic-busy>`.
Here, more of the typing appearing on-screen is
delayed by extra computer processing
until a later monitor refresh interval.
In this example, the latency was caused by
waving the mouse around in the editor window
during the last few AB transitions.

This graph also omits the bottom queue and acknowledgment graph
and uses a less tall brightness graph,
done by adding `--short`
to the `tlt-graph serial` or `tlt-graph file` commands.
The queue and acknowledgment graph is mostly useful for
understanding device or USB timing issues.
When running `tlt-graph` from source,
a short graph can be set as the default in `src/typing_latency/config.py`.

```{literalinclude} /_static/demo_simple/editor_t2_post.txt
:class: editor-block
:language: text
```

```{figure} /_static/demo_simple/test_2_short.png
---
width: 500px
align: center
name: fig-basic-busy
class: dark-light
alt: >-
  The histogram runs from 24 to 51 milliseconds, labeled 24, 33, and 51
  for the minimum, median, and maximum, with a gap before three bars past
  44. Most brightness traces fall between about 25 and 40 milliseconds,
  with a few falling late, near 45 to 51.
---

The same setup as {numref}`Fig. %s <fig-basic-quiet>`,
but with the mouse moved during the last few transitions:
the median stays near 33 ms,
while the slowest transitions stretch to 51 ms.
```

