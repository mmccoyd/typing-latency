# Adapting to others

For adapting to a different board,
you need to find the pinout for that board, pick pins
for the buttons and sensor, and add entries in platformio.ini
and config.h.



For boards covered by the earlephilhower core,
the board names supported are the 

are the files folders in
[variants
](https://github.com/earlephilhower/arduino-pico/tree/master/variants)

For the ifdef guard in `config.h`, use the 
the ARDUINO_<Maker>_<board> define from 
your board's
[json file
](https://github.com/earlephilhower/arduino-pico/tree/master/tools/json)
.


to set the button and sensor pins for that board.

for the analog pin, look in the boards pin out diagram for 
the corresponding general purpose IO pin number
and use that number for the analog pin in the config.h file.
 

