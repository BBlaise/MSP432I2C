#include "msp.h"
#include "driverlib.h"

#include <stdint.h>
#include <stdio.h>
#include <stdio.h>

#include "I2CMSP.h"

const eUSCI_I2C_MasterConfig i2cConfig =
{
    EUSCI_B_I2C_CLOCKSOURCE_SMCLK,          // SMCLK Clock Source
    3000000,                                // Use clock of 3MHz
    EUSCI_B_I2C_SET_DATA_RATE_400KBPS,      // Desired I2C Clock of 400khz
    0,                                      // No byte counter threshold
    EUSCI_B_I2C_NO_AUTO_STOP
};

const Timer_A_UpModeConfig upConfig0 =
{
    TIMER_A_CLOCKSOURCE_SMCLK,              // SMCLK frequency = 3 MHz
    TIMER_A_CLOCKSOURCE_DIVIDER_40,         // 3 MHz/ 40 = 75 kHz
    37500,                                  // 37500 * 1 / 75,000 Hz = 0.5 s (2 Hz) period
    TIMER_A_TAIE_INTERRUPT_DISABLE,         // Disable timer interrupt
    TIMER_A_CCIE_CCR0_INTERRUPT_ENABLE ,    // Enable CCR0 interrupt
    TIMER_A_DO_CLEAR                        // Clear value
};

uint8_t tx_msg[3] = {1, 2, 3};
int n_bytes = sizeof(tx_msg)/sizeof(tx_msg[0]);

int main(void){
	MAP_WDT_A_holdTimer();
	MAP_FPU_enableModule();
	MAP_Interrupt_disableMaster();

    MAP_CS_setDCOFrequency(24.0E+6); // DCO = 24 MHz
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_8); // SMCLK = 3 MHz

    MAP_Timer_A_configureUpMode(TIMER_A0_BASE, &upConfig0);
    MAP_Interrupt_enableInterrupt(INT_TA0_0);
    //MAP_Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    I2CMSP I2CB0(EUSCI_B0_BASE, master, &i2cConfig);

	MAP_Interrupt_enableSleepOnIsrExit();
    MAP_Interrupt_enableMaster();

    puts("start");


    uint8_t reg = 0xFF;
    uint8_t slave_address = 0x48;
    //I2CB0.i2cMasterSelectSlave(slave_address);
    //I2CB0.i2cMasterSelectRegister(reg);
    //I2CB0.i2cMasterWriteBytes(tx_msg, 2);

    I2CB0.i2cMasterWrite(slave_address, reg, tx_msg, n_bytes);

	while(1){}
}

extern "C" void TA0_0_IRQHandler(void){
    MAP_Timer_A_clearCaptureCompareInterrupt(TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);
    puts("TA0 ISR \n\r");
}
