# Introduction

Typing is a core way that we interact with our computers
as part of more complex cognitive tasks,
such as online conversations or crafting documents.
But typing is a physical subtask, or it should be.
It has a physical feedback loop with visual confirmation.

You do something and expect the world you see to change.
You turn the handlebars, and the bicycle's direction changes.
You turn the steering wheel, and the car's direction changes.
You see those changes, and know the action worked.

## Latency can be an issue

When typing, you press a key and see it on the screen.
That key. Not some other key.
You then know the action worked.
Your brain can move on.
If the feedback loop works well,
the typing can become and stay automatic.
But if the key reaching the screen takes too long or has too variable a delay,
it's much harder for typing to become and stay an automatic subtask.

If you're worried your keyboard isn't acting properly
or is very slow, you're no longer thinking about what you were working on.
Instead, you're wondering if your keyboard or computer might not
be working as it should or as it normally does.
Is something off with it? Or are you imagining it being off?
Being able to quantify the latency is useful in deciding between those.

## Our tool

The Typing Latency Tester
measures most of the latency between when you press a key
and when the screen brightness changes under the light sensor,
as photons that you and it can see.
It types a quick summary report,
and a Python utility app can produce a better summary
with a detailed view of time vs. brightness.
It's straightforward to build from a few parts and a wire stripper,
and easy to use.
The tester is like your auto mechanic's diagnostic probes,
but it measures the typing to display latency
of your computer system, which you may drive more often.

The tester makes it easier to see whether your system's typing lag has
changed, is long, or how it varies.
It doesn't resolve the latency, but it accurately measures and reports it,
which is often a great first step for understanding and improving things.

In more detail, the tester measures
the input-to-photon system latency
between
a microcontroller, acting as a keyboard,
queuing a keypress for USB
and
the physical brightness changing on screen
in an editor,
as measured by a light sensor.
To detect that the keypress has reached the screen,
it sets up a dark precondition
and a key sequence that should change it to light
(or a sequence going from light to dark).
It doesn't measure the portion of the time within a normal keyboard
between you pressing the physical key
    and the keyboard queuing the outgoing USB, but that's usually brief.

<!-- Use cases -->

The tester strives to support two use cases.

<!-- vale Google.FirstPerson = NO -->

-   Easy checks of system latency.
    "Is my system slow or fast right now? How much?"
-   More detailed and repeatable analysis
    for anyone studying system latency
    and needing a ready tool for accurate and believable results.
    "How does latency change with X vs. Y?"

<!-- vale Google.FirstPerson = YES -->

<!-- Documentation overview -->

This documentation provides a user perspective of
why you might care about typing latency,
describes how the tester [measures](./how_we_measure.md) latency,
shows how to [build](../02_build/index.rst) and [use](../04_use/index.md) it,
and some [example results](../06_examples/index.md).
It also covers
[recommended microcontrollers](../02_build/other_microcontrollers.md),
adapting to [other microcontrollers](../02_build/others.md),
and some [background](../20_background/index.md) information.

<!-- Ending -->

We hope the tester helps in understanding or resolving
    typing latency or variation,
    as an aid in maintaining a responsive set of tools.

