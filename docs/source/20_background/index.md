# Background

This is a little background on how keyboards and real typing work.
It's a simplified overview of how
a USB human interface device (HID) keyboard sends keys to the computer.

## Polling intervals and pressed keys

When a key is pressed,
the keyboard adds it to an 8-byte array on the microcontroller
that holds
up to six pressed keys
and the pressed modifiers.
A key or modifier that's absent from the array is released, not-pressed.
Each USB polling interval, assumed to be one millisecond,
the computer initiates a retrieval of that array
and tells the keyboard that it did so.
The data retrieved is a USB HID report.

The string "I saw snow" could be reported as follows,
if typed faster than a human.
In the visualization,
'⇧' marks when the left Shift is down,
and '·' marks an empty byte.
The first byte holds the modifiers, the second is reserved,
and the remaining six hold pressed keys.

```text
1: ⇧·i·····
2: ·· saw··
3: ········
4: ·· snow·
5: ········
```

Reading by polling interval, the HID reports are:

-   1: `Shift` and `i` are down
-   2: `Space`, `s`, `a`, `w` are down; everything else is released
-   3: Everything is released; nothing new, as `Space` repeats next
-   4: `Space`, `s`, `n`, `o`, `w` are down; everything else is released
-   5: Everything is released

That's the fastest this could be typed and reported using this protocol,
the standard 8-byte boot keyboard report layout.
For simplicity, the reports for " saw" and " snow"
list the keys in the order of "I saw snow",
but each HID report can list its keycodes in any order.

There is also a more flexible report protocol
to support a richer set of devices.
It allows defining your own report contents
and includes a better standard keyboard report.
But that better standard keyboard report doesn't change the essentials:
modifiers are shared by everything in a polling interval,
and the press and release of a key fall in separate polling intervals.

## Real human typing

Typing a semantically meaningful string, like "foo == 'a'",
could take up to two polling intervals per character.
And that's a more accurate way to present it to the
host computer and any editor software we're typing in.

Humans have occasional overlap of pressing some new keys
before releasing previous ones,
but they're unlikely to press all of " saw"
before releasing any of them.
So a human typing the string "I saw snow"
would likely spread it out over more polling intervals,
with many extra ones where nothing new happens at all.
Using just two polling intervals for each typed key
would correspond to a burst typing speed of
6,000 words per minute (60 × 1000 / 2 / 5).

