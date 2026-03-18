# Firmware for the tester microcontroller

This outlines building and using the firmware as is,
    with the configuration changes to match a new microcontroller board.

-   The `.ino` file has the pin setting that need to be updated
    for your microprocessor board and how you wire it to sensor and button.
-   Most people likely don't need to change the code in `src/`
    or even most of the `.ino` file.
    The internals of `src` are covered in [readme_dev](./readme_dev).




### Example board configurations

`config.h` has a some example pin configurations for suitable boards.

### Libraries and C++ version used

-   [ArduinoLog](https://github.com/thijse/Arduino-Log)
    to log errors over the serial port and for debugging.
-   [AUnit](https://github.com/bxparks/AUnit)
    for unit testing. The tests in typing_latency/test/
    are run on the microcontroller with results visible in the
    serial console.
-   [Bounce2](https://github.com/thomasfredericks/Bounce2)
    to simplify reading the buttons.
-   [Adafruit TinyUSB](https://github.com/adafruit/Adafruit_TinyUSB_Arduino)

We've used C++17 as the arduino-pico core defaults to that.

### Monitoring
