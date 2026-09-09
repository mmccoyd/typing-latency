.. Typing latency tester documentation master file

.. vale warns on this heading, but we're leaving it for now as its RST.

Typing Latency Tester
=====================


.. vale Google.We = NO

Typing is a large part of many people's day.
But sometimes the keys we type
are slower getting to the screen
than feels responsive or than we expect.
That can cause us to consciously type harder or lighter,
injecting details about typing into what we were really trying to do.
This tester measures most of the latency between you pressing a key 
and the change appearing on-screen.
The tester itself has no system dependencies,
as it's an input-to-photon tester that the computer treats as just another keyboard.
It's easy to build from $23–$46 of parts with a $7 wire stripper.
It doesn't resolve the latency, but accurately measures and reports it,
which is a great first step to understanding and improving things.

.. vale Google.We = YES

.. grid:: 1 2 2 2
   :gutter: 0

   .. grid-item-card::
      :shadow: none
      :text-align: left

      .. image:: /_static/demo_simple/laptop_test3_pre.jpeg
         :target: _static/demo_simple/laptop_test3_pre.jpeg
         :alt: Typing Latency Tester sitting below a laptop screen
              with its light sensor over a line in a text
              editor on screen and the tester plugged into the
              laptop over USB. The editor shows summary result
              lines from prior test runs.

      | Screen top: Optional graph utility with progress reports
      | Screen bottom: Editor the tester is typing in, with typed results
      | Breadboard: Tester that types while watching screen brightness

   .. grid-item-card::
      :shadow: none
      :text-align: left

      .. image:: /_static/demo_simple/test_2.png
         :target: _static/demo_simple/test_2.png
         :alt: Three stacked panels. Top, "Typing latency", a histogram
              of the transition latencies labeled 24, 33, and 51
              milliseconds for the minimum, median, and maximum. Middle,
              "Brightness vs. time after device queues first key press",
              the brightness trace of each AB transition, most dropping
              between about 25 and 40 milliseconds and a few falling
              late near 45 to 50, with machine and test details below
              it. Bottom, "USB queue and acknowledge of the press of
              each first key", the press times spread evenly across the
              assumed monitor refresh interval, the ack times soon after
              each press time. The latencies shown match the typed
              results for test two in the editor of the other image.

      Graphical report for test two, showing some longer latencies

Explore the documentation
-------------------------

-   :doc:`Overview <01_intro/index>`:
    :doc:`Why <01_intro/intro>` you might care about typing latency,
    how the tester :doc:`types <01_intro/operation>` on your computer
    and watches your display brightness,
    how the tester :doc:`measures <01_intro/how_we_measure>` latency,
    its :doc:`accuracy <01_intro/accuracy>`,
    and its :doc:`safety <01_intro/what_firmware_does>`,
    plus :doc:`related <01_intro/related_work>` latency measurement work.
-   :doc:`Build <02_build/index>`:
    How to create the tester,
    including
    :doc:`recommended microcontrollers <02_build/other_microcontrollers>`
    or adapting to :doc:`other microcontrollers <02_build/others>`.
-   :doc:`Use <04_use/index>`:
    Measuring your computer system's latency.
-   :doc:`Examples <06_examples/index>`:
    What the result graphs might look like.
-   :doc:`Background <20_background/index>`:
    Keyboard and typing details.

.. toctree::
   :maxdepth: 2
   :hidden:

   01_intro/index
   02_build/index
   04_use/index
   06_examples/index
   20_background/index

