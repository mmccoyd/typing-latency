# Patterns typed

We measure typing latency with `A` and `B` versions of on-screen text
designed to create a high brightness contrast under the sensor.
The simplest and most intuitive pattern is typing one visible
character to go from `A` to `B`, and later deleting that character
to go back to `A`.
The `hash1` pattern does that.

```text
  _       cursor: before starting
  _       A version of the hash1 pattern
  #_      B version
  ^       sensor
```

The `A` and `B` versions of a pattern are a combination of the assumed
sensor location,
text around the sensor,
and
cursor location.
The screen cursor is used to initially align the sensor.
Though the cursor might then be moved out of the way if necessary,
    or it might be visible to the sensor in `A` or `B`.
The tester assumes that the lines above and below the sensor are fixed.

## One-character patterns

The simplest patterns are typing and deleting one printable ASCII character,
    such as done by the pattern `hash1` above.
Only one character gets typed,
    so they're the fastest at causing a change under the cursor.
Though that speed advantage is only about 2 ms per character,
which is small relative to typical system latencies.
Their disadvantage is that the cursor's brightness
either affects the starting `A` text or bleeds into the sensor
field in `B`.
So they may require a high screen contrast, very exact and narrow sensor
positioning, or large font.

The pattern `space1` is the second one-character pattern;
it works well with a block cursor.
The `backspace1` pattern was introduced earlier
and is the third one-character pattern.

```text
  █       cursor: before starting
  █       A version of the space1 pattern
   █      B    "
  ^       sensor
```

## Multi-character patterns

If the on-screen situation is challenging,
    expanding the changed area under and near the cursor
    with a multi-character pattern helps.

-   `hash3` is the default pattern and,
    with good screen contrast and font size,
    can work well with any cursor.
-   `space3` is for the block cursor and adds spaces instead of hashes.
-   `backspace3` is generally the inverse of `hash3`;
    it times removing three hash characters.

```text
xx_       cursor: existing position before starting (with existing xx)
_         A version of hash3     (backed up to clear under the sensor)
 ###_     B    "
  ^       sensor: position held at (over the prestart cursor location)
```

## Unicode drag pattern

For a lower contrast color scheme or screen, more help may be needed.
One way to get high contrast is by manually adding bright Unicode
characters after the cursor.
Then the microcontroller can drag them under the sensor
or push them away from it, with the `drag3` pattern.
Any cursor should work fine as the cursor winds up away from the sensor.

```text
xxx▏ ███    cursor: before starting, plus manually added █ characters.
   ▏ ███    A version of the drag3 pattern
▏ ███       B    "
   ^        sensor
```

The steps to enter a non-ASCII Unicode character vary between
operating systems and applications, so are left to the user.

## Pattern recommendations

Which `A` to `B` patterns work best depends on the screen contrast, cursor,
    and font size.
These are some recommendations.

-   With an easy on-screen situation
    -   `hash3` (or `hash1`)
        -   Good easy pattern that often works fine

            ```text
            from:  '_    '  or  '_ '
            to:    ' ###_'  or  '#_'
            sensor:   ^          ^
            ```

-   Block cursor
    -   `space3`, `space1`
        -   Easy highest contrast

            ```text
            from:  ' █  '  or  '█'
            to:    '   █'  or  ' █'
            sensor:  ^          ^
            ```

-   Pipe or bar cursor
    -   `drag3`
        -   Highest contrast, but more work to set up
        -   Requires adding block characters, █, to the right of the cursor.

            ```text
            from:  '   ▏ ███ '
            to:    '▏ ███    '
            sensor:    ^
            ```

The `backspace1` and `backspace3` patterns are just
brightness inverses of the hash patterns.
In the future, they'll make it easier to detect that `A` has been returned to,
that the sensor hasn't moved away from its starting position.
But that detection isn't implemented yet.
Detecting that you're back at something to delete is feasible.
Detecting that you're at the same spot in the uniform background isn't.
