# v1.1.5 build of Breadboard Box

![v1.1 build](./doc/20260802_212739.png)

Adding the button matrix on the top required a slightly taller case
for clearance inside with the backpack on the LCD.

## Specs

I wanted a good set of input and output devices and sensors to be fun and educational. So that we could make different programs to have a different experience
without needing to go rewire something between sketches.

- Arduino UNO
- A full size breadboard inside the bottom plate of the box.
- 4x20 LCD with I2C backpack
- A 24C64 FRAM
- A DS1307 real time clock module.
- 8 cherry mx switches with key caps and LED in a matrix.
- 4 regular switches on the side.
- A rotary encoder
- A buzzer

The modules and glue logic use a bit more than half the realestate on the breadboard. It is a horrible mess of wires - but this why we are building a box!

## Revisions

Every time I take apart the box and add something I bump the patch version.

I am trying to be better at documenting my work too. If for only myself to remember what I did and why later.

I plan to have the version stored at a location in the FRAM, once I define a memory map that is useful for the various sketches to use with this thing.

| Version | Date       | Comment                                                        |
| ------: | ---------- | -------------------------------------------------------------- |
|   1.1.0 | 2026-07-31 | LCD, switch matrix with separate LED matrix, 4 side buttons.   |
|   1.1.1 | 2026-08-01 | Add 74HC138 decoder to have addressable switch and LED matrix. |
|   1.1.2 | 2026-08-02 | Add rotary encoder.                                            |
|   1.1.3 | 2026-08-04 | Add DS1307 real time clock module.                             |
|   1.1.4 | 2026-08-05 | Add fram on a breakout board.                                  |
|   1.1.5 | 2026-08-07 | Add 74148 priority decoder for interrupt control.              |

## Switch and LED matrix

This is an evolution of 'button panel v1' from the build odometer project.

Where this time with 'button panel v2' we no longer cascade the
switch matrix and LED.

Instead we have a separate latch control. This allows us to only
need to clock out 8 bits of data to control each.

The entire mess was hand wired with point-to-point soldering under the switches.
Resistors and Diodes were soldered inline on the wires behind the LED and switches respectively.

A small proto board was used to hold the two 74HC595 IC. 30 gauge wire was used to wire everything up.

I keep telling myself I will stop doing this kind of thing, but then again, this is a prototype project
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

I added a 74HC138 3-to-8 decoder to drive the Chip Select (CS) for SPI bus devices. So far we just have the switch matrix and LED matrix.
We have room to add 5 more devices.

![spi decoder](./doc/20260807_175250.png)

## Interrupt priority controller

In order to have more than just the switch matrix trigger an interrupt, we added a 74HC148 8 to 3 priority encoder.

The switch matrix is connected to this as the highest priority interrupt.

Then the 4 plain buttons that used to just connect directly to Arduino inputs go into here as well now.
This allows us to have enough free IO pins to attach this. Which is nice.
But this also allows for more things to provide interrupts, we have room to attach 3 more interrupt requesting things.

![interrupt vector](./doc/20260807_175310.png)

## I2C Bus Peripherals

The FRAM, DS1307, and 20x4 LCD are attached to the I2C bus

![I2C bus peripherals](./doc/20260807_180132.png)
