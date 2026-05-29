# Basic use

You can use the tester by itself or with the graph and log utility.

## Safety

If you use the tester to measure your terminal's latency,
be sure to redirect its typing to some benign file,
so your shell doesn't try to interpret it as commands.
For example, with an echo command appended to a log or abandoned.

```sh
echo '
quote>  ... typing latency test
quote> ' >> typing_latency_log
```

## If graphing: Set up graph utility

### Install graph dependencies

For graphing the latencies,
you need to install a few Python libraries that the graph utility uses.

The simplest method is with the popular
Python package and project manager
[`uv`](https://docs.astral.sh/uv/).
If you don't have that, use the command on the
[`uv` home page](https://docs.astral.sh/uv/)
to download and run an install script for it.
Or see their
[install page](https://docs.astral.sh/uv/getting-started/installation/)
for more install methods including with `pip` or `homebrew`.

```sh
Use one of the uv install methods
```

Then install the needed Python dependencies by
running `uv` from within the project folder
and giving it the name of the graph app, `graph`.

```sh
cd typing-latency
uv run graph
```

If that finishes without problems, and you see the main
graph app help
screen, then you should be ready.

## Set up test

### Plug the tester in like any keyboard

<!-- vale Google.Will = NO -->

Plug the latency tester into a USB port just like any keyboard.
It will register as a human interface device (HID) keyboard.
This means that the keystrokes the tester sends over HID
appear where your active cursor is.
The tester won't type anything unless you press a button.

<!-- vale Google.Will = YES -->

### If graphing: Pick a folder and listen to the serial port

The graph utility creates files in the folder it's run from.
A convenient spot is the `local_results` folder within
the typing latency project, though you may want a spot outside
the repo tree for longer-term use.
`cd` into that folder, as:

```sh
cd typing_latency_tester/local_results
```

Next you need to connect to the USB serial port data from the tester.
The graph utility uses that to graph and log the test data.

From within the results folder,
point `uv` at the project folder `..` and call the `graph list` command.

```sh
uv run --project .. graph list
```

The tester should be in the list, though the output differs by platform.

```text
...
/dev/ttyXXX          Typing Latency Tester
...
```

Start the `graph serial` command on that serial port.

```sh
uv run --project .. graph serial /dev/ttyXXX
```
### Set the assumed monitor Hz rate

The tester assumes a monitor refresh Hz rate, defaulting to 60 Hz.
It uses the rate to space out the AB repetitions within a test,
so the initial queuing times are spread evenly across the
monitor refresh interval.
Press the `Change Hz` button to cycle through the configured common
values until you see the one for your monitor.
A message is typed identifying each new option as it's selected.
Less common Hz values can be [added](options.md).

### Set the AB pattern to type

By default, the tester types and deletes `###`,
as that's more difficult for the sensor to miss.
But other [patterns](patterns.md)
have advantages as well.
Press the `Change pattern` button to cycle to the one you would
like to use.
A message is typed identifying each new option as it's selected.

In this example,
we use the `delete1` pattern, which places a `#` in the editor
and then measures the latency for backspace to remove it.

### Position your cursor

Put your cursor in your editor where you want the tester to type.
A good place is at the bottom of the screen,
where it can be easily held steady,
with some empty space on the line before it,
but with a small bit of text at the start of the line.
Testing is more difficult with
a blinking cursor, a bright sunlit room, or a variable-width
font.

```{literalinclude} /_static/demo_simple/editor_0_pre.txt
:class: editor-block
:language: text
:start-at: In
```

Keep focus on that editor window.
Clicking in some other window while the test is running
sends all the tester's typing into that other window.
Once started, the default test only takes about twenty seconds.


### Put the light sensor over the cursor's position

The tester assumes the brightness sensor is measuring
on the line right where the text cursor was when the tester starts
its test.
For a block cursor, positioning is easy,
cover the cursor with the sensor.
For the other cursors, cover where typing would next place a character.
Though you can also bias toward the cursor-area edge that will cause
the clearest brightness change.

```text
       ▁   underscore cursor
text...▏   bar cursor   <- Sensor goes on this line,
       █   block cursor
       ^               aligned left to right with the caret.
```

```{image} /_static/demo_simple/hardware_use.png
:width: 500px
:align: center
:class: dark-light
:alt: The tester is plugged into USB with the light sensor covering the text cursor on in the text editor.
```

## Run test, holding the sensor still

Press the main button on the tester.
The tester repeatedly types and deletes the few keystrokes
of its test pattern around that cursor position on that line.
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
:start-at: In
```

If the microcontroller can't distinguish between the initial brightness
of parts `A` and `B`, it prints that and stops the test.
Typically, the patterns contain only '#', space, backspace,
and motion of the cursor itself.

To stop the test early, press reset on the microcontroller or unplug it
from the computer.

## Results

### Quick typed results

When finished, the tester types a summary of its results, on that editor line.
It shows the minimum, median, and maximum latencies,
and a latency histogram with ten millisecond wide bins,
using 9 for many in a bin, 1 few, and _ almost none.

```{literalinclude} /_static/demo_simple/editor_5_post.txt
:class: editor-block
:language: text
:start-at: In
```

### If graphing: Detailed graph results

Look at the graph in `latency_results/latest.png`,
for a detailed report and to check that the results
weren't thrown off by sensor movement or to bright an
environment.
Use your system's image viewer or file manager to view the graph.

```{image} /_static/demo_simple/latest.png
:width: 500px
:align: center
:class: dark-light
:alt: Two graphs: The top, titled "Typing latency", plots the millisecond latency of each A to B transition. The bottom, titled "Brightness vs time after typing", plots each of those transitions by millisecond. Machine and test details are shown below the bottom graph. The latencies shown match the quick typed results above.
```

The raw data is stored in [`latest.json`](/_static/demo_simple/latest.json)
using
[concatenated JSON](https://en.wikipedia.org/wiki/JSON_streaming#Concatenated_JSON).
Copies are stored in `DATA_TIME.[json|png]`.

