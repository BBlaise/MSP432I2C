// Read the TC74 temperature register once per second and print signed Celsius to stdout.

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

const uint8_t tc74_address = 0x72;  // Match the address variant on your board.
const uint8_t temp_reg = 0x00;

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

        uint8_t raw_temperature = I2CB1.i2cMasterRead(tc74_address, temp_reg);

        // The TC74 sends a signed 8-bit temperature in whole degrees Celsius.
        int temperature = raw_temperature;
        if(raw_temperature & 0x80){
            temperature -= 256;
        }
        printf("%d C\n", temperature);
    }
}
