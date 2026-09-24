# Background

This is a little background on how keyboards and real typing work.
It's a simplified overview of how
a USB human interface device (HID) keyboard sends keys to the computer.

## Polling intervals and pressed keys

The keyboard uses an array on the microcontroller to list
the modifiers that are in the pressed state
and up to six keys that are in the pressed state.
A key or modifier is indicated as released by being not listed.
Each USB polling interval, assumed to be one millisecond,
the computer initiates a retrieval of those array contents
and tells the keyboard that it did so.

The characters `I_ran_web` could be typed as follows,
with 'S' used to indicate when the left shift is down and
the space character reserved for use as a filler
to make this easier to read.

```text
1 S i
2   _ran
3
4   _web
5
```

Reading by polling interval, in this visualization:

-   1: Shift and `i` are down.
-   2: `_ran` are down in that order, everything else is released.
-   3: Everything is released. (Nothing new as we need to repeat '_' next.)
-   4: `_web` are down in that order, everything else is released.
-   5: Everything is released.

That's the fastest way to type this using this protocol,
the standard 8-byte boot keyboard report layout,
which is designed for compatibility with
very simple host software and just the keyboard or mouse.

There is also a more flexible report protocol
to support a richer set of devices.
It allows defining your own report contents
and includes a better standard keyboard report.
But that better standard keyboard report doesn't change the essentials
for us: modifiers are shared by everything in a polling interval,
and the press and release of a key fall in separate polling intervals.

## Real human typing

Typing a semantically meaningful string, like `bool foo== 'a'`,
could take up to two polling intervals per character.
And that's a more accurate way to present it to the
host computer and any editor software we're typing in.

Humans have occasional overlap of pressing some new keys
before releasing previous ones,
but they're unlikely to press all of `_ran`
before releasing any of them.
So a human typing the string `I_ran_web`
would likely spread it out over more polling intervals,
with many extra ones where nothing new happens at all.
Using just two polling intervals for each typed key
would correspond to a burst typing speed of
6,000 words per minute (60 * 1000 / 2 / 5).

