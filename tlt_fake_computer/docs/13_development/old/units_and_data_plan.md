# Units and shared data plan

The next design step after the [PWM plan](../../10_internals/rust_pwm_plan.md):
list the firmware's units, write down every piece of data they share,
derive the interrupt priorities from that,
and prove the sharing mechanisms compile before any handler body is written.
The first cut of both tables is on
[Units](../../10_internals/rust_units.md) and
[Shared data](../../10_internals/rust_shared_data.md).
Status: scratch, written 2026-10-01.

## Order

Data first, then priorities.
Each shared item has a writer and readers,
and whether the writer can be interrupted mid-write by a reader,
or the reverse,
sets both the mechanism and the relative priority.
The wrap-above-USB ordering in the PWM plan came from that question on
the held word, so the priority table is derived from the data table,
not chosen on its own.

## Units

A list of every unit on the chip, not only the LED path,
because every thread-mode task shares the executor,
and the critical sections it takes are the only way thread-mode code
reaches the press path.

For each unit:

-   Context: interrupt handler, thread-mode task, or hardware.
-   What wakes it.
-   Longest critical section it takes,
    so the arrival handler's start jitter is a sum that can be read
    rather than an estimate.

Expected entries: the arrival handler, the wrap handler,
the bookkeeping task, the host bus task, the CDC forwarder,
the UART writer, the lifecycle timers, the on-board LED,
the PWM slice, and the USB controller.

## Shared data

A separate page, one row per shared item:

-   Item.
-   Writer.
-   Readers.
-   What a read means, for example "the register is the coming tick's
    plan."
-   Mechanism, one of four: owned by one unit so nothing is shared,
    atomic load and store, written under a critical section, or a
    channel.
-   The invariant that keeps it consistent, such as "a stale held word
    repeats the current level and never makes an edge."

Hardware registers are rows in the same table.
The PWM slice's compare register, counter, and configuration,
the USB endpoint buffer, and the UART each have an owner after init.
The compare register is the one to settle:
the driver configures it, then the handlers write it through the PAC,
and thread-mode code never calls `set_config` again.

The M0+ has atomic load and store but no compare-and-swap,
so any item needing read-modify-write goes under a critical section.

## Priorities

Derived from the data table.
Four levels are available, P0 the most urgent,
and everything starts at P0 after reset,
so each interrupt is placed explicitly.
Expected: P0 wrap, P1 USB, P2 an interrupt executor if one appears,
P3 the timer, UART, and DMA.

## Proving it on the scratch pad

Once the tables exist,
the firmware package gets the declarations and nothing else:
the statics, the channel and record types,
the `bind_interrupts!` block with empty handlers,
and the priority settings.
`cargo check` and rust-analyzer then confirm each mechanism column
against Embassy's real types at the pinned revision,
before any handler body is written and without flashing.
