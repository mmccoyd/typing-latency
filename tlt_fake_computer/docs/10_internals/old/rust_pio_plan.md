# Old Rust PIO arch sketch

These are tentative notes only.

- Arrival stamp. A handler chained ahead of the host driver's in
  bind_interrupts! reads BUFF_STATUS and stamps when the completed
  buffer is the HID endpoint's. NAKed polls don't complete a buffer, so
  they don't stamp. The same handler runs on every CDC completion and
  returns in a microsecond.
- Processing cutoff. The plan for a tick is final at tick minus delay,
  which is when the value is pushed to the PIO. The delay is the budget
  for the boundary press.

- PIO program. A countdown loop takes one cycle per step, so 10 ms at
  125 MHz is 1,250,000 cycles less the loop's fixed instructions. pull
  noblock repeats the last value, so an empty tick keeps the LED where
  it is. An irq at each tick lets software stamp the tick as an
  occasional check on the sync.

- Timer alarms. embassy-time claims one alarm. The PIO sync takes
  another, or a PWM wrap interrupt.
- Detach reset. Pushing BLANK through the PIO path lands it at the next
  tick, up to one interval late, which is fine on detach. An immediate
  reset means software taking the pin back.
- Host bus task. The host driver never errors a pending read on detach,
  so the bus task is select over the bus event and the device work, then
  drop the handlers, free the address, and loop. The shipped keyboard
  example hangs here.
- Class handlers. KbdHandler needs the boot protocol, which the tester
  now advertises. CdcAcmHost with one set_control_line_state per
  enumeration for DTR.
- Logging. defmt-rtt in non-blocking skip mode. It holds a critical
  section per frame, so prints stay short and out of interrupt handlers,
  which is why the cleanup task prints after the tick.
- Handlers in RAM. The stamp handler and anything on the tick path may
  want #[link_section] into RAM so a cold flash cache doesn't add a
  first-run miss.

- Testable core. The two-plan state as a pure function of events and a
  fake clock, so the native harness covers the tick math and the
  late-press case.
- Enumeration count. One per cold tester boot is the expectation, from
  Setup() reattaching only if already mounted. Unmeasured. The
  dev-phases page says "every boot," which is the unverified version.

