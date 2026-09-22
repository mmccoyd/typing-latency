# CDC forwarding from tester to real computer

The fake's second job is to
forward any USB CDC data from the tester
to the real computer, over UART and the Pi Debug Probe.

This data is the tester's results from
measuring the latency of the fake's LED brightness changes,
which need to reach the computer for analysis.
On the computer this forwarded data is retrieved by either
a serial port logger or the Typing Latency Tester graph utility.

The CDC data is forwarded before acknowledging it to
ensure that the fake can be idle when it next needs to process
incoming HID data.
It also ensures that the fake doesn't get a backlog of data.

As with the HID data, the fake can pause polling for more HID or CDC
data while it's processing existing data.

The fake doesn't drop any CDC data that the tester tries to send.

At the default UART 115200 baud, `ab` documents take ~140 ms.
