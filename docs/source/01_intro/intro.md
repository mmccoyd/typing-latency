# Introduction

Typing is a core way we interact with our computers
as part of a more complex cognitive task such as an on-line
conversation or crafting a document.
But typing is a physical sub-task, or should be.
It has a physical feedback loop with visual confirmation.
You do something and expect the world you see to change.
You turn the handle bars and the bicycle direction changes;
you turn the steering wheel and the car direction changes;
you see those changes and know the action worked.

For typing, you press a key and you see it on screen.
That key. Not some other key.
You then know the action worked.
Your brain can move on.
If the feedback loop works well,
the typing can become and stay automatic.
If it takes a long time for the key you pressed to get to the screen
or that time varying too much,
typing being and staying an automatic sub-task is much harder.

If you worry your keyboard isn't responding right
or is very slow, you're no longer thinking about what you were working on.
Instead you're wondering if your keyboard or computer might not
be working as it should or as it normally does.
Is something off with it? Or are you imagining it being off?
So being able to quantify the latency is useful.

The Typing Latency Tester
measures most of the latency between you pressing a key 
and the screen brightness under the light sensor changing,
as photons that it or you can see.
Hopefully from the key you typed in the real typing case.
It types a quick summary report
and a Python utility app can create a better summary
and a very detailed look at the time vs brightness. 
It is easy to make from a few parts and a wire stripper and easy to use.
The tester makes it easier to see if your system's typing lag has
changed, is long, or how it varies.
It doesn't resolve the latency, but it accurately measures and reports it,
which is usually a great first step to understanding and improving things.

In more detail,
the tester
measures
a computer's input-to-photon system latency
between
a microcontroller, acting as a keyboard,
starting to queue a key press for USB
and
the physical brightness changing on screen
in an editor or text area,
as measured by a light sensor.
To detect that the key press has reached the screen,
it sets up a dark pre-condition
and a key sequence that should change it to light
(or it can use a sequence going from light to dark).
It doesn't include the portion of the time within the keyboard 
between when the physical key is pressed
    and the outgoing USB is queued, but that is usually brief.

Our goal is to support two use cases.

-   Easy checks of system latency.
    "Is my system slow or fast right now? How much?"
-   More detailed and repeatable analysis
    for anyone studying system latency
    and needing a ready tool for accurate and believable results.
    "How does latency change with X vs Y?"

This documentation provides a user perspective of
why you might care about typing latency,
describes how the tester measures latency,
and shows how to build and use it.
It also covers
customization
and some background information.

We hope it helps in understanding or resolving the latency or variation,
    as an aid in maintaining a responsive set of tools.

