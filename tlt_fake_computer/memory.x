/* RP2040 memory layout for the Pimoroni Tiny 2040, read by cortex-m-rt's link.x */

MEMORY {
    /* Second-stage bootloader: the boot ROM loads these 256 bytes
       to set up the QSPI flash before jumping to FLASH */
    BOOT2 : ORIGIN = 0x10000000, LENGTH = 0x100

    /* The Tiny 2040 ships in 2 MB and 8 MB flash variants,
       and the project docs don't pin one, so this assumes 8 MB.
       On a 2 MB board, an image past 2 MB would link but not fit. */
    FLASH : ORIGIN = 0x10000100, LENGTH = 8192K - 0x100

    /* All six SRAM banks as one striped block, as Embassy's rp examples do */
    RAM   : ORIGIN = 0x20000000, LENGTH = 264K
}
