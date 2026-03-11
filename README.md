<image: use> <image: graphical report>


This is the repository for the Typing Latency Tester,
which measures how long it takes for
a keypress leaving your keyboard to
appear as a physical brightness change on screen in your editor.

-   The [user documentation](
    todo)
    describes why, with what, and how in detail.
-   The tester requires a light sensor and a small microcontroller.
-   The microcontroller firmware creates a custom USB keyboard
    that types and deletes a few characters in your editor
    and then types a short summary report line.
    The firmware is available in the release files
    or can be built from the C++17 source in `tlt_firmware/`.
-   A graphical or log report can be created with the optional utility
    that listens to data from the microcontroller over a
    USB serial port.
    The utility can be installed as a Python package
    or run directly from the source in `src/typing_latency`.

