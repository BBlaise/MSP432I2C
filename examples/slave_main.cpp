#include "I2CMSP.h"
#include "msp.h"
#include "driverlib.h"

#include <stdint.h>
#include <stdio.h>
#include <stdio.h>

static volatile uint8_t rx_msg[2]; // data received from master
static volatile uint8_t tx_msg; // data to send to master
static volatile uint32_t ii, jj;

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

int main(void){
	MAP_WDT_A_holdTimer();
	MAP_FPU_enableModule();
	MAP_Interrupt_disableMaster();

    MAP_CS_setDCOFrequency(24.0E+6); // DCO = 24 MHz
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_8); // SMCLK = 3 MHz

    MAP_Timer_A_configureUpMode(TIMER_A0_BASE, &upConfig0);
    MAP_Interrupt_enableInterrupt(INT_TA0_0);
    //MAP_Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    I2CMSP I2CB0(EUSCI_B0_BASE, slave, &i2cConfig);

	MAP_Interrupt_enableSleepOnIsrExit();
    MAP_Interrupt_enableMaster();

    puts("start");

	while(1){}
}

extern "C" void TA0_0_IRQHandler(void){
    MAP_Timer_A_clearCaptureCompareInterrupt(TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);
    puts("TA0 ISR \n\r");
}

extern "C" void EUSCIB0_IRQHandler(void)
{
    uint_fast16_t status = MAP_I2C_getEnabledInterruptStatus(EUSCI_B0_BASE);
    MAP_I2C_clearInterruptFlag(EUSCI_B0_BASE, status);

    // Receive bytes
    static int ii = 0;
    if(status & EUSCI_B_I2C_RECEIVE_INTERRUPT0){
        rx_msg[ii] = MAP_I2C_slaveGetData(EUSCI_B0_BASE);
        //printf("received byte: %i\n", rx_msg[ii]);
        ii++;

        // Resetting the index if we are at the end
        if(ii == 2){
            ii = 0;
            tx_msg = 0x52;
        }
    }

    /* TXIFG */
    /*
    if (status & EUSCI_B_I2C_TRANSMIT_INTERRUPT0)
    {
        MAP_I2C_slavePutData(EUSCI_B0_BASE, MemData);
        MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN1);
    }
    */
}
