# Readme: Library code

This `lib/` holds the core of the firmware.

`lib/tlt_common` is most of the code and is complied for both
    Arduino microcontrollers and for the host development/test machine.
Includes from it can pull from the below two, controlled by `platforio.ini`.

`tlt_arduino` and `tlt_host` are compiled just for the Arduino or host
    machines.

For files included from either of `tlt_arduino` or `tlt_host`,
where the file comes from is determined by current environment set in
`platformio.ini`, not the including source file.

## Dual Arduino and Native implementations

The microcontroller vs test-host machine differences are limited to a few files
    with two implementations, one for Arduino and one for the
    testing host machine.

-   Fully split between `tlt_arduino` and `tlt_host`
    -   `board/board` for mostly the Serial and Keyboard outputs.
-   In `tlt_common` but with `#ifdef`s within the `.cpp`
    -   For different back ends
        -   `board/log`
        -   `pal/rgb_led`
        -   `system/free_memory`
    -   For different locations of the TinyUSB key code defining include file
        -   `pattern/key`
        -   `pattern/pattern_list`


## Memory use

A rough sketch of the used memory is:

-   AB transition data
    -   sample_array: 7,200 bytes  (600 * 3 * 4)
-
