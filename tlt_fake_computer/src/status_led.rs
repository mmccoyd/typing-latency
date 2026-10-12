//! The status LED: the status static any unit reports to, and the task that
//! writes the `NeoPixel` when the color changes.
//!
//! [`STATUS`] is the one copy of `core`'s `Status`, behind a critical
//! section, per its row in `docs/10_internals/rust_shared_data.md`:
//! `main` ends the boot flash, the bus task reports each interface's
//! outcomes, and the task here is the one reader of the color, woken by a
//! `Signal`. No reporter waits on the PIO.
//! The spec is the Status LED and Booting sections of
//! `docs/09_reference/system.md`; the part and driver facts are in
//! `docs/10_internals/background.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::cell::Cell;

use embassy_rp::Peri;
use embassy_rp::peripherals::{DMA_CH2, PIN_16, PIO0};
use embassy_rp::pio::{Common, Pio};
use embassy_rp::pio_programs::ws2812::{Grb, PioWs2812, PioWs2812Program};
use embassy_sync::blocking_mutex::Mutex;
use embassy_sync::blocking_mutex::raw::CriticalSectionRawMutex;
use embassy_sync::signal::Signal;
use embassy_time::Duration;
use smart_leds_trait::RGB8;
use tlt_fake_core::status::{Color, Status};
use tlt_fake_core::usb::{Interface, Outcome};

/// How long the status LED shows green at power on.
pub(crate) const BOOT_FLASH: Duration = Duration::from_millis(500);

/// The status, with its color signaled on every change.
///
/// Writers: `main`, ending the boot flash, and the bus task, reporting
/// outcomes. Reader: the `status_led` task, which awaits the color.
pub(crate) static STATUS: StatusCell = StatusCell::new();

/// The shared `Status`: a change under a critical section, then the color
/// signaled.
pub(crate) struct StatusCell {
    /// The state; a `Cell` under the mutex, since `Status` is `Copy`.
    status: Mutex<CriticalSectionRawMutex, Cell<Status>>,
    /// The color after the latest change, for the task to await.
    color: Signal<CriticalSectionRawMutex, Color>,
}

impl StatusCell {
    /// Booting, with both interfaces waiting.
    const fn new() -> Self {
        Self {
            status: Mutex::new(Cell::new(Status::new())),
            color: Signal::new(),
        }
    }

    /// Reports what happened to an interface; returns the log event's name,
    /// if the spec logs one.
    #[expect(dead_code, reason = "the bus task reports outcomes in phase 2")]
    pub(crate) fn observe(&self, interface: Interface, outcome: Outcome) -> Option<&'static str> {
        self.update(|status| status.observe(interface, outcome))
    }

    /// Ends the boot flash.
    pub(crate) fn boot_flash_done(&self) {
        self.update(Status::boot_flash_done);
    }

    /// The color now, for the task's first write.
    fn color(&self) -> Color {
        self.status.lock(|cell| cell.get().color())
    }

    /// The color after the next change, or the latest one not yet taken.
    async fn changed(&self) -> Color {
        self.color.wait().await
    }

    /// Applies a change under the critical section, then signals the color
    /// after it.
    fn update<R>(&self, change: impl FnOnce(&mut Status) -> R) -> R {
        let (result, color) = self.status.lock(|cell| {
            let mut status = cell.get();
            let result = change(&mut status);
            cell.set(status);
            (result, status.color())
        });
        self.color.signal(color);
        result
    }
}

/// The `NeoPixel` breakout on GP16, through PIO0's state machine 0 and a DMA
/// channel.
struct StatusLed {
    /// The PIO block's shared half, kept alive with the state machine, since
    /// dropping it releases the block.
    _common: Common<'static, PIO0>,
    /// The driver: one WS2812B, bytes in GRB order.
    pixel: PioWs2812<'static, PIO0, 0, Grb>,
}

impl StatusLed {
    /// Loads the WS2812 program and binds the state machine to the pin.
    fn new(
        pio: Peri<'static, PIO0>,
        pin: Peri<'static, PIN_16>,
        dma: Peri<'static, DMA_CH2>,
    ) -> Self {
        let Pio {
            mut common, sm0, ..
        } = Pio::new(pio, crate::Irqs);
        let program = PioWs2812Program::new(&mut common);
        let pixel = PioWs2812::new(&mut common, sm0, pin, dma, crate::Irqs, &program);
        Self {
            _common: common,
            pixel,
        }
    }

    /// Writes one color to the pixel; returns after the driver's reset gap.
    async fn show(&mut self, color: Color) {
        self.pixel.write_slice(&[Self::rgb(color)]).await;
    }

    /// The spec's value for each color, `system.md`'s Status LED list.
    const fn rgb(color: Color) -> RGB8 {
        match color {
            Color::Red => RGB8::new(0xFF, 0x00, 0x00),
            Color::Blue => RGB8::new(0x00, 0x00, 0xFF),
            Color::Green => RGB8::new(0x00, 0xFF, 0x00),
            Color::Off => RGB8::new(0x00, 0x00, 0x00),
        }
    }
}

/// Writes the `NeoPixel` each time the status color changes.
///
/// Shows the color at spawn, the boot green, then follows the signal.
#[embassy_executor::task]
pub(crate) async fn status_led(
    pio: Peri<'static, PIO0>,
    pin: Peri<'static, PIN_16>,
    dma: Peri<'static, DMA_CH2>,
) {
    let mut led = StatusLed::new(pio, pin, dma);
    // The pixel is dark at power on, so the first color always writes
    let mut shown = Color::Off;
    let mut color = STATUS.color();
    loop {
        if color != shown {
            led.show(color).await;
            shown = color;
        }
        color = STATUS.changed().await;
    }
}
