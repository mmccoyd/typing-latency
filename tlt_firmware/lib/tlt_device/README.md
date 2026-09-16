# Typing-latency entry code with Arduino (device) backed PAL

Library providing the typing-latency entry point on device.
It passes an Arduino (device) backed PAL to the core common code.

It depends on Arduino includes.

It contains:

-   Main entry point functions in `typing_latency_tester.[h|cpp]`
-   Low level link to the Arduino libraries in `board.[h|cpp]` and `print_impl.[h|cpp]`

