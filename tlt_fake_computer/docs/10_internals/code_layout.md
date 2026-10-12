# Code layout

Where each [unit](rust_units.md) and each piece of
[shared data](rust_shared_data.md) lives in the source:
the file tree, then a map from unit to module and from data item to
its path and type.<br>
Status: matches the declared code, bodies pending;
`forwarder.rs` arrives with phase 3.

Three rules shape it:

-   One module per unit, named for the unit.
-   One owning struct per peripheral, whose constructor does the
    set-once configuration and whose methods are the only register
    access from thread-mode code.
    A handler has no `self`, so the functions it calls are associated
    functions in a second `impl` block, the handler side,
    visible only inside `led`.
-   Shared data is a static in its writer's module, with its row's
    writer, readers, mechanism, and invariant as its doc comment.
    A static a DMA channel touches lives with that channel's setup
    instead, since the setup owns its address: the held word is in
    `wrap.rs`, though `PwmSlices` writes it.

Module docs carry the per-module overview and link back here;
the cross-cutting views stay on these pages, since `cargo doc` renders
items and the module tree but can't aggregate them.
Build the reference with `cargo doc --no-deps --document-private-items`,
as nearly everything in a binary crate is private.

## File tree

Two crates: `tlt-fake-core`, pure logic that builds and tests on the
host, and the `tlt-fake-computer` binary, everything that touches
Embassy or a register.

-   `core/src/`
    -   `lib.rs`: the module tree and re-exports.
    -   `time.rs`: `Micros32`, the timer's low word with
        rollover-safe comparison as its only comparison; `Span32`,
        the span between two of them, bounded to a minute; and
        `BoundedUs`, a span with its range in the type, for the build
        parameters.
    -   `params.rs`: build parameters, parsed and range-checked at
        compile time.
    -   `cdc.rs`: the CDC line scanner for `device_message_us`.
    -   `status.rs`: `Status`, a `Link` per interface and the boot
        flash, and the `Color` it derives by the spec's priority rule.
    -   `usb.rs`: `Link`, one interface's lifecycle, waiting, open, or
        failed, and the log name each `Outcome` earns, with
        `Interface`.
    -   `led.rs`: the LED path's logic modules.
    -   `led/`
        -   `press.rs`: `Key`, `Keypress`, `UsbReport`, the report
            decode, eight bytes to `Option<Key>`, and `PriorKey`,
            Arrival's new-press rule with the key it holds between
            reports.
        -   `tick.rs`: the decision, from arrival, stamp, and counters
            to Next, After, or Late.
        -   `scribe.rs`: `Scribe`, the waiting presses and the rules
            that give each press its `Line`: `press`,
            `replaced_press`, or `late_press`.
-   `src/`
    -   `main.rs`: init, priorities, the interrupt binding, taking the
        peripherals, starting the LED path, spawning the tasks, the boot
        lines, the system check in a debug build, then the end of the
        boot flash.
    -   `led.rs`: the path's crate-facing face: the module tree,
        the re-exports, `LedPath`, which takes the path's
        peripherals and starts it in order, and the two cells that
        park the slices and Wrap for the program.
    -   `led/`
        -   `clock.rs`: `now()`, the timer's low word, and the crossings
            from `Micros32` and `Span32` to `Instant` and `Duration`.
        -   `pwm_slices.rs`: `PwmSlices`, both slices' configuration,
            alignment, and synchronous start.
        -   `wrap.rs`: `Wrap`, the two DMA channels, with the wrap
            stamp and the held word.
        -   `arrival.rs`: the `Arrival` handler, with the Keypress
            channel.
        -   `scribe.rs`: the `scribe` task.
        -   `sys_check.rs`: the system check, debug builds only:
            `run` and the results line.
        -   `sys_check/`
            -   `state.rs`: `PathState`, the bracket's start and end
                lines, and where Arrival's handler landed.
            -   `rig.rs`: `Rig`, what the checks are run with: the
                slices and the cycle counter, with the waits to a
                counter phase or past a wrap, the synthetic press, and
                the timed spins from RAM as its methods.
            -   `slices.rs`: checks 1 to 4, the slices and DMA, with
                check 6's send.
            -   `scribe_seam.rs`: check 5, the seam with `core`'s
                `Scribe`.
    -   `status_led.rs`: `STATUS`, the one `Status`, which `main` and
        the bus task change, and the `status_led` task, which owns the
        NeoPixel and writes it when the color changes.
    -   `usb.rs`: the host's crate-facing face: the module tree, the
        bus handle's type, `Device`, the enumerated tester holding its
        address until the detach drops it, and the wait that leaves an
        open to its deadline.
    -   `usb/`
        -   `bus.rs`: the `bus` task, a `select` over the bus event and
            the device work, with each open under its connect timeout
            as a deadline from the attach and each outcome reported to
            `STATUS`; the `usb_attach` and `usb_detach` lines.
        -   `hid.rs`: opening the HID interface with `HidHost`, setting
            the boot protocol and the idle rate, and `poll`, which keeps
            its interrupt endpoint read and so re-armed.
        -   `cdc.rs`: opening the CDC interface with `CdcAcmHost` and
            setting DTR.
    -   `forwarder.rs`: the `forwarder` task, CDC to UART by DMA.

## Units to modules

