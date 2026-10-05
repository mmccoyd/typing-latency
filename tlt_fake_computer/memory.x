/* RP2350 memory layout for the Pico 2 and Pico 2 W, read by cortex-m-rt's link.x.
   From Embassy's examples/rp235x/memory.x at the pinned commit. */

MEMORY {
    /* Both boards carry 4 MB of flash.
       There's no BOOT2 region: the boot ROM finds the image by the
       block placed after the vector table, below. */
    FLASH : ORIGIN = 0x10000000, LENGTH = 4096K

    /* SRAM banks 0 to 7 as one striped block */
    RAM   : ORIGIN = 0x20000000, LENGTH = 512K

    /* Banks 8 and 9 map directly, 4 KB each. Unused here. */
    SRAM8 : ORIGIN = 0x20080000, LENGTH = 4K
    SRAM9 : ORIGIN = 0x20081000, LENGTH = 4K
}

SECTIONS {
    /* The image definition block, which embassy-rp emits.
       After .vector_table, so it's in the first 4 KB of flash,
       where the boot ROM and picotool look for it. */
    .start_block : ALIGN(4)
    {
        __start_block_addr = .;
        KEEP(*(.start_block));
        KEEP(*(.boot_info));
    } > FLASH

} INSERT AFTER .vector_table;

/* .text starts after the image definition block */
_stext = ADDR(.start_block) + SIZEOF(.start_block);

SECTIONS {
    /* picotool's binary-info entries, pointed to from the block above.
       Empty unless embassy-rp's binary-info feature is on. */
    .bi_entries : ALIGN(4)
    {
        __bi_entries_start = .;
        KEEP(*(.bi_entries));
        . = ALIGN(4);
        __bi_entries_end = .;
    } > FLASH
} INSERT AFTER .text;

SECTIONS {
    /* The closing block, after everything else, so it can hold a signature */
    .end_block : ALIGN(4)
    {
        __end_block_addr = .;
        KEEP(*(.end_block));
    } > FLASH

} INSERT AFTER .uninit;

PROVIDE(start_to_end = __end_block_addr - __start_block_addr);
PROVIDE(end_to_start = __start_block_addr - __end_block_addr);
