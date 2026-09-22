# Rust development phases

The order the Rust fake lands in, from docs-only to a working device.
`dev_phases_cpp.md` is the C++ phasing it replaces.
Status: not started.

## Early checks

Things to try as soon as the host stack enumerates the tester,
before the phases past that point are laid out,
since a failure changes the plan.

-   Detach and reattach.
    Every tester boot presents as enumerate (CDC only), detach,
    enumerate (CDC and HID),
    because the tester's `Setup()` reattaches to add HID
    once CDC has already enumerated.
    A reflash or reset of the tester mid-session does the same.
    The host stack has to survive that and reopen both interfaces,
    with the LED back at `BLANK`.
-   DTR on the CDC interface.
    The tester's CDC `write()` may send only while the host has asserted
    DTR, returning short otherwise,
    which is the "no terminal open, output vanishes" behavior.
    If so, the fake has to send `SET_CONTROL_LINE_STATE` with DTR set
    after enumerating the CDC interface,
    which a minimal host CDC class may not do on its own.
    Confirm against `Adafruit_USBD_CDC::write` first.

## Rough look at phases

-   Arch decisions and checks
    -   What would USB handling for HID and CDC look like.
-   Project that reports boot over SWD, observed by tooling up on dev host.
-   Pass through CDC, to know if test finished cleanly.
-   HID to LED pipeline.
