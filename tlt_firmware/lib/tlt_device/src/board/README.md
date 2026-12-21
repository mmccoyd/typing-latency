# Arduino backed PAL

The Arduino-backed instantiation of our PAL.

Functions backed by Arduino or third-party APIs.

## CDC, plus UART and Print

Print serves as a base reference for outputs.
It's passed as Print* to ArduinoLog.begin() or used as a global.

The Arduino hierarchy is:

-   Print
    -   Base class
    -   print, println, printf
    -   virtual availableForWrite, write, flush
    -   ArduinoLog takes as its init argument

-   Stream
    -   parent Print
    -   Base for character based streams
    -   Reading methods: available, read and find
    -   doesn't override the write or flush methods

-   HardwareSerial
    -   parent Stream
    -   begin(baud), available(), flush(), write(), operator bool()

In Pico-core the hierarchy is:

-   Adafruit_USBD_Interface
    -   just provides a descriptor id

-   Adafruit_USBD_CDC
    -   parents Stream, Adafruit_USBD_Interface
    -   instance SerialTinyUSB, an alias for Serial, as global

-   SerialUART
    -   parent HardwareSerial
    -   implements write(), operator bool()
    -   instance Serial1 as global

## Keyboard, sensor, clock

-   USB keyboard: through Adafruit TinyUSB
    Adafruit_TinyUSB
    class/hid/hid
-   Sensor: `CopyReads` from `adc/`
    pico-sdk ADC and DMA, see `../adc/README.md`
-   time and delay
    Arduino

