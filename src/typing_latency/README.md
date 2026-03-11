
<example graph>


This optional graph and log utility runs on the computer and
gives a more detailed and readable view of the latency results
than the bare summary line typed by the tester microcontroller firmware.
The brightness vs. time graph provides an important check that the
summary results are sane and not thrown off by
sensor movement or noise during the trials.


Overall, it:

-   Creates a graph of the latency and of the brightness vs. time,
    saving that to disk.
-   Logs the data from the serial port to disk for any further analysis.
-   Adds host or user provided meta data.

In the directory it is run from, it:

-   Creates or replaces `latest.png` showing one test's latency histogram
    and a plot of brightness vs. time for each AB transition within the test.
    It can update that after every five AB transitions, if desired.
-   Copies that to `<date_time>.png` when the test ends.
-   Store the serial port data in `<date_time>.yaml`.

Running involves

-   A terminal to start the graph and log utility from,
    in the directory where you want the image and log files to go.
-   An image previewer or file browser to view the graphs with.
-   Running a test with the tester microcontroller to get test data from
    or reading prior test data from a log file.


## Details

For file name time stamps, we use seconds to disambiguate but omit
the time zone, as simple local time seems the most useful,
with accurate reconciliation across time zones an unlikely need.

The serial data is in delineated JSON with extra whitespace
as that seemed the best compromise of human and machine readable.

## Main Dependencies

-   Python: 3.14
-   altair: for graphing
-   numpy: for array storage and string parsing
-   pyarrow: to accumulate data in batches
-   pyserial: to read serial port data from the microcontroller
-   pyyaml: to parse that data
-   typer: for the command line interface

