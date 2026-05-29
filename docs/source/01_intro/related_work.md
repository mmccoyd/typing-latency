# Latency and related work

<!-- spellchecker:ignore Pavel, Wimmer, Schmid, Bockes, Spadin, Typometer -->
<!-- spellchecker:ignore Dietz -->

<!-- vale Google.WordList["application"] = NO -->

Related work on typing latency
  might best be organized by what part of the chain it
  focuses on.
The latency chain begins with
    finger or key cap motion downward and
    related activity within the keyboard.
It then continues through the USB connection,
    operating system,
    application,
    graphics,
    display,
    and finally physical panel brightness change.
While much work focuses on mouse-to-display latency,
with a gaming focus,
less has addressed keyboard input.

Pavel Fatin's 2015
"[Typing with pleasure](https://pavelfatin.com/typing-with-pleasure/)"
provides an overview of what happens in the computer during typing and
how latency affects human skill performance.

The typing latency tester measures
from outside the full computer and display system
and uses a common technique of microcontroller-generated
input and light sensor photon detection.
We provide only a few latency results
as an illustration of the tester's use.
The tool itself is our primary contribution.

## Latency sub-phases

### Within-keyboard latency

Our work omits the within-keyboard contributors to latency.
The within-keyboard latency consists of:
    physical key movement,
    switch mechanical contact debounce,
    key matrix scanning or direct key interrupt,
    microcontroller processing,
    and USB connection to the computer.

Physical key movement latency is usually measured with a high-speed
camera, such as in
Dan Luu's 2017
"[Keyboard latency](https://danluu.com/keyboard-latency/)"
measurements.
Luu measured from the physical start of the key travel
to the keypress appearing in a USB analyzer,
and reports key travel delay as a major source of latency,
with key travel distance a key determinant of that delay.
The keyboard with the shortest travel length had a
physical delay less than 4 milliseconds,
others easily 10 milliseconds, with longer delays also present.
They note that "preloading" the key travel is unlikely to be used
by any but the fastest gamers, and even there may be impractical.
They report a fairly even progression of total keyboard
latencies from 15 to 60 milliseconds, across the keyboards they test.

Since those 2017 measurements,
the electronic parts of latency have benefited from
algorithm and speed improvements, including
broader use of debounce algorithms that don't add latency,
faster key matrix scanning,
and faster 1 millisecond (1000 Hz) USB polling.

