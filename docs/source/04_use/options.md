# Options

## Change test pattern

Sometimes the default test pattern isn't the best for the circumstances
or the cursor type.
The **Pattern** button cycles through alternate test patterns,
typing the name of each new one as it's selected,
appended to the current line.
The tester doesn't type the return or tab keys as a safety measure to prevent
it from submitting a form or a command.

The list that the **Pattern** button cycles through
can be edited in `tlt_firmware/lib/tlt_common/src/config.h`,
and the firmware rebuilt with it.
Additional patterns can be defined as well.

## Change monitor refresh rate

The graphs look tidier if the tester knows the refresh rate
the screen is using,
as that helps in evenly spreading the samples out
across the refresh period.
But that's only possible with fixed refresh rates.

The list that the **Hz** button cycles through
can be edited in `tlt_firmware/lib/tlt_common/src/config.h`,
and the firmware rebuilt with it.

## Use simpler logger

You can also log the serial port data with a
standard serial port monitor,
such as [tio](https://github.com/tio/tio)
or [Microsoft Serial Monitor](https://learn.microsoft.com/en-us/cpp/embedded/serial-monitor),
instead of with the graph utility.
The raw serial data can still be checked by hand
as each `A` to `B` transition has
dedicated column-aligned lines in the logfile for the brightness
and elapsed times.
The logged data can still be graphed later using the `tlt-graph file` command,
though it won't have user and host context information.

An example of using a simple logger and later graphing the result is:

```sh
cd raw_latency_captures   # where you want the log to go
tio --list
tio --log /dev/ttyFOO     # the device labeled as TinyUSB Serial

# Run one latency test
# ...
# <ctrl-t> q  to exit tio

view           tio_ttyFOO_DATETIME.log
tlt-graph file tio_ttyFOO_DATETIME.log   # to graph from the log

imv-wayland    tio_ttyFOO_DATETIME.log.png
imv-wayland    latest.png
```
