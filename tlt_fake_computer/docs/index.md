# Fake computer

This is a fake computer to create data for measuring the tester's accuracy.
It's a microcontroller with an LED that has configurable latency
from USB keyboard input to LED brightness change.

:::{warning}
These are stale documents.
They predate the tester's subsample and centered sampling window changes.
So the fake computer's descriptions of the Latency Tester timing are wrong.
A few `RP2040` references still linger as well.
:::

```{pikchr} 01_overview/fake_overview.pikchr
---
align: center
alt: >-
  The tester, upper left, plugs into the fake computer's host port,
  with the fake's LED above the fake and next to the tester's light sensor.
  A Pi Debug Probe below the fake carries the fake's forwarded CDC results
  and its SWD latency log to a real computer,
  which shows the two logs side by side.
---
```

```{toctree}
:maxdepth: 2

01_overview/index
03_build/index
05_use/index
09_reference/index
10_internals/index
13_development/index
```
