.. Typing latency tester documentation master file

Typing Latency Tester
=====================

Typing on a computer is a large part of many people's day.
But sometimes the characters we type take longer to show on screen
than feels responsive or than we expect.
That can cause us to consciously type harder or lighter,
injecting details about typing into what we were really trying to do.
This tester measures most of the latency between you pressing a key 
and the change appearing on screen.
The tester itself has no system dependencies
as it's an input-to-photon tester the computer sees as just any keyboard.
It doesn't resolve the latency, but accurately measures and reports it,
which is usually a great first step to understanding and improving things.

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


.. toctree::
   :maxdepth: 2

   01_intro/index
   02_build/index
   04_use/index
   06_examples/index
   10_customize/index
   20_background/index


