/*
KONTROLOG LIBRARIES FOR ARDUINO (Kontrolog Mini and MAX)
By Omicron IoT Solutions
	

Copyright (c) 2024 Omicron IoT Solutions

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

version 1.0 July 2024
*/

#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "tla2528.h"

// TI TLA2528: 8 channel 12-bit ADC / GPIO expander on I2C. One object per chip: the board layer
// owns the I2C bus (begin), the objects and the channel map (src/boards/<board>/board_pins.h).
class TLA2528Class {
public:
	TLA2528Class(TwoWire &wire, uint8_t address);
	TwoWire &bus(void) { return i2c; }            // The I2C bus (begin() it before using the chip)

	void reset();
	void pinModeIO(uint8_t pin, uint8_t mode);       // INPUT, OUTPUT or ANALOG
	void digitalWriteIO(uint8_t pin, uint8_t val);
	uint8_t digitalReadIO(uint8_t pin);
	int analogReadIO(uint8_t pin);                   // 12-bit value, 0 if the I2C read fails
	int  readRegister(uint8_t address);
	void Read_registers_Status(Print &out);       // Debug: print the configuration registers

private:
	TwoWire &i2c;
	uint8_t addr;

	int readRegisters(uint8_t address, uint8_t* data, size_t length);
	int writeRegister(uint8_t address, uint8_t value);
	int setBit(uint8_t address, uint8_t bit);
	int resetBit(uint8_t address, uint8_t bit);
	int readAnalogInput(uint8_t input, uint8_t* data);
};
