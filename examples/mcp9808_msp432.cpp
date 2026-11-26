// Read the MCP9808 ambient temperature register once per second.
// Print the raw register value and temperature in degrees Fahrenheit to stdout.

#include <stdint.h>
#include <stdio.h>

#include "MSP432I2C.h"

// Run eUSCI_B1 at 100 kHz using the 3 MHz SMCLK.
const eUSCI_I2C_MasterConfig i2cB1Config = {
    EUSCI_B_I2C_CLOCKSOURCE_SMCLK,
    3000000,
    EUSCI_B_I2C_SET_DATA_RATE_100KBPS,
    0,
    EUSCI_B_I2C_NO_AUTO_STOP
};

// Count 32768 ACLK ticks per sample period.
const Timer_A_UpModeConfig upConfig0 = {
    TIMER_A_CLOCKSOURCE_ACLK,
    TIMER_A_CLOCKSOURCE_DIVIDER_1,
    32767,
    TIMER_A_TAIE_INTERRUPT_DISABLE,
    TIMER_A_CCIE_CCR0_INTERRUPT_DISABLE,
    TIMER_A_DO_CLEAR
};

const uint8_t mcp9808_address = 0x18;
const uint8_t T_A = 0x05;

// Initialize the clocks and I2C bus, then read the sensor once per second.
int main(void){
    MAP_WDT_A_holdTimer();
    MAP_CS_setDCOFrequency(24.0E+6);
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_8);
    MAP_CS_initClockSignal(CS_ACLK, CS_REFOCLK_SELECT, CS_CLOCK_DIVIDER_1);

    // eUSCI_B1 uses P6.4 for SDA and P6.5 for SCL.
    MSP432I2C I2CB1(EUSCI_B1_BASE, &i2cB1Config, i2c_master);
    MAP_Timer_A_configureUpMode(TIMER_A0_BASE, &upConfig0);
    MAP_Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    while(1){
        // Poll CCR0 so the blocking I2C read and printf run in main.
        while(!MAP_Timer_A_getCaptureCompareInterruptStatus(
            TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0,
            TIMER_A_CAPTURECOMPARE_INTERRUPT_FLAG)){}
        MAP_Timer_A_clearCaptureCompareInterrupt(
            TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);

        uint8_t rx_bytes[2] = {};
        I2CB1.masterReadMulti(mcp9808_address, T_A, rx_bytes, 2);

        // The sensor sends the high byte first. Bits 15:13 are alert flags.
        uint16_t TA = (static_cast<uint16_t>(rx_bytes[0]) << 8) | rx_bytes[1];
        float temperature = (TA & 0x0FFF) / 16.0f;
        if(TA & 0x1000){
            temperature -= 256.0f;  // Apply the sign bit.
        }
        temperature = temperature * 9.0f / 5.0f + 32.0f;
        printf("%u\t%.2f\n", static_cast<unsigned int>(TA), temperature);
    }
}
