
# Options

## Add context

To add notes to the graph to describe the editor or computer,
see [adding context](./context.md).


## Change test pattern

Sometimes the default test pattern isn't the best for the circumstances
or the cursor type.
The second tester button cycles through alternate test patterns,
typing the name of each new one as it's selected.

## Change assumed monitor refresh rate

The graphs look tidier if the tester knows the refresh rate
the screen is using,
as that helps in evenly spreading the samples out
across the refresh interval.
But that's only possible with fixed refresh rates.
The list that the `change Hz` button cycles through
can be edited in `lib/tlt_common/src/config.h`,
and the firmware rebuilt with it.

## Use simpler logging options

You can also log the serial port data with a
standard serial port monitor,
such as [tio](https://github.com/tio/tio)
or [Microsoft Serial Monitor](https://learn.microsoft.com/en-us/cpp/embedded/serial-monitor).
The raw serial data can still reasonably be checked by hand
as each `A` to `B` transition has
dedicated column aligned lines in the logfile for the brightness
and elapsed times.
The logged data can still be graphed later using the `tlt-graph file` command
though it won't have user and host context information.
