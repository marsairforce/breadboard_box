# v1.1.7 build of Breadboard Box

![v1.1 build](./doc/20260802_212739.png)

Adding the button matrix on the top required a slightly taller case
for clearance inside with the backpack on the LCD.

This has met and surpassed the technology I had in the build odometer box project.

## Specs

I wanted a good set of input and output devices and sensors to be fun and educational.
So that we could make different programs to have a different experience
without needing to go rewire something between sketches.

- A full size breadboard inside the bottom plate of the box.
- Arduino UNO
- A SPI bus decoder (via 74HC138)
- A priority interrupt controller on the SPI bus
  (via 74HC148, 74HC165, and 74HC125)
- 4x20 LCD with I2C backpack
- A 24C64 EEPROM
- A DS1307 real time clock module.
- A DHT11 temperature sensor.
- A simple photo transistor light sensor.
- A piezzo buzzer
- 8 cherry mx switches with key caps and a LED under each switch
- 4 regular switches on the side.
- A rotary encoder

The modules and glue logic consume most the realestate on the breadboard.
It is a horrible mess of wires - but this why we are building a box!

## Revisions

Every time I take apart the box and add something I bump the patch version.

I am trying to be better at documenting my work too.
If for only myself to remember what I did and why later.

I plan to have the version stored at a location in the EEPROM,
once I define a memory map that is useful for the various sketches
to use with this thing.

| Version | Date       | Comment                                                        |
| ------: | ---------- | -------------------------------------------------------------- |
|   1.1.0 | 2026-07-31 | LCD, switch matrix with separate LED matrix, 4 side buttons.   |
|   1.1.1 | 2026-08-01 | Add 74HC138 decoder to have addressable switch and LED matrix. |
|   1.1.2 | 2026-08-02 | Add rotary encoder.                                            |
|   1.1.3 | 2026-08-04 | Add DS1307 real time clock module.                             |
|   1.1.4 | 2026-08-05 | Add fram on a breakout board.                                  |
|   1.1.5 | 2026-08-07 | Add 74148 priority decoder for interrupt control.              |
|   1.1.6 | 2026-08-08 | Add a 74165 and 74125 so the interrupt (74148) can be read from SPI bus. |
|   1.1.7 | 2026-08-08 | Add the DHT11 temperature sensor and phototransistor light sensor |

## Switch and LED matrix

This is an evolution of 'button panel v1' from the build odometer project.

Where this time with 'button panel v2' we no longer cascade the
switch matrix and LED.

Instead we have a separate latch control. This allows us to only
need to clock out 8 bits of data to control each.

The entire mess was hand wired with point-to-point soldering under the switches.
Resistors and Diodes were soldered inline on the wires behind
the LED and switches respectively.

A small proto board was used to hold the two 74HC595 IC. 30 gauge wire
was used to wire everything up.

I keep telling myself I will stop doing this kind of thing,
but then again, this is a prototype project
and I have no budget or time left on my holidays to wait for a PCB to arrive.

## Switch matrix

![switch matrix](./doc/20260802_213249.png)

This is the same as we had before in button panel v1. The only difference is the
Qh is not cascading out to the LED shift register.

The switches this time are cherry mx key switches. The shafts are blue so maybe
they are blue clicky kind.

I had fun learning to design a 3D printed frame and button cap for these.

> The output of the switch to the interrupt pin on the arduino now goes through
> a simple transistor inverter because we now connect this to the interrupt priority decoder (see below)

## LED matrix

![led matrix](./doc/20260802_213303.png)
This is the same as we had before in button panel v1. The only difference is
the input for Q0 is from SCK now.

The LED are the 3mm red LED I ordered from my first Digikey order placed over
the phone in 1996 when at the IEEE student lounge at the University of Manitoba.
I found a paper catalog and was blown away that I could get like hundreds
of LEDs for $30. At the time I was used to paying a few dollars per LED from
RadioShack or Active Electronics.
I guess any 3mm LED would fit the cherry mx keys. Perhaps even brighter LEDs
or a different color would be better suited. But I still have these plain boring
red indicator style LEDs, so I am going to use them.

## SPI device selector

I added a 74HC138 3-to-8 decoder to drive the Chip Select (CS)
for SPI bus devices.

![spi decoder](./doc/20260808_165340.png)

| Item | Description |
|------|-------------|
| CH_LED_LATCH | Write to the 74HC595 that drives the LEDS under the switch matrix |
| CH_SW_LATCH | Write to the 74HC595 that drives the switch matrix |
| CH_165_LOAD | The /PE line on the 74HC165 that loads the output from the 74HC138 priority encoder |
| CH_125_OE | Enable the output of the 74_125 that is connectd to the 74HC165. This is a poor name for the signal |

## Interrupt priority controller

In order to have more than just the switch matrix trigger an interrupt,
we added a 74HC148 8 to 3 priority encoder.

The switch matrix is connected to this as the highest priority interrupt.

Then the 4 plain buttons that used to just connect directly to Arduino
inputs go into here.

The push button from the rotary encoder goes here now as well now.

Having all the push buttons here frees up a few IO pins and handles button
presses in a consistent way using interrupts.

![interrupt vector](./doc/20260807_175310.png)

I then have the reading of the select outputs from the 74148 going to a 74165,
parallel load serial out shift register.

This allows for saving 3 pins on the Arduino and makes addressing our peripherals
more consistent (an interrupt controller is a peripheral)

![reading interrupt level](./doc/20260808_015927.png)

This is the first device we are 'reading' from on the SPI bus,
so I added the 74HC125 as a tristate buffer that is engaged when we are
wanting to read from it in anticipation there will be future addressable
devices we would want to read from. There are 3 other units in this device
not in use at this time.

## I2C Bus Peripherals

The EEPROM, DS1307, and 20x4 LCD are attached to the I2C bus

![I2C bus peripherals](./doc/20260807_180132.png)

## Rotary Encoder

The turning sensor for this is currently its own thing. I want to investigate creating a microcontroller submodule that allows this to exist on the SPI bus.

## DHT11 temperature sensor

This is currently its own thing. A single wire for reading.
I would like to create a microcontroller submodule that allows this to exist on the SPI bus.

## Buzzer

This is currently its own thing. I would like to create a microcontroller submodule that allows this to exist on the SPI bus

## Light Sensor

This is just a simple phototransistor with burden resistor on an analog pin.

I would like to create its own microcontroller subproject to allow this to exist on the SPI bus.

## Future

- Micro SD card reader
- Microphone (Audio in)
- Speaker (Audio out)
