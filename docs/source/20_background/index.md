# Background

This is a little background on how keyboards and real typing work.
It's a simplified overview of how
a USB human interface device (HID) keyboard sends keys to the computer.

## Polling intervals and pressed keys

When a key is pressed,
the keyboard adds it to an 8-byte array in its microcontroller
that holds up to six pressed keys and the pressed modifiers.
A key or modifier that's absent from the array is released, not pressed.
Each USB polling interval, assumed to be one millisecond,
the computer initiates a retrieval of that array
and tells the keyboard that it did so.
The data retrieved is a USB HID report.

The string "I saw snow" could be reported as follows
(if typed faster than a human).
In the diagram,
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
-   3: Everything is released; nothing new, as `Space` and others repeat next
-   4: `Space`, `s`, `n`, `o`, `w` are down; everything else is released
-   5: Everything is released

That's the fastest this could be typed and reported using
the standard 8-byte boot keyboard report layout.

For illustration, the reports for " saw" and " snow"
list the keys in the order of "I saw snow".
But each HID report can list its keycodes in any order.
So the computer could type the keys of a " saw" report in any order,
such as "w as".

Keyboards don't usually run in the boot protocol once the computer is up,
but the difference doesn't matter for the latency results.
They run in a more flexible report protocol,
which lets the device define its own report contents.
Most define the same contents as the
8-byte boot keyboard report layout used by the tester,
while gaming keyboards often define a larger report layout.
But neither layout changes the essentials:
modifiers are shared by everything in a polling interval,
and the press and release of a key fall in separate polling intervals.

## Faster keyboards

Getting keys to the computer faster than a 1 kHz USB keyboard does
isn't usually a main contributor to everyday typing latency.
Gaming keyboards shave down the first millisecond of latency
using high-speed USB with a higher polling rate, 4–8 kHz.
A custom vendor-defined report could send sequences of keys down and up
faster in one polling interval,
but handling that would require a custom driver in the computer's
operating system.

## Real human typing

Typing a semantically meaningful string, like "foo == 'a'",
could take up to two polling intervals per character.
And that's a more accurate way to present it to the
host computer and any editor software you're typing in.

Humans have occasional overlap of pressing some new keys
before releasing previous ones,
but they're unlikely to press all of " saw"
before releasing any of them.
So a human typing the string "I saw snow"
would likely spread it out over more polling intervals,
with many extra ones where nothing new happens at all.
At a 1 kHz polling rate,
using just two polling intervals for each typed key
would correspond to a burst typing speed of
6,000 words per minute (60 × 1000 / 2 / 5).

