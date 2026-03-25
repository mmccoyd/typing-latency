.. Typing latency tester documentation master file

Typing Latency Tester
=====================

The Typing Latency Tester
measures the time between
a keyboard queuing a USB key
and that key changing the physical brightness in your editor.
If that time is very long or has a lot of variation,
that loose connection between pressing a key and it appearing on screen
may pull your focus from what you were typing about.
So quantifying the latency is useful.



.. grid:: 1 2 2 2
   :gutter: 0

   .. grid-item-card::
      :shadow: none
      :text-align: center

      .. image:: /_static/demo_simple/hardware_use.png
         :alt: Typing Latency Tester sitting below a laptop screen
              with its light sensor over a line in a text
              editor on screen and the tester plugged into the
              laptop over USB. The editor shows summary result
              lines from prior test runs.

      Typed report and test

   .. grid-item-card::
      :shadow: none
      :text-align: center

      .. image:: /_static/demo_simple/latest.png
         :alt: Graphical report from the most recent test run
                in the image on the left.

      Graphical report


The tester
measures
a computer's input-to-photon system latency
between
a microcontroller, acting as a keyboard,
starting to queue a key press for USB
and
the physical brightness changing on screen
in an editor or text area,
as measured by a light sensor.
For each test,
it types a summary report in the editor or text field
and
creates a detailed log and graph
showing the latencies and brightness vs time after queuing.

This documentation touches on
why you might care about typing latency,
describes how the tester measures latency,
and shows how to build and use it.
It also covers
customization
and some background information.



.. toctree::
   :maxdepth: 2

   01_intro/index
   02_build/index
   04_use/index
   06_examples/index
   10_customize/index
   20_background/index


