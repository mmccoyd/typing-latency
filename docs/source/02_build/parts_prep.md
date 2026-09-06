# Prepare parts

The next step is to prepare the parts to be as shown.

```{image} /_static/parts/parts_preped.jpeg
:class: dark-light
:width: 500px
:align: center
:alt: The parts from the below parts list, but with the above now complete.
```

## Sensor shield

The goal with the heat shrink is to limit where light comes from
and to protect the bare leads from shorts or fingers disturbing the
sensing circuit.
Tape can be used for this, but the heat shrink is tidier.

<!-- vale Google.Colons = NO -->

**1/4"**: The 1/4" tubing does the main work of narrowing where the
sensor measures light from.

Cut a length of 1/4" heat shrink tubing so it extends about
1 cm past the main body of the light sensor at each end.
Leaving the front-end a bit long is fine,
as later on you can cut it down at an angle with a longer part upward
to help block overhead light.
You want the back-end long enough to provide a base for the
3/16" tubing to close around and seal the back.

Center the light sensor body within that and shrink using
your favorite heat source.

Add a gentle 90° bend to the lead wires so that the sensor can more easily
point at the screen while the wires to it come in from the side.

**3/32"**: The 3/32" tubing is a bit of insurance against squeezing the leads
together and shorting out the circuit.

Slide a section of it
on to the longer sensor lead, but leave a generous bit of lead exposed
to fit into the jumper wire socket. No need to shrink it. It shrinks
in the next step.

**3/16"**: The 3/16" tubing helps to further block light from the back and
wraps up the exposed leads to prevent messing
with the circuit while holding the sensor.

Cut a section that fits up against the back of the sensor body
yet leave enough of the sensor lead ends free to fully seat into
the jumper wire sockets. A bit of a gap left with bare sensor leads
is better than the sensor always pulling out of the jumper sockets.

Slide that section on over the shrunk 1/4" tubing and shrink it down.

**Result**: You should now have a shielded and encased sensor with
uneven length leads sticking out. That's what you want.

## Pairing jumper wires

A two wire bundle is more convenient than two wires going all over.
Make two-pin jumper wires using heat shrink tubing or tape.
Take two jumper wires and join them at the ends and the middle.

To keep straight what wire means what,
it helps if these are colored something
reddish (for the power) and something
not-red not-black (for the return signal).
Ideally matching the third wire color you have for the breadboarding.

At the ends, align the exposed metal tab bits so they sit side-by-side
on the same face of the constructed two-pin end.
That puts the pins 0.1" apart, as expected by the breadboard.

The 3/16" heat shrink should just slide over the ends pressed
against each other.

Slide one section into the middle of the two wires, to keep them tidy.
And then one section onto each end,
leaving the very outside ends of the socket and pin housings
bare of tubing.
This is to not interfere with plugging the pins into the breadboard
or into other wire sockets.

Untwist the wires as you can while doing this.

At the socket end, leave the red wire's socket
a bit recessed from the non-red
one to match the power lead to the sensor protruding further
than the return lead.

Shrink with your favorite heat source.

If you need a longer wire to reach from the microcontroller
to the screen, chain together multiple two-pin jumpers.

## Insert sensor leads into jumper wire

Connect the sensor to the jumpers,
inserting the longer lead into the red power wire's
socket.

## Buttons (tactile switches)

The buttons fit into the breadboard much better if their
leads are straightened out. Use the tip of the wire strippers
to grip each lead sideways and flatten out the bends it has.
Then squeeze the two leads together a bit, so the ends are about
0.2" apart.

## Resistor

Trim the resistor leads and bend them into a 'U'
so the ends are about 1 cm apart and extend down about
1 cm from the resistor body.

## Wires

For the wires, it's easiest to cut them off as you
lay them into the breadboard.
A handy method for doing that, is to:

-   Strip a little off the wire end, while still attached to the spool
-   Push that starting end into the board
-   Lay the wire loosely down to where it should go.
    Loosely because it's easier to shorten a wire than lengthen it.
-   Leave some length after that for stripping the end
-   Cut the wire
-   Strip the finishing end
-   Insert the finishing end into the breadboard.

