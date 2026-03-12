# Patterns typed

We measure typing latency with A and B versions of on-screen text 
designed to create a high brightness contrast under the sensor.
The simplest and most intuitive pattern is typing one visible
character to go from A to B, and later deleting that character
to go back to A.
The `hash1` pattern does that. 

```text
  _       cursor: before starting
  _       A version of the hash1 pattern
  #_      B version
  ^       sensor
```

The A and B versions of a pattern are a combination of the assumed
sensor location,
cursor location, and text around the sensor.
The screen cursor is used to initially align the sensor.
Though the cursor might then be moved out of the way if necessary,
    or it might be visible to the sensor in A or B.
We assume that the lines above and below the sensor are fixed.

## One-character patterns

The simplest patterns are typing and deleting one printable ASCII character,
    such as done by the pattern `hash1` above.
Only one character gets typed,
    so they are the fastest at causing a change under the cursor.
Though that speed advantage is only about 2 ms per character,
which isn't large within common system latencies.
Their disadvantage is that the cursor's brightness
affects either the starting A text or can bleed into the sensor
field in B.
So they may require a high screen contrast, very exact and narrow sensor
positioning, or large font.

The pattern `space1` is the second one-character pattern,
    and it works well with a block cursor.

```text
  █       cursor: before starting
  █       A version of the space1 pattern
   █      B    "
  ^       sensor
```

## Multi-character patterns

If the onscreen situation is challenging, 
    we can expand the area we change under and near the cursor
    with a multi-character pattern.
`Hash3` is the default pattern and with good screen contrast and font size
    can work well with any cursor.
`Space3` is for the block cursor and adds spaces instead of hashes.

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
Then the microcontroller can just drag them under the sensor
or push push them away from it, with the `drag3` pattern.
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

Which A to B patterns will work depends on the screen contrast, cursor,
    and font size.
These are some recommendations.

-   With an easy on-screen situation
    -   hash3 (or hash1)
        -   Good easy pattern that often works fine

            ```text
            from:  '_    '  or  '_ '
            to:    ' ###_'  or  '#_'
            sensor:   ^          ^
            ```

-   Block cursor
    -   space3, space1
        -   Easy highest contrast

            ```text
            from:  ' █  '  or  '█' 
            to:    '   █'  or  ' █'
            sensor:  ^          ^
            ```

-   Pipe or bar cursor
    -   drag3
        -   Highest contrast, but more work to setup
        -   Requires adding block characters, █, to the right of the cursor.

            ```text
            from:  '   ▏ ███ '
            to:    '▏ ███    '
            sensor:    ^
            ```

