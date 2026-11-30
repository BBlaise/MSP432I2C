# MSP432I2C

MSP432I2C is a C++ wrapper for blocking I2C register reads and writes on TI MSP432P4xx microcontrollers. It keeps eUSCI setup and bus transfers in one class so application and sensor code can focus on device registers.

## Install

Add `src/MSP432I2C.cpp` to an MSP432P4xx C++ project and add `src/` to the include path. Use the project's MSP432 device headers, TI DriverLib, startup code, and linker configuration.

## Usage

After configuring SMCLK to match `i2cB1Config` in the TC74 example, create the bus and read the sensor's temperature register. Use the sensor's unshifted 7-bit I2C address.

```cpp
MSP432I2C I2CB1(EUSCI_B1_BASE, &i2cB1Config, i2c_master);
uint8_t raw_temperature = I2CB1.i2cMasterRead(0x72, 0x00);
```

## Examples

Build one example at a time as the project's `main.cpp`. Both examples use eUSCI_B1 at 100 kHz with SDA on P6.4, SCL on P6.5, and I2C pull-ups. Route `stdout` to your project console to see one reading per second.

- [TC74 temperature](examples/tc74_msp432.cpp) reads one register byte and prints the signed temperature in degrees Celsius.
- [MCP9808 temperature](examples/mcp9808_msp432.cpp) reads a two-byte register and prints the raw value and temperature in degrees Fahrenheit. The console build needs floating-point `printf` support.
