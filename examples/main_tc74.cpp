#include "msp.h"
#include "driverlib.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include <Timer.h>
#include <I2CMSP.h>

// Function Prototypes
void delay(int n);

//I2C Master Configuration
const eUSCI_I2C_MasterConfig i2cB1Config =
{
        EUSCI_B_I2C_CLOCKSOURCE_SMCLK,          // SMCLK Clock Source
        3000000,                                // Use clock of 3MHz
        EUSCI_B_I2C_SET_DATA_RATE_100KBPS,      // Desired I2C Clock of 100khz
        0,                                      // No byte counter threshold
        EUSCI_B_I2C_NO_AUTO_STOP
};

// Timer A0 Configuration
const Timer_A_UpModeConfig upConfig0 =
{
    TIMER_A_CLOCKSOURCE_ACLK,               // ACLK frequency =  32 kHz
    TIMER_A_CLOCKSOURCE_DIVIDER_1,          // 32 kHz / 1 = 32 kHz
    32768,                                  // 32000 * 1 / 32,000 Hz = 1 s (1 Hz) period
    TIMER_A_TAIE_INTERRUPT_DISABLE,         // Disable timer interrupt
    TIMER_A_CCIE_CCR0_INTERRUPT_ENABLE ,    // Enable CCR0 interrupt
    TIMER_A_DO_CLEAR                        // Clear value
};

/*
const Timer_A_UpModeConfig upConfig0 =
{
    TIMER_A_CLOCKSOURCE_SMCLK,              // SMCLK frequency = 3 MHz
    TIMER_A_CLOCKSOURCE_DIVIDER_40,         // 3 MHz/ 40 = 75 kHz
    37500,                                  // 37500 * 1 / 75,000 Hz = 0.5 s (2 Hz) period
    TIMER_A_TAIE_INTERRUPT_DISABLE,         // Disable timer interrupt
    TIMER_A_CCIE_CCR0_INTERRUPT_ENABLE ,    // Enable CCR0 interrupt
    TIMER_A_DO_CLEAR                        // Clear value
};
*/

// Global Variables
Timer TA0(TIMER_A0_BASE, TIMER_A_UP_MODE, &upConfig0);
I2CMSP I2CB1(EUSCI_B1_BASE, &i2cB1Config, i2c_master);

uint8_t tc74_address = 0x72;
//uint8_t tc74_address = 0b1001000;
//uint8_t tc74_address = 0b1001001;
//uint8_t tc74_address = 0b1001010;
//uint8_t tc74_address = 0b1001011;
//uint8_t tc74_address = 0b1001100;
//uint8_t tc74_address = 0b1001101;               // default address
//uint8_t tc74_address = 0b1001110;
//uint8_t tc74_address = 0b1001111;

uint8_t temp_reg = 0x00;
uint8_t config_reg = 0x01;

uint8_t temperature;
uint8_t config;
bool tx_success;

int main(void){
	MAP_WDT_A_holdTimer();
	MAP_Interrupt_disableMaster();

    MAP_CS_setDCOFrequency(24.0E+6); // DCO = 24 MHz
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_8); // SMCLK = 3 MHz
    MAP_CS_initClockSignal(CS_ACLK, CS_REFOCLK_SELECT, CS_CLOCK_DIVIDER_1);    //ACLK = REFO = 32Khz

    temperature = I2CB1.masterRead(tc74_address, config_reg);
    //config = rx_msg[0];

    //tx_msg[0] = 0b11000000;
    //tx_msg[0] = 0b10000000;
    //tx_success = I2CB1.masterWrite(tc74_address, config_reg, tx_msg, 1);
    //delay(1000);

    //config = I2CB1.masterRead(tc74_address, config_reg);

	MAP_Interrupt_enableSleepOnIsrExit();
    MAP_Interrupt_enableMaster();

    TA0.start();
	while(1){MAP_PCM_gotoLPM0();}
}

extern "C" void TA0_0_IRQHandler(void){
    MAP_Timer_A_clearCaptureCompareInterrupt(TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);
    puts("TA0 ISR\n");

    temperature = I2CB1.masterRead(tc74_address, temp_reg);
    printf("temperature: \t %i \n", temperature);
}