Two more recent works see some of those changes
and scope their measures from the key switch electrical closing
until the USB data for that reaches the computer.
To do that, they add an optical switch across the contacts of a
key switch on the keyboard
and use a Raspberry Pi to trigger that switch to close.
They measure how long it takes for that triggered keypress to reach
the Raspberry Pi,
using the
[LagBox](https://hci.ur.de/publications/bockes_2018_lagbox)
measurement circuit.
These measurements start after the physical key travel would
normally occur.

The first study,
"[On the Latency of USB-Connected Input Devices](
https://dl.acm.org/doi/10.1145/3290605.3300650)"
by Wimmer, Schmid, and Bockes, 2019,
reports latency distributions of eleven commercial keyboards,
nine of them with a default USB polling interval of 10 milliseconds,
one with a 1 ms polling interval, and one with a 24 milliseconds polling interval.
Overall, the average electrical contact to USB arrival
latencies ranged from 4 milliseconds to 49 milliseconds.
The keyboard with a 1 millisecond default polling interval
had a 10 milliseconds latency,
Forcing 1 millisecond polling on the other keyboards
tightened the latency distributions and, in some cases, also shifted them
lower, one of them down to the 4 milliseconds latency.
They highlight the importance of reporting latency distributions,
as summary statistics can often hide important details.
They show how latency is the sum of several delays,
which might occur in sync or out of sync with each other.

A later work,
Joel Spadin's 2023
"[keyboard-latency-tester](https://github.com/joelspadin/keyboard-latency-tester)"
reflects wider use of faster USB polling and eager debounce.
It again uses LagBox for measurement.
They report USB boards as low as 1 millisecond with 1 millisecond USB polling,
and Bluetooth LE boards as low as 8 milliseconds.
But they also report a board with 1 millisecond USB polling that has
23 ms latency, and a Bluetooth board with 50 milliseconds latency.
Their work, as the above, doesn't include the physical key travel.
The keyboards they examine include a mix of commercial keyboards
as well as hobbyist boards based on common open source firmware.

Together, these results and trends suggest that if you care about latency,
electrical-contact to USB-arrival latency
in the 1 to 2 milliseconds range
is readily available.
Unless total system latency is similarly low,
pushing the keyboard latency below this range is of marginal benefit.
Although boards with much longer latencies are still sold,
partly because low latency takes a faster than minimal microcontroller.
The wide availability of fast keyboards, at moderate cost,
influenced our choice to focus on the rest of the latency chain.
The above studies don't examine further within-keyboard
latency reductions available in 2026, such as
0.125 ms USB polling intervals,
key interrupts instead of matrix polling,
and optical or magnetic switches.

### Application latency

To measure application latency,
Pavel Fatin's
["Typing with pleasure"](https://pavelfatin.com/typing-with-pleasure/) (2015),
presents a Java program
[Typometer](https://pavelfatin.com/typometer/)
to send key events from the operating system to the editor
and measure the results using screen capture.
When typing a single character into a highlighted XML file
they find that average latencies varied widely across editors,
from 2 ms to 70 ms.
They make the point that the app can be the main source
of variation in latency, as there can be wide variation in what
we expect the app to do with the input
and how that's organized within the app.

## Input to photon

How fast various graphics cards and displays are is a heavy
focus of the gaming community, and can be intricate.
We just point to some entry points.
Most of the efforts measure click-to-photon latency
with a game or a simple screen color changing application
given the gaming focus.

A very broad overview of displays is that
a 60 Hz display updates every 16.7 ms, so it adds on average
8.3 ms before adding the physical panel change time.
A 100 Hz display, now common for office use,
updates every 10 ms, so its update interval adds 5 ms on average.
A gaming 240 Hz display update interval adds 2.1 ms on average.

In terms of the total typing system latency:
a low-latency keyboard isn't that expensive or complex,
a low-latency display becomes increasingly expensive and complex.

Two tools to be aware of are the
NVIDIA Latency and Display Analysis Tool
([LDAT](
https://developer.nvidia.com/nvidia-latency-display-analysis-tool
))
and an open source similar
[Open-Source-LDAT](
https://github.com/S4N-T0S/Open-Source-LDAT
).
Both put a light sensor over the display,
trigger a mouse click, and use a microcontroller to detect
when the sensor sees an in-game light change.

For understanding display latency,
Adam Simmons'
"[Factors Affecting PC Monitor Responsiveness](
https://pcmonitors.info/articles/factors-affecting-pc-monitor-responsiveness/)"
(2025) was helpful for us and is a good read.

Several GitHub projects use a custom app on the computer
that changes from displaying a black to a white square
on screen with a keypress or mouse click.
But these don't help as much with latency in our editor of choice.

For a focus of typing in an editor,
the closest work to ours is Tristan Hume's
"[keyboard-to-photon latency tester](https://thume.ca/2020/05/20/making-a-latency-tester/)."
They measure the same boundary points as we do:
from the USB keyboard events out at the microcontroller
to the photon brightness changing on screen in an editor.
Their typed output histogram is the format we copied for our work.
Our work adds options to change the typed test pattern,
evenly spans the assumed switchable monitor refresh interval,
and creates summary graphs.

## Human factors

How much does latency matter?

<!-- vale Google.WordList["tablet"] = NO -->

One result that reductions down to 1 millisecond matter
comes from
[Albert Ng and Paul Dietz at Microsoft Research](
https://www.youtube.com/watch?v=vOvQCPLkPt4).
Their 2012 experimental
looked at what the experience of using a finger based
tablet is like as the delay
between the finger motion and the screen painting response
is decreased.
They found that a 100 ms delay was very clear and
a 50 ms delay was still quite a bit of lag, even with
slow finger motions.
At 10 ms, the delay is dramatically better,
yet still doesn't really stay on the finger.
At 1 ms, "it's almost
like finger painting, that it feels like
the ink is coming from the tip of your
finger, and it's perceptually very, very
different."

Pavel Fatin's ["Typing with pleasure"
    ](https://pavelfatin.com/typing-with-pleasure/)
walks through how latency interacts with human perception
and skill use and points to further resources.

