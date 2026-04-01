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

This Typing Latency Tester was developed with assistance from AI tools.
The content has been reviewed and edited by a human,
so far strongly reviewed.

Various AI tools were used to assist in creating it
or in some cases create entire sub parts,
though with full human review.
Parts with heavy AI creation are checked in as Co-developed
by the AI.

Beyond creating a tool to measure what many of us do every day,
a goal of this was to refresh my C++ skills
and explore AI co-development.
Hence the light and then integrated
AI assistance progression in the development.

### Web AI search

Web based AI search with Gemini 3 has helped throughout
with queries such as:
"How to do X in Altair" or "What are current JSON parsing options".

### Initial development: No AI or light GPT-5 mini use

The initial versions of this, through v0.1.0-alpha.6,
were written equally with no AI in Neovim
and with the default AI integration of GPT-5 mini within VSCode.

Within VSCode, GPT-5 mini assisted with:

-   Small in-line suggestions, usually of what I was about to type.
-   Occasionally broader replacement of variable names such as when
    converting a function with arguments into a member function
    using self.
-   Auto documentation lists for data schemas.
-   Debugging editor configuration and build setup for libraries.

### Post v0.1.0-alpha.6: Claude Code assistance and features.

In the next phase we intend to explore Claude Code use
for review and for small feature creation.
But with strong human review.
