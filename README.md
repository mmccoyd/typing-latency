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

## Project structure

-   `/`: Tooling setup for the Python graph and log utility
-   `docs/`: User documentation source
-   `src/`: Graphing and logging Python source
-   `tlt_firmware/`: Firmware C++ source as a PlatformIO project

## AI use disclosure

AI tools were used in developing this.
Primarily as assistants, not as the main developer.
Parts with heavy AI creation are checked in as Co-developed-by
the AI.
The AI content has been reviewed and edited by a human developer.

Beyond creating a useful tool,
a goal was to refresh C++ skills and explore AI co-development.
Thus, the progression from doing it bare to doing it with an AI.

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

We currently use Claude Code for small tasks, review,
and phased small feature creation.
The use is co-development with strong human action, guidance, and review,
not a setup for orchestrated multi-agent auto generation.

### Web AI search

Web based AI search with Gemini 3 has helped throughout
with queries such as:
"How to do X in Altair" or "What are current JSON parsing options."
As have NotebookLM and Perplexity.

