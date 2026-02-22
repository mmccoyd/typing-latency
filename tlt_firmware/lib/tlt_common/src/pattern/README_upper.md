# Patterns

Sequences of Key Patterns to go between A and B on screen. And lists of them.

A Pattern types keys through the Arduino Keyboard
to cause a line on the computer screen to alternate between
two different character sequences
to cause a detectable brightness change.

A simple example is a Pattern that types the hash character '#'
and later deletes it, which could work well with a
bar '|' or underline '_' cursor.
For a solid block cursor '█', a better simple Pattern to use would
type and later delete a space ' '.

We provide predefined Patterns for a some common situations,
and more can be easily added.

These classes implement individual patterns, definable by vectors of keys,
and a list to easily cycle through patterns.
