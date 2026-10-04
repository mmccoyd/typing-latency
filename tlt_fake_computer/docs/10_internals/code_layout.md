# Code layout

Where each [unit](rust_units.md) and each piece of
[shared data](rust_shared_data.md) lives in the source:
the file tree, then a map from unit to module and from data item to
its path and type.<br>
Status: the target layout, written 2026-10-02. The `core` files and
`led/` exist as stubs since the same day, with their types, constants,
and register accessors in place and `todo!()` where a body is due;
`usb/` and `forwarder.rs` arrive with phases 2 and 3.

Three rules shape it:

-   One module per unit, named for the unit.
-   One owning struct per peripheral, whose constructor does the
    set-once configuration and whose methods are the only register
    access.
-   Shared data is a static in its writer's module, with its row's
    writer, readers, mechanism, and invariant as its doc comment.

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
    -   `lib.rs`: re-exports.
    -   `params.rs`: build parameters, parsed and range-checked at
        compile time.
    -   `time.rs`: `Micros`, the timer's low word with wrap-safe
        comparison as its only comparison.
    -   `press.rs`: `Key`, `Keypress`, `UsbReport`, the report decode,
        eight bytes to `Option<Key>`, and Arrival's new-press rule.
    -   `tick.rs`: the decision, from arrival, stamp, and counters to
        Next, After, or Late.
    -   `scribe.rs`: the `replaced_press` derivation
        as a pure state machine.
    -   `pre_start.rs`: the CDC line scanner for `device_message_us`.
-   `src/`
    -   `main.rs`: init, priorities, the interrupt binding, taking the
        peripherals, spawning the tasks.
    -   `led/`
        -   `mod.rs`: `LedPath`, which owns the slices and channels, and
            the path's statics.
        -   `slice.rs`: `LedSlice`, both slices' configuration,
            alignment, and synchronous start.
        -   `wrap.rs`: `Wrap`, the two DMA channels.
        -   `arrival.rs`: the `Arrival` handler.
        -   `scribe.rs`: the `scribe` task.
        -   `boot_check.rs`: `sys_check`, debug builds only.
    -   `usb/`
        -   `bus.rs`: the `bus` task, a `select` over the bus event and
            the device work.
        -   `hid.rs`: opening the HID interface with `KbdHandler`.
        -   `cdc.rs`: opening the CDC interface with `CdcAcmHost` and
            setting DTR.
        -   `lifecycle.rs`: the connect timers and the on-board LED.
            Tentative, pending phase 2's split decision.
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
    `tick::plan` from `core` does the deciding.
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
  - `async fn scribe`, with `core::scribe::Scribe` as its state.
* - [Forwarder]{.cdc}
  - `forwarder`
  - `async fn forwarder`, with `core::pre_start::Scanner` as its state.
* - Host bus task
  - `usb::bus`
  - `async fn bus`, calling `usb::hid::open` and `usb::cdc::open`.
* - Lifecycle timers
  - `usb::lifecycle`
  - `async fn lifecycle`, or a `select` arm in `bus`; phase 2 decides.
* - Timer
  - `core::time`
  - Hardware; `Micros` is its value type, `LedPath::now()` its read.
* - USB controller
  - none
  - Hardware, driven by the host driver.
* - PWM slices, LED and twin
  - `led::slice`
  - `struct LedSlice`, owning both `Pwm` objects.
* - [Wrap]{.led}
  - `led::wrap`
  - `struct Wrap`, owning both DMA channels.
* - UART0 with DMA
  - `forwarder`
  - `Uart<'static, Async>`, owned by the task.
* - RTT buffer
  - none
  - `defmt-rtt`, linked from `main`.
* - On-board RGB LED
  - `usb::lifecycle`
  - `struct Onboard`, three PWM channels on GP18 to GP20.
* - Boot check
  - `led::boot_check`
  - `fn run`, called from `main` before the executor starts.
```

## Data to paths

```{list-table}
:header-rows: 1
:widths: 22 36 42

* - Item
  - Where
  - Type or accessor
* - Wrap stamp (Now)
  - `led::WRAP_STAMP`
  - `AtomicU32`, Relaxed loads; DMA is the writer.
* - Compare register (Next)
  - `led::slice`
  - `LedSlice::write_compare(word)`, `LedSlice::read_compare()`.
* - Held word (After)
  - `led::HELD_WORD`
  - `AtomicU32`, Relaxed stores; DMA is the reader.
* - Slice counter
  - `led::slice`
  - `LedSlice::counter()`, `LedSlice::twin_counter()`.
* - LED pin level
  - `led::slice`
  - `LedSlice::pin_level()`.
* - Keypress channel
  - `led::KEYPRESSES`
  - `Channel<CriticalSectionRawMutex, Keypress, 8>`.
* - Prior key
  - `led::arrival`
  - Tentative: a static only the handler touches,
    an `AtomicU8` so it needs no critical section.
* - `BUFF_STATUS` HID bit
  - `led::arrival`
  - `fn hid_report_ready()`, with `HID_INT_EP` and its mask beside it.
* - HID IN endpoint buffer
  - `led::arrival`
  - `fn read_report()`, eight bytes from the slot's buffer address.
* - CDC IN endpoint buffer
  - `usb::cdc`
  - Through `CdcAcmHost`; [Forwarder]{.cdc} awaits its read.
* - Timer low word
  - `led`
  - `LedPath::now()`, a `Micros` from `TIMERAWL`.
* - HID and CDC interface state
  - `usb::bus`
  - Locals of the task, reported by `Signal`; tentative.
* - UART transmit
  - `forwarder`
  - The `Uart`'s DMA write, awaited.
* - RTT buffer
  - none
  - `defmt-rtt`'s static.
* - Build parameters
  - `core::params`
  - `const` items, one per parameter: `BoundedUs<MIN, MAX>` for the
    interval and delay, with the range in the type, and `Background`.
* - Interrupt priorities
  - `main`
  - `fn set_priorities()`.
* - Slice configuration
  - `led::slice`
  - `LedSlice::new(led_slice, twin_slice, pin)`.
* - [Wrap]{.led} channel setup
  - `led::wrap`
  - `Wrap::new(copy_ch, stamp_ch)`.
* - HID interrupt slot
  - `led::arrival`
  - `const HID_INT_EP: usize = 1`.
```
