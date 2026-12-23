# Common TLT code

Library providing the core platform independent code of the latency tester.
Its parts are created and called into by either
tlt_device, tlt_native, or testing code.

The core entry point is
`Sampler(board, selected_period, earlier_fit_period, pattern)`
and `Sampler::Run(cdc)` to run a latency test.

## Platform independence

No file here includes a device header.
What still differs by platform,
Arduino include names that resolve to fakes on the host
and a few `#ifdef` splits,
is listed in `../README.md`.
