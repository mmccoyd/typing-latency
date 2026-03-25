# Related work

## USB queue to photon

The closest work is Tristan Hume's
[keyboard-to-photon latency tester](https://thume.ca/2020/05/20/making-a-latency-tester/).
They also measure from
USB events at the microcontroller
to the photon brightness changing on screen in an editor,
though without ready options to switch the test pattern used
or for graphing and logging.
Their typed output format of minimum, median, maximum, and histogram
is used by the tester.


## System event to graphics

Pavel Fatin's ["Typing with pleasure"
    ](https://pavelfatin.com/typing-with-pleasure/)
overviews the neuroscience and components of typing latency,
and measures latency within several graphical editors,
using their [Typometer](https://pavelfatin.com/typometer/)
to send key events from the operating system and
observe the results with screen capture.


## Physical keypress to photon

Several projects modify a keyboard to capture the moment
of physical key press until either the USB is received by the host
or a change is seen in a custom application on screen.
The current tester differs from these by not needing to modify
the keyboard, but also in not capturing that first part of the
latency chain between key press and starting to queue the USB event
for retrieval by the computer.
