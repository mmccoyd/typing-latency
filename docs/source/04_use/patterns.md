# Patterns typed

We measure typing latency with `A` and `B` versions of on-screen text
designed to create a high brightness contrast under the sensor.
The simplest and most intuitive pattern is typing one visible
character to go from `A` to `B`, and later deleting that character
to go back to `A`.

`hash1` does that.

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
the cursor location.
The screen cursor is used to initially align the sensor.
The pattern might leave the cursor near where it started,
    likely visible to the sensor in `A` or `B`,
    or it might type enough to put the cursor farther away,
    likely outside the sensor's view.
The tester assumes that the lines above and below the sensor are fixed.

## One-character patterns

The simplest patterns are typing and deleting one printable ASCII character.
Only one character gets typed,
    so they're the most accurate for causing a timed change under the cursor.
A disadvantage is that the cursor's brightness
    either affects the starting `A` text or bleeds into the sensor
    field in `B`.
So they need good sensor positioning, or a large font.

The default pattern is the one-character pattern `hash1`
because one-character patterns
give the most accurate and least confusing results,
and a larger font can be used if needed.

-   `hash1` is described above.

-   `backspace1` was introduced
[earlier](../01_intro/how_we_measure.md)
and is the second one-character pattern.

-   `space1` is the third one-character pattern and
works well with a block cursor.
It pushes the cursor block out from under the sensor.

```text
  █       cursor: before starting
  █       A version of the space1 pattern
   █      B    "
  ^       sensor
```

## Multi-character patterns

If the on-screen situation is challenging,
    it can help to expand
    the area of the change relative to the area the sensor sees.
A multi-character pattern is a way to do that,
    if a larger font can't be used.

-   `hash3` can work well with any cursor
    with good screen contrast.

```text
xx_       cursor: existing position before starting (with existing xx)
_         A version of hash3     (backed up to clear under the sensor)
 ###_     B    "
  ^       sensor: position held at (over the prestart cursor location)
```

-   `backspace3` is generally the inverse of `hash3`;
    it times removing three hash characters.

-   `space3` is for the block cursor and adds spaces instead of hashes.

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

Which pattern is better depends on your cursor and whether you want to
add or remove text.

With an easy on-screen situation, use:

-   Bar or underline cursor: `hash1` or `backspace1`
-   Block cursor: `space1` or, with the sensor after the cursor, `backspace1`

With a difficult on-screen situation,
use a larger font or the multi-character patterns.

-   Bar or underline cursor: `hash3` or `backspace3`
-   Block cursor: `space3`
-   For the highest contrast: `drag3`
