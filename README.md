# An enclosure for an Arduino and a LCD

This is drawing on inspiration from the 'build odometer' project,
similar hardware but in a cardboard box from 2018 because it pre-dated my 3D
printing abilities.

The use case is this can all be assembled and used as an educational
vehicle for learning to program microcontrollers.

The Arduino USB port is oriented so a cable can be attached to its side.

Current generation is [v1.1](v1.1/README.md)

## Concepts

I want to have things as 'modules' so they can attach to the SPI bus.
This reduces the number of pins required from the controller and allows some of the offloading of the function to sub-microcontrollers.

For example interpolating the quadrature encoding output from a rotary encoder. This makes the base sketch simpler,
and allows for several rotary encoders to be used on one system.

## TODO

- come up with a SPI version of LCD backpack. I feel ike I2C is too sluggish.
- design proper circuit board for the switch and LED matrix.
- Design modules for temp sensor, rotary encoder, LED tube. Devices that are their own special pins.
  We want to have these live on the SPI bus so they are addressible with the existing selector
  and can interrupt via the existing priority encoder.
- investigate attaching a micro SD reader.