```{list-table}
:header-rows: 1
:widths: 22 30 48

* - Unit
  - Module
  - Entry
* - [Arrival]{.hid}
  - `led::arrival`
  - `struct Arrival`, the `Handler<USBCTRL_IRQ>` impl;
    `tick::Planner::plan` from `core` does the deciding.
* - USB host driver handler
  - `main`
  - `embassy_rp::usb::host::InterruptHandler<USB>`,
    second in the `bind_interrupts!` list.
* - Time driver handler
  - none
  - `embassy-rp`'s, bound by its `time-driver` feature.
* - Executor
  - `main`
  - `embassy_rp::executor::Executor`, through `#[embassy_executor::main]`.
* - [Scribe]{.scribe}
  - `led::scribe`
  - `async fn scribe`, with `core::led::scribe::Scribe` as its state,
    through `observe`, `next_tick`, and `tick_passed`.
* - [Forwarder]{.cdc}
  - `forwarder`
  - `async fn forwarder`, with `core::cdc::Scanner` as its state.
* - Host bus task
  - `usb::bus`
  - `async fn bus`, calling `usb::hid::open` and `usb::cdc::open`
    under their deadlines, reporting each `Outcome` to `STATUS`, then
    `usb::hid::poll` until the detach.
* - Status LED task
  - `status_led`
  - `async fn status_led`, awaiting `STATUS`'s color and writing it.
* - Timer
  - `core::time`
  - Hardware; `Micros32` and `Span32` are its value types,
    `led::clock::now()` its read.
* - USB controller
  - none
  - Hardware, driven by the host driver.
* - PWM slices, LED and timestamp
  - `led::pwm_slices`
  - `struct PwmSlices`, owning both `Pwm` objects.
* - [Wrap]{.led}
  - `led::wrap`
  - `struct Wrap`, owning both DMA channels.
* - UART0 with DMA
  - `forwarder`
  - `Uart<'static, Async>`, owned by the task.
* - RTT buffer
  - none
  - `defmt-rtt`, linked from `main`.
* - Status RGB LED
  - `status_led`
  - `struct StatusLed`, the NeoPixel breakout on GP16,
    through a PIO state machine and a DMA channel, owned by the task.
* - System check
  - `led::sys_check`
  - `async fn run(&slices, &wrap)`, awaited from `main` after Scribe
    is spawned and before USB starts.
```

## Data to paths

```{list-table}
:header-rows: 1
:widths: 22 36 42

* - Item
  - Where
  - Type or accessor
* - Wrap stamp (Current)
  - `led::wrap::WRAP_STAMP`
  - `wrap::WrapStamp`, with `load()` its only access;
    DMA is the writer.
* - Compare register (Next)
  - `led::pwm_slices`
  - `PwmSlices::commit(plan, key)`, the write path;
    `PwmSlices::next_is(key)` reads it back, `LedRest::rest()` is the
    detach write, through the handle `start` hands out.
* - Held word (After)
  - `led::wrap::HELD_WORD`
  - `wrap::HeldWord`, with `store(key)` its only access;
    DMA is the reader.
* - Slice counter
  - `led::pwm_slices`
  - `PwmSlices::counter()` for [Arrival]{.hid};
    `PwmSlices::led_counter()` and `PwmSlices::stamp_counter()` for the boot
    check.
* - LED pin level
  - `led::pwm_slices`
  - `PwmSlices::pin_is_high()`.
* - Keypress channel
  - `led::arrival::KEYPRESSES`
  - `Channel<CriticalSectionRawMutex, Keypress, KEYPRESS_DEPTH>`.
* - Prior key
  - `core::led::press`
  - `PriorKey`, in a static local to `Arrival::on_report`,
    with `new_press(now)` its only access.
    `AtomicU8` inside, so it needs no critical section.
* - `BUFF_STATUS` HID bit
  - `led::arrival`
  - `Arrival::pending_report()`, which checks the bit before the read below;
    `Arrival::HID_INT_EP` and its mask sit beside it.
* - HID IN endpoint buffer
  - `led::arrival`
  - `Arrival::pending_report()`, eight bytes from the slot's buffer address,
    or `None` when the bit is clear.
* - USB frame number
  - `led::arrival`
  - `Arrival::on_report` reads `SOF_RD`,
    carried in `Keypress`.
* - CDC IN endpoint buffer
  - `usb::cdc`
  - Through `CdcAcmHost`; [Forwarder]{.cdc} awaits its read.
* - Timer low word
  - `led::clock`
  - `clock::now()`, a `Micros32` from `TIMERAWL`.
* - Status
  - `status_led::STATUS`
  - `status_led::StatusCell`, with `observe(interface, outcome)` and
    `boot_flash_done()` its only writes and `changed()` the task's
    await; `core::status::Status` inside.
* - UART transmit
  - `forwarder`
  - The `Uart`'s DMA write, awaited.
* - RTT buffer
  - none
  - `defmt-rtt`'s static.
* - Build parameters
  - `core::params`
  - `const` items, one per parameter: `core::time`'s
    `BoundedUs<MIN, MAX>` for the interval and delay, with the range in
    the type, and `Background`.
* - Interrupt priorities
  - `main`
  - `fn set_priorities()`.
* - Slice configuration
  - `led::pwm_slices`
  - `PwmSlices::new(led_slice, stamp_slice, pin)`.
* - [Wrap]{.led} channel setup
  - `led::wrap`
  - `Wrap::new(plan_ch, stamp_ch, &slices)`, any two channels,
    after the slices are running.
* - HID interrupt slot
  - `led::arrival`
  - `Arrival::HID_INT_EP`, an associated const, 1: the one interrupt
    pipe the fake opens, allocated in `usb::hid::open`.
```
