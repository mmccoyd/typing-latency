# Fake computer

A fake computer was created as a test harness to judge the accuracy
of the typing latency tester.
It's a microcontroller with at LED that has configurable latency
from USB keyboard input to LED brightness change.
Typing '#' or backspace toggles the LED on or off.
The fake forwards the tester's latency results to a real computer
for graphing and analysis.

```{pikchr} 01_overview/fake_overview.pikchr
---
align: center
alt: >-
  The tester, upper left, plugs into the fake computer's host port.
  The fake's LED sits above it, next to the light sensor.
  The fake's UART pins lead down to a real computer
  that logs the forwarded results.
---
```

```{toctree}
:maxdepth: 2

01_overview/index
03_build/index
05_internals/index
07_development/index
```
