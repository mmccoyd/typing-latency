# Patterns

Static data classes used by other classes.
Their only dynamic aspect is that PatternList
tracks which Pattern is currently selected.

Their uses are: 

- PatternList: used by the typing_latency_tester
  to pick the pattern.
- Pattern: used by the Sampler and Baseline to test latency.
- Keys and Key: are how the things to type are described in
  Pattern.

A Pattern holds several Key sequences.
Each of which, when typed, changes
a line on the computer screen to alternate between
two different character sequences
to cause a detectable brightness change,
or to setup or recover from such as shift.

A simple example is a Pattern adding the hash character '#'
and later deleting it, which could work well with a
bar '|' or underline '_' cursor.
For a solid block cursor '█', a better simple Pattern to use would
type and later delete a space ' '.

We provide predefined Patterns for a some common situations,
and more can be easily added.