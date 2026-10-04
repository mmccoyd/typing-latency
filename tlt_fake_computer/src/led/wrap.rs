//! Wrap: the two DMA channels that run at each wrap with no code.
//!
//! The copy of the held word into the compare register, and the stamp of
//! `TIMERAWL` into the wrap stamp.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the setup that uses them.
#![expect(dead_code)]

use embassy_rp::Peri;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1};

/// The copy channel: DMA channel 0, paced by the LED slice's wrap DREQ.
pub const COPY_CH: usize = 0;

/// The stamp channel: DMA channel 1, paced by the twin slice's wrap DREQ.
pub const STAMP_CH: usize = 1;

/// The two channels, set up once.
///
/// Fixed addresses, a full-range transfer count, and their interrupts off.
pub struct Wrap {
    copy: Peri<'static, DMA_CH0>,
    stamp: Peri<'static, DMA_CH1>,
}

impl Wrap {
    /// Arms both channels on their slices' wrap DREQs.
    pub fn new(_copy: Peri<'static, DMA_CH0>, _stamp: Peri<'static, DMA_CH1>) -> Self {
        todo!("DMA channel setup, phase 1 second half")
    }
}
