/*
 * I2C_MSP.cpp
 *
 *  Created on: Feb 19, 2019
 *      Author: bb
 */

#include "I2C_MSP.h"
#include "msp.h"
#include "driverlib.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

//#include "utility_functions.h"

I2C_MSP::I2C_MSP(uint32_t base_, const eUSCI_I2C_MasterConfig* config_){
    I2C_MSP::base = base_;
    I2C_MSP::config = *config_;
    I2C_MSP::temp_timeout = 1000;
    I2C_MSP::nak_interrupt = EUSCI_B_I2C_NAK_INTERRUPT;

    //switch case to change SDA and SCK depending on base
    switch(base){
        case EUSCI_B0_BASE:
            I2C_MSP::instance = EUSCI_B0;
            I2C_MSP::SDA[0] = {GPIO_PORT_P1};
            I2C_MSP::SDA[1] = {GPIO_PIN6};
            I2C_MSP::SCL[0] = {GPIO_PORT_P1};
            I2C_MSP::SCL[1] = {GPIO_PIN7};
            I2C_MSP::serial_interrupt = INT_EUSCIB0;
            I2C_MSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT0;
            //break;
        case EUSCI_B1_BASE:
            I2C_MSP::instance = EUSCI_B1;
            I2C_MSP::SDA[0] = {GPIO_PORT_P6};
            I2C_MSP::SDA[1] = {GPIO_PIN4};
            I2C_MSP::SCL[0] = {GPIO_PORT_P6};
            I2C_MSP::SCL[1] = {GPIO_PIN5};
            I2C_MSP::serial_interrupt = INT_EUSCIB1;
            I2C_MSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT0;
            //break;
        case EUSCI_B2_BASE:
            I2C_MSP::instance = EUSCI_B2;
            I2C_MSP::SDA[0] = {GPIO_PORT_P3};
            I2C_MSP::SDA[1] = {GPIO_PIN6};
            I2C_MSP::SCL[0] = {GPIO_PORT_P3};
            I2C_MSP::SCL[1] = {GPIO_PIN7};
            I2C_MSP::serial_interrupt = INT_EUSCIB2;
            I2C_MSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT2;
            //break;
        case EUSCI_B3_BASE:
            I2C_MSP::instance = EUSCI_B3;
            I2C_MSP::SDA[0] = {GPIO_PORT_P10};
            I2C_MSP::SDA[1] = {GPIO_PIN2};
            I2C_MSP::SCL[0] = {GPIO_PORT_P10};
            I2C_MSP::SCL[1] = {GPIO_PIN3};
            I2C_MSP::serial_interrupt = INT_EUSCIB3;
            I2C_MSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT3;
            //break;
    }

    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SDA[0], SDA[1], GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SCL[0], SCL[1], GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_I2C_initMaster(base, &config);
    MAP_I2C_enableModule(base);
    MAP_I2C_clearInterruptFlag(EUSCI_B0_BASE, tx_interrupt + rx_interrupt + EUSCI_B_I2C_NAK_INTERRUPT);

    /* Enable master transmit serial_interrupt */
    MAP_I2C_enableInterrupt(EUSCI_B0_BASE,
            EUSCI_B_I2C_TRANSMIT_INTERRUPT0 + EUSCI_B_I2C_NAK_INTERRUPT);
    MAP_Interrupt_enableInterrupt(INT_EUSCIB0);
}

I2C_MSP::~I2C_MSP(){
    MAP_I2C_disableModule(I2C_MSP::base);
}

void I2C_MSP::i2cMasterSelectSlave(uint8_t slave_address){
    // Transmit the slave's address
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->I2CSA = slave_address;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address
}

void I2C_MSP::i2cMasterSelectRegister(uint8_t reg){
    // Transmit the slave's register address
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave
}

void I2C_MSP::i2cMasterWriteBytes(uint8_t msg, int n_bytes){
    // Transmit n_bytes to the slave's register specified earlier followed by a stop condition
    int ii;
    for(ii = 0; ii < (n_bytes-1); ii++){
        while(!(instance->IFG & 2));    // wait until ready to transmit
        instance->IFG &= ~2;            // clear transmit interrupt flag
        instance->TXBUF = msg[ii];         // send data to slave
    }

    while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

bool I2C_MSP::i2cMasterWrite(uint8_t slave_address, uint8_t reg, uint8_t* msg, int n_bytes){
    bool success = false;                // might be unnecessary to return

    //MAP_I2C_clearInterruptFlag(base, tx_interrupt);

    MAP_I2C_setSlaveAddress(base, slave_address);                // set slave address
    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);      // set to write mode
    MAP_I2C_masterSendMultiByteStart(base, reg);

    int ii;
    for(ii = 0; ii < n_bytes; ii++){
        int i;
        for(i = 0; i < 1000; i++){}     // delay
        MAP_I2C_masterSendMultiByteNext(base, *msg++);         // ** dereference pointer??
        MAP_I2C_masterSendMultiByteStop(base);              // iteratively send bytes until all have been sent
        //MAP_I2C_clearInterruptFlag(base, tx_interrupt);
        }
    MAP_I2C_masterSendMultiByteStop(base);

    success = true;
    return success;
}

bool I2C_MSP::i2cMasterRead(uint8_t slave_address, uint8_t reg, uint8_t* msg, int n_bytes_){
    const int n_bytes = n_bytes_;

    MAP_I2C_setSlaveAddress(base, slave_address);
    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);      // set transmit mode

    bool success = false;
    success = MAP_I2C_masterSendSingleByteWithTimeout(base, reg, temp_timeout);

    int ii;
    for(ii = 0; ii < 1000; ii++){}     // delay

    if(success == true){
        MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);    // set receive mode
        MAP_I2C_masterReceiveStart(base);      // restart

        // read as many bytes are expected from the slave
        for(ii = 0; ii < n_bytes; ii++){
            msg[ii] = MAP_I2C_masterReceiveSingle(base);
        }
        MAP_I2C_masterReceiveMultiByteFinish(base);
        //success = MAP_I2C_masterReceiveMultiByteFinishWithTimeout(base, &result[n_bytes-1], temp_timeout);
        //if(success == false) puts("read error");
    }
    else puts("write error");

    return success;
}

bool I2C_MSP::i2cSlaveWrite(uint8_t reg, uint8_t*msg,  int n_bytes){
    return true;
}
