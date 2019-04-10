/*
 * I2CMSP.cpp
 *
 *  Created on: Feb 19, 2019
 *      Author: bb
 */

#include "I2CMSP.h"

extern bool i2c_master = 1;
extern bool i2c_slave = 0;
extern uint8_t default_MSP432_address = 0x48;

//#include "utility_functions.h"
I2CMSP::I2CMSP(){};
I2CMSP::I2CMSP(uint32_t base_, const eUSCI_I2C_MasterConfig* config_, bool mode_){
    I2CMSP::address = default_MSP432_address;
    I2CMSP::base = base_;
    I2CMSP::mode = mode_;
    I2CMSP::config = *config_;
    I2CMSP::temp_timeout = 1000;
    I2CMSP::nak_interrupt = EUSCI_B_I2C_NAK_INTERRUPT;

    //switch case to change SDA and SCK depending on base
    switch(base){
        case EUSCI_B0_BASE:
            I2CMSP::instance = EUSCI_B0;
            I2CMSP::SDA[0] = {GPIO_PORT_P1};
            I2CMSP::SDA[1] = {GPIO_PIN6};
            I2CMSP::SCL[0] = {GPIO_PORT_P1};
            I2CMSP::SCL[1] = {GPIO_PIN7};
            I2CMSP::serial_interrupt = INT_EUSCIB0;
            I2CMSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT0;
            I2CMSP::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT0;
            break;
        case EUSCI_B1_BASE:
            I2CMSP::instance = EUSCI_B1;
            I2CMSP::SDA[0] = {GPIO_PORT_P6};
            I2CMSP::SDA[1] = {GPIO_PIN4};
            I2CMSP::SCL[0] = {GPIO_PORT_P6};
            I2CMSP::SCL[1] = {GPIO_PIN5};
            I2CMSP::serial_interrupt = INT_EUSCIB1;
            I2CMSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT1;
            I2CMSP::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT1;
            break;
        case EUSCI_B2_BASE:
            I2CMSP::instance = EUSCI_B2;
            I2CMSP::SDA[0] = {GPIO_PORT_P3};
            I2CMSP::SDA[1] = {GPIO_PIN6};
            I2CMSP::SCL[0] = {GPIO_PORT_P3};
            I2CMSP::SCL[1] = {GPIO_PIN7};
            I2CMSP::serial_interrupt = INT_EUSCIB2;
            I2CMSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT2;
            I2CMSP::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT2;
            break;
        case EUSCI_B3_BASE:
            I2CMSP::instance = EUSCI_B3;
            I2CMSP::SDA[0] = {GPIO_PORT_P10};
            I2CMSP::SDA[1] = {GPIO_PIN2};
            I2CMSP::SCL[0] = {GPIO_PORT_P10};
            I2CMSP::SCL[1] = {GPIO_PIN3};
            I2CMSP::serial_interrupt = INT_EUSCIB3;
            I2CMSP::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT3;
            I2CMSP::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT3;
            break;
        default:
            puts("ERROR: invalid EUSCI base specification");
    }

    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SDA[0], SDA[1], GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SCL[0], SCL[1], GPIO_PRIMARY_MODULE_FUNCTION);

    if(mode == i2c_master){
        MAP_I2C_initMaster(base, &config);
        MAP_I2C_enableInterrupt(base, tx_interrupt);
        //MAP_I2C_enableInterrupt(base, rx_interrupt);
        MAP_I2C_enableInterrupt(base, EUSCI_B_I2C_NAK_INTERRUPT);

    }else if(mode == i2c_slave){
        I2CMSP::address = 0x48;
        MAP_I2C_initSlave(base, address, EUSCI_B_I2C_OWN_ADDRESS_OFFSET0, EUSCI_B_I2C_OWN_ADDRESS_ENABLE);
        MAP_I2C_enableInterrupt(base, rx_interrupt);
        MAP_I2C_enableInterrupt(base, tx_interrupt);
    }else printf("ERROR: mode must be 1 (i2c_master) or 0 (i2c_slave)");

    MAP_I2C_enableModule(base);
    //MAP_I2C_clearInterruptFlag(base, tx_interrupt + rx_interrupt + EUSCI_B_I2C_NAK_INTERRUPT);
    //MAP_Interrupt_enableInterrupt(serial_interrupt);
}

I2CMSP::~I2CMSP(){
    MAP_I2C_disableModule(I2CMSP::base);
}

