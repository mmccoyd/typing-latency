# Readme: Library code

`lib/` splits code based on its machine dependences,
    to make host and device based testing easier.
The below compile as separate libraries, to be used by `src/`.

-   tlt_common
    -   Can run on either arduino or host,
        or has simple include guards to achieve that.
    -   Includes from it can pull from the other two,
        controlled by `platforio.ini`.

-   tlt_arduino
    -   Arduino specific code
    -   That would be messy to split with `#ifdef`'s if in tlt_common.
-   tlt_host
    -   A version of tlt_arduino that can build on the host development machine,
        often just a fake.

For files included from either of tlt_arduino or tlt_host,
which of the two the file comes form is determined by the`platformio.ini`,
not the including source file.
