---
myst:
  html_meta:
    "description": "The main parts the latency tester needs are a visible-light sensor, a resistor, and an RP2040/RP2350 microcontroller board."
---

# Collect parts


```{image} /_static/parts/parts_pre.jpeg
---
width: 500px
align: center
class: dark-light
alt: >-
  The parts from the parts list below, with the core parts at the top of
  the image.
---
```

Only a few key parts and some wires are needed.
Above and below are the parts to build the recommended no-solder
setup.

This build uses the [Pimoroni Tiny 2350] for its
buttons, size, low-noise power supply, and no-solder availability.
For others, see <project:microcontrollers/index.md>.

Almost any visible-light phototransistor should work fine.
A cylindrical one is handy when fitting the light shield around it.

Adafruit stocks all the parts except for the
pre-soldered variant of the Tiny 2350.
For the pre-soldered Tiny 2350, the shop options are Pimoroni and PiShop.
If you want a one-shop no-solder order,
Adafruit does have the pre-soldered Pi Pico 2,
though that needs a half-size breadboard.
For the other parts, similar versions can be had at various other shops such as
SparkFun, DigiKey, Mouser, and Amazon.

Using colored wires in your build helps to keep straight the connections
for power (red), signal (green), and ground (black).

## Parts

The core parts

| Part              | Type                           | Num | Cost | Shop                    |
| ---               | ---                            | ---:| ---: | ---                     |
| Light shield      | Heat shrink 1/4" <br>(optionally also 3/16", 3/32")<br>or some tape |   1 | \$0–\$5 | [Adafruit: pack][Adafruit: heat shrink] |
| Light sensor      | Phototransistor                |   1 |  \$1 | [Adafruit: sensor HW5P-1]       |
| Resistor          | 47 kΩ                          |   1 |  \$1 | [Adafruit][Adafruit: resistor] |
| Microcontroller   | Pimoroni Tiny 2350             |   1 | \$12 | Pre-soldered: [Pimoroni][Pimoroni Tiny 2350], [PiShop]<br> Requires soldering: [Adafruit][Adafruit: Tiny 2350] |
|                   |                                |     | \$14–\$19 | Total before tax and shipping |
| USB data cable    | To the computer                | 1 | -  | - |

The wiring for a no-solder setup

| Part             | Type                              | Num | Cost | Adafruit                  |
| ---              | ---                               | ---:| ----: | ---                    |
| Jumper wire<br> extension | Pin to socket, one to three feet  |   2 | \$2–\$10 | [PVC][Adafruit: jumper] or [Silicone][silicone jumper]  |
| Breadboard       | 1/4 size                          |   1 |  \$4 | [tiny breadboard][Adafruit: breadboard tiny] |
| Buttons          | Tactile breadboard friendly       |   3 |  \$1–\$5 | [pack 20x][Adafruit: buttons]<br> (or DigiKey 3/$1)|
| Solid wire       | 22 AWG (black, red, and green)    | 1–3 |  \$3–\$9 | [black][Adafruit: wire black], [red][Adafruit: wire red], and [green][Adafruit: wire green]|
|                  |                                   |     | \$10–\$28 | Total before tax and shipping  |

[Adafruit: sensor HW5P-1]:https://www.adafruit.com/product/2831
[Adafruit: heat shrink]: https://www.adafruit.com/product/344
[Adafruit: resistor]: https://www.adafruit.com/product/2786
[Adafruit: jumper]: https://www.adafruit.com/product/5018
[silicone jumper]: https://www.adafruit.com/product/5837
[Adafruit: wire black]: https://www.adafruit.com/product/290
[Adafruit: wire red]: https://www.adafruit.com/product/288
[Adafruit: wire green]: https://www.adafruit.com/product/2988
[Adafruit: breadboard tiny]: https://www.adafruit.com/product/65
[Adafruit: buttons]: https://www.adafruit.com/product/1489


[Pimoroni Tiny 2350]: https://shop.pimoroni.com/products/tiny-2350?variant=54898719490427
[Adafruit: Tiny 2350]: https://www.adafruit.com/product/6248
[PiShop]: https://www.pishop.us/product/tiny-2350-4-mb-headered/

## Tools

Wire strippers are recommended.

| Tool              | Cost | Adafruit                   |
| ---               | ---: | ---                    |
| Wire strippers    | \$7–\$18 | [basic][Adafruit basic strippers] or [pro][Adafruit wirestrippers]  |

[Adafruit basic strippers]: https://www.adafruit.com/product/147
[Adafruit wirestrippers]: https://www.adafruit.com/product/527
