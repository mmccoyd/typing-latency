# Issues

Possible issues to watch.

## From the old two USB ports plan

### Polling jitter

Is PIO USB host polling jitter low enough for stable polling
and to accurately measure fake latency?
Do the tester boards that have stable clocks still create
a clean alignment between what the tester thinks is the clock
and what the fake computer USB displays as its clock through
the query and acknowledgment timings?

Any jitter issues don't affect the brightness rise/fall time
testing, so that purpose of the fake isn't affected.

### PID/VID

Still needs to be determined.
Or we can use some default values as this isn't a very public device.
