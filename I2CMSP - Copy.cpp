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

void delay(int t){
    for(int ii = 0; ii < t; ii++){}
}

I2CMSP::I2CMSP(){};
I2CMSP::I2CMSP(uint32_t base_, const eUSCI_I2C_MasterConfig* config_, bool mode_){
    I2CMSP::device_address = default_MSP432_address;
    I2CMSP::base = base_;
    I2CMSP::mode = mode_;
    I2CMSP::config = *config_;
    I2CMSP::temp_timeout = 1000;
    I2CMSP::nak_interrupt = EUSCI_B_I2C_NAK_INTERRUPT;

    //switch case to change SDA and SCK depending on base
    switch(base){
    //TODO: add Ax instantiations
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
        MAP_I2C_enableInterrupt(base, rx_interrupt);
        MAP_I2C_enableInterrupt(base, EUSCI_B_I2C_NAK_INTERRUPT);

    }else if(mode == i2c_slave){
        device_address = 0x48;
        MAP_I2C_initSlave(base, device_address, EUSCI_B_I2C_OWN_ADDRESS_OFFSET0, EUSCI_B_I2C_OWN_ADDRESS_ENABLE);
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

void I2CMSP::masterWriteStart(){
    MAP_I2C_masterSendStart(base);
    while(MAP_I2C_masterIsStartSent(base) == EUSCI_B_I2C_SENDING_START);
}

void I2CMSP::masterWriteStop(){
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

void I2CMSP::masterSelectSlave(uint8_t slave_address_){
    slave_address = slave_address_;

    MAP_I2C_setSlaveAddress(base, slave_address);       // option 1

    //instance->I2CSA = slave_address_;    // set slave address (option 2)
}

void I2CMSP::masterSelectRegister(uint8_t reg){
    // Transmit the slave's register address
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave
}

void I2CMSP::masterWrite(uint8_t slave_address_, uint8_t reg, uint8_t tx_msg){
    slave_address = slave_address_;

    instance->I2CSA = slave_address;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = tx_msg;         // send data to slave

    while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

void I2CMSP::masterWriteMulti(uint8_t slave_address_, uint8_t reg, uint8_t* tx_msg, int n_bytes){
    slave_address = slave_address_;

    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);
    MAP_I2C_setSlaveAddress(base, slave_address);

    //while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);
    //MAP_I2C_masterSendSingleByte(base, reg);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);

    puts("start");

    ///*
    //MAP_I2C_masterSendStart(base);
    //MAP_I2C_masterSendMultiByteStart(base, tx_msg[0]);
    MAP_I2C_masterSendMultiByteStart(base, reg);
    //puts("one");
    for(int ii = 0; ii < n_bytes; ii++){
        //puts("two");
        //delay(10000);
        MAP_I2C_masterSendMultiByteNext(base, tx_msg[ii]);
        //puts("three");
    }
    //puts("four");
    MAP_I2C_masterSendMultiByteStop(base);
    //MAP_I2C_masterSendMultiByteFinish(base, tx_msg[n_bytes-1]);
    //instance->IFG &= ~8;            // clear STOP interrupt flag
    //*/

    puts("done");
}

uint8_t I2CMSP::masterRead(uint8_t slave_address, uint8_t reg){
    uint8_t rx_msg;

    instance->I2CSA = slave_address;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 &= ~0x0010;     // enable receiver
    instance->CTLW0 |= 0x0002;      // generate RESTART and send slave address

    while(instance->CTLW0 & 2);     // wait until restart is sent
    instance->CTLW0 |= 0x0004;      // setup to generate STOP after byte is received

    while(!(instance->IFG & 1));    // wait until data is received
    rx_msg = instance->RXBUF;        // read the received data
    instance->IFG &= ~1;            // clear receive interrupt flag
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag

    return rx_msg;
}

void I2CMSP::masterReadMulti(uint8_t slave_address_, uint8_t reg, uint8_t* rx_msg, int n_bytes){
    slave_address = slave_address_;

    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);
    MAP_I2C_setSlaveAddress(base, slave_address);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);

    ///*
    // Option 1: Register sent first then reception (with single) Works!
    MAP_I2C_masterSendSingleByte(base, reg);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterReceiveStart(base);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveSingle(base);       // (MSByte) correct but backwards
        //rx_msg[(n_bytes-1) - ii] = MAP_I2C_masterReceiveSingle(base);       // (LSByte first) works but shouldn't
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    //*/

    /*
    // Option 2: Register sent first then reception (with multi)
    MAP_I2C_masterSendSingleByte(base, reg);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterReceiveStart(base);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    */

    /*
    // Option 3: with Finish (receive last byte and send STOP)
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterSendMultiByteStart(base, reg);
    for(int ii = 0; ii < (n_bytes-1); ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    rx_msg[n_bytes-1] = MAP_I2C_masterReceiveMultiByteFinish(base);
    */

    /*
    // Option 4: With Stop (send STOP separately after last byte is received)
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterSendMultiByteStart(base, reg);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    */
}

void I2CMSP::masterReadMulti(uint8_t slave_address_, uint8_t reg, uint8_t* rx_msg, int n_bytes){
    slave_address = slave_address_;

    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);
    MAP_I2C_setSlaveAddress(base, slave_address);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);

    ///*
    // Option 1: Register sent first then reception (with single) Works!
    MAP_I2C_masterSendSingleByte(base, reg);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterReceiveStart(base);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveSingle(base);       // (MSByte) correct but backwards
        //rx_msg[(n_bytes-1) - ii] = MAP_I2C_masterReceiveSingle(base);       // (LSByte first) works but shouldn't
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    //*/

    /*
    // Option 2: Register sent first then reception (with multi)
    MAP_I2C_masterSendSingleByte(base, reg);
    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterReceiveStart(base);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    */

    /*
    // Option 3: with Finish (receive last byte and send STOP)
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterSendMultiByteStart(base, reg);
    for(int ii = 0; ii < (n_bytes-1); ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    rx_msg[n_bytes-1] = MAP_I2C_masterReceiveMultiByteFinish(base);
    */

    /*
    // Option 4: With Stop (send STOP separately after last byte is received)
    MAP_I2C_setMode(base, EUSCI_B_I2C_RECEIVE_MODE);
    MAP_I2C_masterSendMultiByteStart(base, reg);
    for(int ii = 0; ii < n_bytes; ii++){
        rx_msg[ii] = MAP_I2C_masterReceiveMultiByteNext(base);
    }
    MAP_I2C_masterReceiveMultiByteStop(base);
    */
}
void I2CMSP::slaveWrite(uint8_t reg, uint8_t*msg,  int n_bytes){
}

uint8_t I2CMSP::getSlaveAddress(void){
    return slave_address;
}
