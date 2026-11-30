/*
 * I2CSetup.h
 *
 *  Created on: Feb 19, 2019
 *      Author: bb
 */

#ifndef MSP432I2C_H_
#define MSP432I2C_H_

#include "msp.h"
#include "driverlib.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include <MSP432I2C.h>

//TODO figure out how to include ISRs for the I2C receive interrupts within the class for slave reads

extern bool i2c_master;
extern bool i2c_slave;
extern uint8_t default_MSP432_address;

class MSP432I2C {
public:
    MSP432I2C();
    MSP432I2C(uint32_t base_, const eUSCI_I2C_MasterConfig* config_, bool mode_);
    ~MSP432I2C();

    // Methods
    void masterWriteStart(void);
    void masterWriteStop(void);
    void masterSelectSlave(uint8_t slave_address_);
    void masterSelectRegister(uint8_t reg);
    void i2cMasterWrite(uint8_t slave_address, uint8_t register_address, uint8_t tx_byte);
    void i2cMasterWrite(uint8_t slave_address, uint8_t register_address, uint8_t* tx_bytes, int n_tx_bytes);
    void masterWriteRepeated(uint8_t slave_address_);         // TODO
    void masterWriteRepeatedMulti(void);    // TODO


    uint8_t i2cMasterRead(uint8_t slave_address, uint8_t register_address);
    void i2cMasterRead(uint8_t slave_address, uint8_t register_address, uint8_t* rx_bytes, int n_rx_bytes);
    void slaveWrite(uint8_t reg, uint8_t* tx_msg,  int n_bytes);

    // Non-Standard I2C Methods
    void masterWriteByte(uint8_t byte);
    void masterWriteAsRead(uint8_t byte);
    uint8_t masterReadRegister(uint8_t reg);

    // Members
    int temp_timeout;

    // Accessors
    uint8_t getSlaveAddress(void);
    uint32_t getBase(void);
    EUSCI_B_Type* getInstance(void);

private:
    uint32_t base;
    int mode;
    uint8_t device_address;
    uint8_t slave_address;
    EUSCI_B_Type* p_bus;
    eUSCI_I2C_MasterConfig config;
    int SDA[2];
    int SCL[2];
    uint32_t serial_interrupt;
    uint_fast16_t tx_interrupt;
    uint_fast16_t rx_interrupt;
    uint_fast16_t nak_interrupt;
};

#endif /* MSP432I2C_H_ */
