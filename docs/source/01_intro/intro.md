# Introduction

Sometimes the characters we type take much longer to show up in our editor,
    causing us to consciously type harder or lighter,
    injecting details about typing into what we were really trying to do.
This tester measures most of the latency between key press and
    screen photon change,
    specifically between
    a microcontroller "keyboard" starting to add typed keys to its USB output
    and the brightness change physically appearing on the computer screen,
    within your editor of choice.
It doesn't include the time from the physical key press
    until the outgoing USB is queued, which is usually brief.

The tester makes it easier to see if your system's typing lag has
    changed or is long.
We hope it helps in understanding or resolving the latency or variation,
    as an aid in maintaining a responsive set of tools.

Our goal is to support two use cases.

-   Easy checks of system latency.
    "Is my system slow or fast right now? How much?"
-   More detailed and repeatable analysis
    for anyone studying system latencies
    and needing to report accurate and believable results.
    "How does latency change with X vs Y?"

These documents provide a user overview.

