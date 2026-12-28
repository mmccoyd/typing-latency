<!-- Images of tester use and graph result.
    Absolute URLs (raw.githubusercontent) used so they render on PyPI, not just GitHub.
    These two are the only per-release URLs not in the reference block at
    the bottom of this file; raw HTML can't use the reference form.
    The tag in each moves alongside those.
    -->
<p align="center">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/v0.1.0-alpha.13/docs/source/_static/demo_simple/laptop_test3_pre.jpeg"
       width="48%"
       alt="Typing Latency Tester below a laptop screen, its light sensor over a line in the editor, plugged into the laptop over USB">
  <img align="middle"
       src="https://raw.githubusercontent.com/mmccoyd/typing-latency/v0.1.0-alpha.13/docs/source/_static/demo_simple/test_2.png"
       width="48%"
       alt="Graphical report from the most recent test run">
</p>

The Typing Latency Tester measures how long it takes for
a keypress leaving your keyboard to
appear as a physical brightness change on screen in your editor.
It plots a histogram of those delays,
as variation can be more disruptive than general slowness.

-   The [user documentation site][docs]
    is the place to start.
    It describes why you might want it, what it does,
    and how to build and use it.
    The [Change Log][changelog] describes the tester's evolution.
-   The tester requires a light sensor and a small microcontroller.
-   The microcontroller firmware creates a custom USB keyboard
    that types and deletes a few characters in your editor
    and then types a short summary report line.
    Prebuilt firmware for a few boards is provided with each [release][releases]
    or can be built for many RP2040/RP2350 boards from the
    C++23 source in `tlt_firmware/`.
-   A graphical report can be created with the optional utility
    that listens to data from the microcontroller over a
    USB serial port.
    The utility can be installed as a [package][pypi]
    or run directly from the Python source in `src/typing_latency`,
    see either the
    [user docs][install-docs] or the [detailed ones][install-graph-utility].

## Project structure

-   `/`: Tooling setup for the Python graph and log utility
-   `arch/`: Code architecture documents
-   `docs/`: [User documentation site][docs] source
-   [`src/`][src]: Graphing and logging utility (Python)
-   [`tlt_firmware/`][firmware]: Microcontroller firmware
    (C++ PlatformIO)
-   [`tlt_protocol/`][protocol]: JSON sent from tester to host

## AI use disclosure

AI tools were used in developing this.
Primarily as assistants, not as the main developer.
Parts with heavy AI creation are checked in as "Co-developed-by: AI".
The AI content has been reviewed and edited by a human developer.

Beyond creating a useful tool,
a goal was to refresh C++ skills and explore AI co-development.
Thus, the progression from doing it bare to collaborating with an AI.

### Initial: No AI or light GPT-5 mini

The initial versions were written equally with no AI in Neovim
and with GPT-5 mini in VSCode,
through `v0.1.0-alpha.6`.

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
"How to do X in Altair" or "What are current JSON parsing options".
As have NotebookLM and Perplexity.

<!-- Versioned link targets
     Grouped by what a release version bump does to them.
     Absolute rather than relative because this file is also the PyPI long
     description, where a relative link resolves against the project page
     instead of the repository and dies.

     Moves to the tag on every release: GitHub shows this file live,
     and the PyPI page freezes its text at upload but resolves these live,
     so they have to name the tree this release was built from.
     The two intro image URLs at the top of this file move with them.
     -->
[install-graph-utility]: https://github.com/mmccoyd/typing-latency/blob/v0.1.0-alpha.13/INSTALL_GRAPH_UTILITY.md
[src]: https://github.com/mmccoyd/typing-latency/tree/v0.1.0-alpha.13/src
[firmware]: https://github.com/mmccoyd/typing-latency/tree/v0.1.0-alpha.13/tlt_firmware
[protocol]: https://github.com/mmccoyd/typing-latency/tree/v0.1.0-alpha.13/tlt_protocol

<!-- Non-versioned link targets
     Stays current: a reader on an older version's PyPI page wants today's
     changelog and today's documentation, not the ones frozen at that
     upload. Read the Docs serves `/en/<version>/`, and `latest` is the
     one version guaranteed to have been built.
     -->
[changelog]: https://github.com/mmccoyd/typing-latency/blob/main/CHANGELOG.md
[docs]: https://typing-latency.readthedocs.io/
[install-docs]: https://typing-latency.readthedocs.io/en/latest/04_use/basic.html#if-graphing-install-graph-utility
[pypi]: https://pypi.org/project/typing-latency/
[releases]: https://github.com/mmccoyd/typing-latency/releases

