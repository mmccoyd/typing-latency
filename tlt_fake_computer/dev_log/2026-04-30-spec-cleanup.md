# Spec cleanup pass—fake computer

Second pass over the scoping docs, after the initial pivot in
`2026-04-30-initial-scoping.md`.
One substantive spec change plus a sweep of style and consistency fixes.

## Blue flash trigger moved from key up to key down

The original input plan said:

-   HID `'|' up` → flash LED blue for half a second

…directly above a sentence that read
"Ignore other HID input, including the key up events."
That's a contradiction:
the spec was ignoring every key up event except for one,
which would have forced a special case in the HID handler
for a single keycode.

Reframed:

-   HID `'|' down` → flash LED blue for half a second

This removes the carve-out and lines up with the rest of the HID
handling, which already keys off down events
(`#` down, backspace down).
The semantic role of the flash is unchanged.
The `|` character appears inside the final report typed by the
tester at end of run, so the blue flash still tells a developer
watching the LED that the test reached its expected end state.

## Style and consistency

A batch of small fixes landed alongside the spec change.
None are load-bearing—the git diff captures them—but
they're worth listing here so a future reader knows the
docs got a polish pass and not just a content edit:

-   Hertz capitalization (`100 Hz`, not `100 hz`).
-   Sentence-case headings on the `USB device` and `USB host`
    sections, matching the rest of the README.
-   `single-threaded` hyphenated when used as an adjective.
-   `docs/issues.md` top heading promoted from `##` to `#`.
-   `DEV_PHASES.md` says "no host side yet" rather than
    "no host device yet"; the latter was ambiguous since
    the host port talks to a device.
-   `docs/using_native_for_host.md` retitled to match its
    filename and the rest of the host/device terminology.
