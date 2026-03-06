# Platform abstraction layer

Platform abstraction layer to run on development host for testing or on Arduino for use.

Functions backed by Arduino or third party APIs.


Of the platform specific interactions

The generic C++ part of the tester code interacts with the hardware to

-   type, using USB HID
-   measure brightness
-   get the time
-   wait
-   send test data, using USB CDC Serial
-   print, using UART
-   log, via ArduinoLog

In replicating those for unit testing,
the last two, UART and log,
can be do nothing implementations.


## CDC, plus UART and Print

Of these:

-   Adafruit_USDB_CDC needs to be replicated as it sends results to the host.
    We create a do nothing class, used as a global.
    Specific tests can replace this.
-   Print serves as a base reference for it.
-   SerialUART can be a do nothing implementation as it is just used for
    debug prints.
    It is passed as Pr* to ArduinoLog.begin() or used as a global.

In Arduino they appear in this hierarchy:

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



In Pico-core as:

-   Adafruit_USBD_Interface
    -   just provides a descriptor id

-   Adafruit_USBD_CDC
    -   parents Stream, Adafruit_USBD_Interface
    -   instance SerialTinyUSB, aka Serial, as global

-   SerialUART
    -   parent HardwareSerial
    -   implements write(), operator bool()
    -   instance Serial1 as global

## Keyboard

-   USB Keyboard: to via Adafruit tiny usb
    Adafruit_TinyUSB
    class/hid/hid
-   Sensor: from pin and ADC
    Arduino
-   time and delay
    Arduino







## Serial printing

Printing to UART happens two ways:
Log from ArdunioLog
and Print from Arduino.

### Log from ArduinoLog for UART debug info

The native build don't need a real Log instance,
just one that compiles.
Log is created only in board.SetUp()
and we use only a few of ArduinoLog's methods.

Under Arduino,
Log is created as normal as an instance of ArduinoLog Logger,
by `ArduinoLog.h` and `.cpp`.
The ArduinoLog library is listed as a dependency for our
Arduino build environments.

Under host,
we define a LoggerDoNothing with the methods we need,
and instantiate an instance as Log.
Defined in `tlt_host_arduino/ArduinoLog.h` and `.cpp`.
Our custom `tlt_host_arduino` is listed as a dependency for our
host build environment.

### Print for UART and USB Serial

The native build needs a working Print,
for use as USB Serial to report brightness data to the host.

Under Arduino,
we pass the Arduino USB Serial and UART Serial1,
which use subclasses of Print.

Under host,
we create the root Print virtual class,
a default UsbPrintNothing subclass,
and as needed UsbPrintChecker test case subclasses.

### Serial USB

Serial, USB Serial, is exposed as a global by Adafruit
in Adafruit_USBD_CDC.h

### Serial1 UART

Serial1, UART0, is exposed as a global by Arduino in SerialUART.h.

The tester references it in:

-   board: Serial1.begin(baud) and Log.begin(&Serial1)
-   typing_latency_tester: RunHardwareMetrics(sensor, Serial1)
-   other places at times for debugging.

Native covers these uses with a do nothing SerialUART and Serial1
in `tlt_host_arduino/src/SerialUART.h`.

##


## Isolated library uses

-   Adafruit_NeoPixel is only used in pal/rgb_led and is ifdef guarded.

-   The button library Bounce2 is used by the thin main application
    `src/main.cpp`.
