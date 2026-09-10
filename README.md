<!-- Images of tester use and graph result.
    Absolute URLs (raw.githubusercontent) used so they render on PyPI, not just GitHub.
    -->
<p align="center">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/main/docs/source/_static/demo_simple/laptop_test3_pre.jpeg"
       width="48%"
       alt="Typing Latency Tester below a laptop screen, its light sensor over a line in the editor, plugged into the laptop over USB">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/main/docs/source/_static/demo_simple/test_2.png"
       width="48%"
       alt="Graphical report from the most recent test run">
</p>

The Typing Latency Tester measures how long it takes for
a keypress leaving your keyboard to
appear as a physical brightness change on screen in your editor.
It plots a histogram of those delays,
as variation can be more disruptive than general slowness.

-   The [user documentation site](https://typing-latency.readthedocs.io)
    is the best starting point.
    It describes why you might want it, what it does,
    and how to build and use it.
    The [Change Log](CHANGELOG.md) describes the tester's evolution.
-   The tester requires a light sensor and a small microcontroller.
-   The microcontroller firmware creates a custom USB keyboard
    that types and deletes a few characters in your editor
    and then types a short summary report line.
    Prebuilt firmware for a few boards is provided with the release
    or can be built for many RP2040/RP2350 boards from the
    C++17 source in `tlt_firmware/`.
-   A graphical report can be created with the optional utility
    that listens to data from the microcontroller over a
    USB serial port.
    The utility can be installed as a package
    or run directly from the Python source in `src/typing_latency`,
    see either the
    [user docs](https://typing-latency.readthedocs.io/04_use/basic.html#if-graphing-install-graph-utility)
    or the [detailed ones](INSTALL_PYTHON.md).

## Project structure

-   `/`: Tooling setup for the Python graph and log utility
-   `docs/`: [User documentation site](
    https://typing-latency.readthedocs.io) source
-   [`src/`](src/): Graphing and logging utility (Python)
-   [`tlt_firmware/`](tlt_firmware/): Microcontroller firmware
    (C++ PlatformIO)
-   [`tlt_protocol/`](tlt_protocol/): JSON sent from tester to host

## AI use disclosure

AI tools were used in developing this.
Primarily as assistants, not as the main developer.
Parts with heavy AI creation are checked in as "Co-developed-by: AI."
The AI content has been reviewed and edited by a human developer.

Beyond creating a useful tool,
a goal was to refresh C++ skills and explore AI co-development.
Thus, the progression from doing it bare to collaborating with an AI.

### Initial: No AI or light GPT-5 mini

The initial versions were written equally with no AI in Neovim
and with GPT-5 mini in VSCode,
through v0.1.0-alpha.6.

GPT-5 mini assisted with:

-   Small in-line suggestions, usually of what we were about to type.
-   Occasionally broader replacement of variable names such as when
    converting a function with arguments into a member function
    using self.
-   Auto documentation lists for data schemas.
-   Debugging editor configuration and build setup for libraries.

### Current: Claude Code assistance and features

Claude Code is currently used for phased feature creation, small tasks,
and review.
The use is co-development with strong human action, guidance, and review,
not a setup for orchestrated multi-agent auto generation.

### Web AI search

Web-based AI search with Gemini 3 has helped throughout
with queries such as:
"How to do X in Altair" or "What are current JSON parsing options."
As have NotebookLM and Perplexity.

