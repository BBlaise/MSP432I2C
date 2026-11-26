/*
 * MSP432I2C.cpp
 *
 *  Created on: Feb 19, 2019
 *      Author: bb
 */

#include "MSP432I2C.h"

extern bool i2c_master = 1;
extern bool i2c_slave = 0;
extern uint8_t default_MSP432_address = 0x48;

// Leave peripheral setup to the configured constructor.
MSP432I2C::MSP432I2C(){};
// Select the pins and configure the eUSCI peripheral for master or slave mode.
MSP432I2C::MSP432I2C(uint32_t base_, const eUSCI_I2C_MasterConfig* config_, bool mode_){
    MSP432I2C::device_address = default_MSP432_address;
    MSP432I2C::base = base_;
    MSP432I2C::mode = mode_;
    MSP432I2C::config = *config_;
    MSP432I2C::temp_timeout = 1000;
    MSP432I2C::nak_interrupt = EUSCI_B_I2C_NAK_INTERRUPT;

    //switch case to change SDA and SCK depending on base
    switch(base){
    //TODO: add Ax instantiations
        case EUSCI_B0_BASE:
            MSP432I2C::instance = EUSCI_B0;
            MSP432I2C::SDA[0] = {GPIO_PORT_P1};
            MSP432I2C::SDA[1] = {GPIO_PIN6};
            MSP432I2C::SCL[0] = {GPIO_PORT_P1};
            MSP432I2C::SCL[1] = {GPIO_PIN7};
            MSP432I2C::serial_interrupt = INT_EUSCIB0;
            MSP432I2C::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT0;
            MSP432I2C::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT0;
            break;
        case EUSCI_B1_BASE:
            MSP432I2C::instance = EUSCI_B1;
            MSP432I2C::SDA[0] = {GPIO_PORT_P6};
            MSP432I2C::SDA[1] = {GPIO_PIN4};
            MSP432I2C::SCL[0] = {GPIO_PORT_P6};
            MSP432I2C::SCL[1] = {GPIO_PIN5};
            MSP432I2C::serial_interrupt = INT_EUSCIB1;
            MSP432I2C::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT1;
            MSP432I2C::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT1;
            break;
        case EUSCI_B2_BASE:
            MSP432I2C::instance = EUSCI_B2;
            MSP432I2C::SDA[0] = {GPIO_PORT_P3};
            MSP432I2C::SDA[1] = {GPIO_PIN6};
            MSP432I2C::SCL[0] = {GPIO_PORT_P3};
            MSP432I2C::SCL[1] = {GPIO_PIN7};
            MSP432I2C::serial_interrupt = INT_EUSCIB2;
            MSP432I2C::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT2;
            MSP432I2C::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT2;
            break;
        case EUSCI_B3_BASE:
            MSP432I2C::instance = EUSCI_B3;
            MSP432I2C::SDA[0] = {GPIO_PORT_P10};
            MSP432I2C::SDA[1] = {GPIO_PIN2};
            MSP432I2C::SCL[0] = {GPIO_PORT_P10};
            MSP432I2C::SCL[1] = {GPIO_PIN3};
            MSP432I2C::serial_interrupt = INT_EUSCIB3;
            MSP432I2C::tx_interrupt = EUSCI_B_I2C_TRANSMIT_INTERRUPT3;
            MSP432I2C::rx_interrupt = EUSCI_B_I2C_RECEIVE_INTERRUPT3;
            break;
        default:
            puts("ERROR: invalid EUSCI base specification");
    }

    // Route the selected GPIO pins to the eUSCI peripheral.
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SDA[0], SDA[1], GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(SCL[0], SCL[1], GPIO_PRIMARY_MODULE_FUNCTION);

    // Apply the selected mode before enabling the I2C module.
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

// Disable the I2C peripheral when the object is destroyed.
MSP432I2C::~MSP432I2C(){
    MAP_I2C_disableModule(MSP432I2C::base);
}

// Send START and wait until the controller clears the request.
void MSP432I2C::masterWriteStart(){
    MAP_I2C_masterSendStart(base);
    while(MAP_I2C_masterIsStartSent(base) == EUSCI_B_I2C_SENDING_START);
}

// Send STOP, wait for it to complete, and clear its flag.
void MSP432I2C::masterWriteStop(){
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

// Cache the target address and program it into the peripheral.
void MSP432I2C::masterSelectSlave(uint8_t slave_address_){
    slave_address = slave_address_;

    MAP_I2C_setSlaveAddress(base, slave_address);       // option 1

    //instance->I2CSA = slave_address_;    // set slave address (option 2)
}

// Wait for the transmit buffer, then queue the target register address.
void MSP432I2C::masterSelectRegister(uint8_t reg){
    // Transmit the slave's register address
    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave
}

// Write a register address and one data byte in a single transaction.
void MSP432I2C::masterWrite(uint8_t slave_address_, uint8_t reg, uint8_t tx_msg){
    slave_address = slave_address_;

    instance->I2CSA = slave_address;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address

    //for(int jj = 0; jj < 1000; jj++){}

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    //for(int jj = 0; jj < 1000; jj++){}

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = tx_msg;         // send data to slave

    while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

// Write a register address followed by the caller's data bytes.
void MSP432I2C::masterWriteMulti(uint8_t slave_address_, uint8_t reg, uint8_t* tx_msg, int n_bytes){
    slave_address = slave_address_;

    MAP_I2C_setMode(base, EUSCI_B_I2C_TRANSMIT_MODE);
    MAP_I2C_setSlaveAddress(base, slave_address);

    while(MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);

    // Keep the transaction open while sending the register address and payload.
    MAP_I2C_masterSendMultiByteStart(base, reg);
    for(int ii = 0; ii < n_bytes; ii++){
        MAP_I2C_masterSendMultiByteNext(base, tx_msg[ii]);
    }
    MAP_I2C_masterSendMultiByteStop(base);
}

// Select a register and use a repeated START to receive one byte.
uint8_t MSP432I2C::masterRead(uint8_t slave_address, uint8_t reg){
    uint8_t rx_msg;

    instance->I2CSA = slave_address;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    //for(int jj = 0; jj < 1000; jj++);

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

// Select a register and use a repeated START to receive multiple bytes.
void MSP432I2C::masterReadMulti(uint8_t slave_address_, uint8_t reg, uint8_t* rx_msg, int n_bytes){
    slave_address = slave_address_;

    while (MAP_I2C_masterIsStopSent(base) == EUSCI_B_I2C_SENDING_STOP);

    instance->I2CSA = slave_address;   // set slave address
    instance->CTLW0 |= 0x0010;     // enable transmitter
    instance->CTLW0 |= 0x0002;     // generate START and send slave address

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    //for(int jj = 0; jj < 10; jj++){}

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 &= ~0x0010;     // enable receiver
    instance->CTLW0 |= 0x0002;      // generate RESTART and send slave address
    while(instance->CTLW0 & 2);     // wait until restart is sent

     // Request STOP before reading the final byte so the controller can end the transfer.
     for(int ii = 0; ii < n_bytes; ii++){
         if(ii == (n_bytes-1)){
             instance->CTLW0 |= 0x0004; // setup to generate STOP after last byte is received
         }

         for(int jj = 0; jj < 1000; jj++){}
         while(!(instance->IFG & 1))            // wait until byte is received
         for(int jj = 0; jj < 1000; jj++){}
         rx_msg[ii] = instance->RXBUF;

         instance->IFG &= ~1;           // clear receive interrupt flag
         while(instance->CTLW0 & 4)     // wait until stop is sent
         instance->IFG &= ~8;           // clear STOP interrupt flag
     }
}

// Use the argument as the target address for a write transaction with no payload.
void MSP432I2C::masterWriteByte(uint8_t byte){
    // Byte should be 7 bits at most to allow one bit for read or write
    instance->I2CSA = byte;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address
    while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

// Use the argument as the target address and request START and STOP in receive mode.
void MSP432I2C::masterWriteAsRead(uint8_t byte){
    // Byte should be 7 bits at most to allow one bit for read or write
    instance->I2CSA = byte;    // set slave address
    instance->CTLW0 &= ~0x0010;     // enable receiver
    instance->CTLW0 |= 0x0002;      // generate START and send slave address
    //while(!(instance->IFG & 2));    // wait until last transmit is done
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->CTLW0 |= 0x0004;      // send STOP
    //while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag
}

// Set the target address from reg and wait for a byte without issuing START.
uint8_t MSP432I2C::masterReadRegister(uint8_t reg){
    uint8_t rx_msg;

    /*
    instance->I2CSA = reg;    // set slave address
    instance->CTLW0 |= 0x0010;      // enable transmitter
    instance->CTLW0 |= 0x0002;      // generate START and send slave address

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    instance->TXBUF = reg;      // send memory address to slave

    while(!(instance->IFG & 2));    // wait until ready to transmit
    instance->IFG &= ~2;            // clear transmit interrupt flag
    */

    instance->I2CSA = reg;    // set slave address
    instance->CTLW0 &= ~0x0010;     // enable receiver
    //instance->CTLW0 |= 0x0002;      // generate RESTART and send slave address

    //while(instance->CTLW0 & 2);     // wait until restart is sent
    instance->CTLW0 |= 0x0004;      // setup to generate STOP after byte is received

    while(!(instance->IFG & 1));    // wait until data is received
    rx_msg = instance->RXBUF;        // read the received data
    instance->IFG &= ~1;            // clear receive interrupt flag
    while(instance->CTLW0 & 4);     // wait until STOP is sent
    instance->IFG &= ~8;            // clear STOP interrupt flag

    return rx_msg;
}

// Provide a placeholder for slave-mode transmission.
void MSP432I2C::slaveWrite(uint8_t reg, uint8_t*msg,  int n_bytes){}

// Return the cached target address.
uint8_t MSP432I2C::getSlaveAddress(void){return slave_address;}
// Return the peripheral base address.
uint32_t MSP432I2C::getBase(void){return base;}
// Return the peripheral register pointer.
EUSCI_B_Type* MSP432I2C::getInstance(void){return instance;}
