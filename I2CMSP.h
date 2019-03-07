/*
 * I2CSetup.h
 *
 *  Created on: Feb 19, 2019
 *      Author: bb
 */

#ifndef I2CMSP_H_
#define I2CMSP_H_

#include "msp.h"
#include "driverlib.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

extern bool i2c_master;
extern bool i2c_slave;

class I2CMSP
{
public:
    I2CMSP(bool mode_, uint32_t base_, const eUSCI_I2C_MasterConfig* config_);
    ~I2CMSP();

    // Function Prototypes
    void i2cMasterSelectSlave(uint8_t slave_address);
    void i2cMasterSelectRegister(uint8_t reg);
    void i2cMasterWriteBytes(uint8_t* msg, int n_bytes);

    bool i2cMasterRead(uint8_t slave_address, uint8_t reg, uint8_t* rx_msg,  int n_bytes);
    void i2cMasterWrite(uint8_t slave_address, uint8_t reg, uint8_t* tx_msg, int n_bytes);

    bool i2cSlaveWrite(uint8_t reg, uint8_t* msg,  int n_bytes);

    int temp_timeout;

private:
    uint32_t base;
    int mode;
    uint32_t address;
    EUSCI_B_Type* instance;
    eUSCI_I2C_MasterConfig config;
    int SDA[2];
    int SCL[2];
    uint32_t serial_interrupt;
    uint_fast16_t tx_interrupt;
    uint_fast16_t rx_interrupt;
    uint_fast16_t nak_interrupt;
};

#endif /* I2CMSP_H_ */