bool I2CMSP::masterRead(uint8_t slave_address, uint8_t reg, uint8_t* rx_msg, int n_bytes){
    MAP_I2C_setSlaveAddress(base, slave_address);
    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);      // set transmit mode

    bool success = MAP_I2C_masterSendSingleByteWithTimeout(base, reg, temp_timeout);
    //MAP_I2C_masterSendSingleByteWithTimeout(base, reg, temp_timeout);
    //bool success = true;

    //while (!(MAP_SPI_getInterruptStatus(base, tx_interrupt)));
    int ii;
    for(ii = 0; ii < 1000; ii++){}     // delay

    if(success == true){
        puts("reading");
        MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);    // set receive mode
        MAP_I2C_masterReceiveStart(base);      // restart

        // read as many bytes are expected from the slave
        for(ii = 0; ii < n_bytes; ii++){
            rx_msg[ii] = MAP_I2C_masterReceiveSingleByte(base);
        }
        //MAP_I2C_masterReceiveMultiByteFinish(base);
        //success = MAP_I2C_masterReceiveMultiByteFinishWithTimeout(base, &result[n_bytes-1], temp_timeout);
        //if(success == false) puts("read error");
    }
    else puts("ERROR: I2C read error");

    return success;
}

void I2CMSP::masterSelectSlave(uint8_t slave_address_){
    // Begin a transmission sequence by transmitting the slave's address

    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);
    //MAP_I2C_setSlaveAddress(EUSCI_B0_BASE, SLAVE_ADDRESS);
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->I2CSA = slave_address_;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address
    puts("slave set");
}

void I2CMSP::masterSelectRegister(uint8_t reg){
    // Transmit the slave's register address
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave
}

void I2CMSP::masterWriteBytes(uint8_t* msg, int n_bytes){
    // Transmit n_bytes to the slave's register specified earlier followed by a stop condition
    int ii;
    for(ii = 0; ii < (n_bytes); ii++){
        while(!(instance->IFG & 2));    // wait until ready to transmit
        instance->IFG &= ~2;            // clear transmit interrupt flag
        instance->TXBUF = msg[ii];         // send data to slave
        puts("byte sent");
    }

    while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    puts("got here");
    instance->IFG &= ~8;            // clear STOP interrupt flag
    puts("last byte sent");
}

uint8_t I2CMSP::masterReadByte(uint8_t slave_address, uint8_t reg){
    uint8_t rx_msg;
    MAP_I2C_setSlaveAddress(base, slave_address);
    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);      // set transmit mode

    bool success = MAP_I2C_masterSendSingleByteWithTimeout(base, reg, temp_timeout);

    //while (!(MAP_SPI_getInterruptStatus(base, tx_interrupt)));
    int ii;
    for(ii = 0; ii < 1000; ii++){}     // delay

    if(success == true){
        //puts("reading");
        MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);    // set receive mode
        MAP_I2C_masterReceiveStart(base);      // restart

        rx_msg = MAP_I2C_masterReceiveSingleByte(base);
    }
    else puts("read error");

    return rx_msg;
}

bool I2CMSP::masterWrite(uint8_t slave_address, uint8_t reg, uint8_t* tx_msg, int n_bytes){
    //MAP_I2C_clearInterruptFlag(base, tx_interrupt);

    MAP_I2C_setSlaveAddress(base, slave_address);                // set slave address
    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);      // set to write mode

    bool success = MAP_I2C_masterSendSingleByteWithTimeout(base, reg, temp_timeout);
    success = MAP_I2C_masterSendSingleByteWithTimeout(base, tx_msg[0], temp_timeout);
    //while(MAP_I2C_masterIsStopSent(base));
    //MAP_I2C_masterSendMultiByteStart(base, reg);

    /*
    int i;
    for(i = 0; i < 1000; i++){}     // delay

    if(success == true){
        int ii;
        for(ii = 0; ii < n_bytes; ii++){
            MAP_I2C_masterSendSingleByte(base, tx_msg[ii]);
            //MAP_I2C_masterSendMultiByteNext(base, *tx_msg++);         // ** dereference pointer??
            //MAP_I2C_masterSendMultiByteNext(base, tx_msg[ii]);         // ** dereference pointer??
            puts("byte sent");
            //MAP_I2C_masterSendMultiByteStop(base);              // iteratively send bytes until all have been sent
            //MAP_I2C_clearInterruptFlag(base, tx_interrupt);
        }
        //MAP_I2C_masterSendMultiByteStop(base);
    }
    else{puts("write error!");}

    puts("done");
    */

    return success;
}

bool I2CMSP::slaveWrite(uint8_t reg, uint8_t*msg,  int n_bytes){
    return true;
}
