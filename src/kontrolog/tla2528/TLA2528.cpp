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


#include "tla2528.h"
#include "TLA2528_C.h"
#include <Wire.h>


TLA2528Class::TLA2528Class(TwoWire &wire, uint8_t address) : i2c(wire), addr(address)
{
}

void TLA2528Class::Read_registers_Status(Print &out)
{
    out.println("-------- TLA2528 --------");
    out.println(readRegister(SYSTEM_STATUS_ADDRESS));
    out.println(readRegister(GENERAL_CFG_ADDRESS));
    out.println(readRegister(DATA_CFG_ADDRESS));
    out.println(readRegister(OSR_CFG_ADDRESS));
    out.println(readRegister(OPMODE_CFG_ADDRESS));
    out.println(readRegister(PIN_CFG_ADDRESS));
    out.println(readRegister(GPIO_CFG_ADDRESS));
    out.println(readRegister(GPO_DRIVE_CFG_ADDRESS));
    out.println(readRegister(GPO_VALUE_ADDRESS));
    out.println(readRegister(GPI_VALUE_ADDRESS));
    out.println(readRegister(SEQUENCE_CFG_ADDRESS));
    out.println(readRegister(MANUAL_CH_SEL_ADDRESS));
}

int TLA2528Class::readRegister(uint8_t address)
{
    uint8_t value;

    if (readRegisters(address, &value, sizeof(value)) != 1) {
        return -1;
    }

    return value;
}

int TLA2528Class::readRegisters(uint8_t address, uint8_t* data, size_t length)
{
    i2c.beginTransmission(addr);  // Start transmission to device
    i2c.write(0b00010000);  // Read Register Command
    i2c.write(address);     // Register Address
    i2c.endTransmission();  // End transmission
    i2c.requestFrom((int)addr,(int)length);  // Request data from device
    if (i2c.available()) {
        *data=i2c.read();   // Read received data
        return 1;
    }
    
return 0;
}

int TLA2528Class::readAnalogInput(uint8_t input, uint8_t* data)
{
    i2c.beginTransmission(addr);    // Start transmission to device
    i2c.write(0b00001000);                  // Send Write Command
    i2c.write(MANUAL_CH_SEL_ADDRESS);       // Dir Sel channel
    i2c.write(input);                       // Set Channel        
    i2c.endTransmission();                  // End transmission

    uint8_t bytesReceived = i2c.requestFrom((int)addr,(int)2);  // Request the 2 bytes of the conversion (sizeof(data) was the pointer size: 4)
    if ((bool)bytesReceived)                    //If received more than zero bytes
      {  
      i2c.readBytes(data, (bytesReceived > 2) ? 2 : bytesReceived);
      return 1;
      }
return 0;
}

void TLA2528Class::digitalWriteIO(uint8_t pin, uint8_t val)
{
    if (pin >= 0 && pin <= 7)
    {
        if (pin == 0)
        {
            //Pin 0 is used for alarm and needs to be specialtreated. Inverted for correct behaviour
            if (val)
            {
                resetBit(ALERT_PIN_CFG, 1 << pin);
            }
            else
            {
                setBit(ALERT_PIN_CFG, 1 << pin);
            }

        }
        else
        {
            if (val)
            {
                setBit(GPO_VALUE_ADDRESS, 1 << pin);
            }
            else
            {
                resetBit(GPO_VALUE_ADDRESS, 1 << pin);
            }
        }
    }
}

uint8_t TLA2528Class::digitalReadIO(uint8_t pin)
{
    if (pin >= 0 && pin < 8)
    {
        int result = readRegister(GPI_VALUE_ADDRESS);

        return (result >> pin) & 0x1;
    }
    return uint8_t();
}

int TLA2528Class::analogReadIO(uint8_t pin)
{
    uint8_t value[3]={0,0,0};                  // 0 if the I2C read fails
    readAnalogInput(pin, (uint8_t*)value);
    return (value[0] << 4) | (value[1] >> 4);
}

void TLA2528Class::reset()
{
    setBit(GENERAL_CFG_ADDRESS,1 << RST_MASK);
}

void TLA2528Class::pinModeIO(uint8_t pin, uint8_t mode)
{
    if (pin < 8)
    {
        switch (mode)
        {
        case INPUT:
            setBit(PIN_CFG_ADDRESS, 1 << pin);
            resetBit(GPIO_CFG_ADDRESS, 1 << pin);
            break;
        case OUTPUT:
            setBit(PIN_CFG_ADDRESS, 1 << pin);
            setBit(GPIO_CFG_ADDRESS, 1 << pin);
            setBit(GPO_DRIVE_CFG_ADDRESS, 1 << pin);
            break;
        case ANALOG:
            resetBit(PIN_CFG_ADDRESS, 1 << pin);
            resetBit(GPIO_CFG_ADDRESS, 1 << pin);
            break;
        }
    }
}

int TLA2528Class::writeRegister(uint8_t address, uint8_t value)
{
    i2c.beginTransmission(addr);
    i2c.write(0b00001000);  // Write Command
    i2c.write(address);     // Register Addres
    i2c.write(value);       // Set Value
    i2c.endTransmission();  // End transmission
    return 1;
}

int TLA2528Class::setBit(uint8_t address, uint8_t value)
{
    i2c.beginTransmission(addr);
    i2c.write(0b00011000);  // Set Bit Command
    i2c.write(address);     // Register Addres
    i2c.write(value);       // Set Value
    i2c.endTransmission();  // End transmission
    return 1;
}

int TLA2528Class::resetBit(uint8_t address, uint8_t value)
{
    i2c.beginTransmission(addr);
    i2c.write(0b00100000);  // Reset Bit Command
    i2c.write(address);     // Register Addres
    i2c.write(value);       // Set Value
    i2c.endTransmission();  // End transmission
    return 1;
}
