#include "msp.h"
#include "driverlib.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include <Timer.h>
#include <I2CMSP.h>

#include <MPL3115A2.h>

// Function Prototypes
void delay(int n);

//I2C Master Configuration
const eUSCI_I2C_MasterConfig i2cB1Config =
{
        EUSCI_B_I2C_CLOCKSOURCE_SMCLK,          // SMCLK Clock Source
        3000000,                                // Use clock of 3MHz
        EUSCI_B_I2C_SET_DATA_RATE_400KBPS,      // Desired I2C Clock of 100khz
        4,                                      // No byte counter threshold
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
    3750,                                  // 3750 * 1 / 75,000 Hz = 0.05 s (20 Hz) period
    TIMER_A_TAIE_INTERRUPT_DISABLE,         // Disable timer interrupt
    TIMER_A_CCIE_CCR0_INTERRUPT_ENABLE ,    // Enable CCR0 interrupt
    TIMER_A_DO_CLEAR                        // Clear value
};
*/

// Global Variables
Timer TA0(TIMER_A0_BASE, TIMER_A_UP_MODE, &upConfig0);
I2CMSP I2CB1(EUSCI_B1_BASE, &i2cB1Config, i2c_master);
MPL3115A2 sensor(I2CB1);

uint8_t rx_msg[2];
uint8_t ctrl_reg1 = 0;
uint32_t Padc = 0;
uint8_t sensor_address = 0;

int main(void){
	MAP_WDT_A_holdTimer();
	MAP_Interrupt_disableMaster();

    MAP_CS_setDCOFrequency(3.0E+6); // DCO = 24 MHz
    MAP_CS_initClockSignal(CS_ACLK, CS_REFOCLK_SELECT, CS_CLOCK_DIVIDER_1);    //ACLK = REFO = 32Khz
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_1); // SMCLK = 3 MHz

    MAP_Timer_A_configureUpMode(TIMER_A0_BASE, &upConfig0);
    MAP_Interrupt_enableInterrupt(INT_TA0_0);

    sensor.setMode(active_mode);
    //sensor.setMode(standby_mode);
    sensor.setReadMode(barometer_mode);
    //sensor.setReadMode(altimeter_mode);

    sensor_address = sensor.readDeviceAddress();
    printf("sensor address: %i \n", sensor_address);

    ctrl_reg1 = I2CB1.masterRead(adafruit_MPL3115A2_address, CTRL_REG1);        // read CTRL_REG1
    //ctrl_reg1 = I2CB1.masterRead(default_MPL3115A2_address, CTRL_REG1);        // read CTRL_REG1
    printf("CTRL_REG1: %i \n", ctrl_reg1);
    Padc = sensor.readPadc();
    printf("%i \n", Padc);

	MAP_Interrupt_enableSleepOnIsrExit();
    MAP_Interrupt_enableMaster();

    TA0.start();
	while(1){MAP_PCM_gotoLPM0();}
}

extern "C" void TA0_0_IRQHandler(void){
    MAP_Timer_A_clearCaptureCompareInterrupt(TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);
    //puts("TA0 ISR\n");

    Padc = sensor.readPadc();
    printf("%i \n", Padc);
}

void delay(int n){
    // ** figure out speed of CPU clock to make this accurate in ms
    //float ms = 0.001;           // 1 ms
    int i = 0;
    int j = 0;

    for (j = 0;j < n;j++) {
        for (i = 250; i > 0; i--);
    }
}
