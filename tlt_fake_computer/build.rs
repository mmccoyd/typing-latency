//! Build script: puts `memory.x` on the linker path and adds the link scripts.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use std::env;
use std::fs::File;
use std::io::Write;
use std::path::PathBuf;

fn main() {
    // The linker searches only the invoking directory by default,
    // which in a workspace isn't reliably this crate's root,
    // so copy memory.x into OUT_DIR and search there.
    let out = &PathBuf::from(env::var_os("OUT_DIR").expect("Cargo sets OUT_DIR for build scripts"));
    File::create(out.join("memory.x"))
        .and_then(|mut f| f.write_all(include_bytes!("memory.x")))
        .expect("write memory.x's compiled-in bytes to OUT_DIR, which Cargo creates");
    println!("cargo:rustc-link-search={}", out.display());

    // Re-run only when the memory layout changes,
    // rather than on every file change in the package
    println!("cargo:rerun-if-changed=memory.x");

    // Skip page alignment of sections, which would pad the flash image
    println!("cargo:rustc-link-arg-bins=--nmagic");
    // cortex-m-rt's vector table and section layout, which includes memory.x
    println!("cargo:rustc-link-arg-bins=-Tlink.x");
    // embassy-rp's placement of BOOT2 and the RP2040 boot sections
    println!("cargo:rustc-link-arg-bins=-Tlink-rp.x");
    // defmt's interned-string sections for host-side log decoding
    println!("cargo:rustc-link-arg-bins=-Tdefmt.x");
}
