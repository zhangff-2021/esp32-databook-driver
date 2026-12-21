#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DATABOOK_I2C_SCAN_MAX_ADDRESSES 127U

typedef struct {
    uint8_t addr7;
    uint8_t addr_write;
    uint8_t addr_read;
} databook_i2c_found_t;

typedef struct {
    uintptr_t base;
    uint8_t sda_gpio;
    uint8_t scl_gpio;
    bool initialized;
} databook_i2c_dev_t;

typedef enum {
    DATABOOK_I2C_OK = 0,
    DATABOOK_I2C_ERR_INVALID_ARG = -1,
    DATABOOK_I2C_ERR_NOT_READY = -2,
    DATABOOK_I2C_ERR_NACK = -3,
    DATABOOK_I2C_ERR_TIMEOUT = -4,
    DATABOOK_I2C_ERR_BUS = -5,
    DATABOOK_I2C_ERR_RX_FIFO = -6,
} databook_i2c_err_t;

void databook_i2c_default_config(databook_i2c_dev_t *dev);
int databook_i2c_init(databook_i2c_dev_t *dev);
uint32_t databook_i2c_dump_registers(const databook_i2c_dev_t *dev);
int databook_i2c_probe_address(const databook_i2c_dev_t *dev, uint8_t addr7);
int databook_i2c_write_reg8(const databook_i2c_dev_t *dev,
                            uint8_t addr7,
                            uint8_t reg,
                            uint8_t value);
int databook_i2c_read_reg8(const databook_i2c_dev_t *dev,
                           uint8_t addr7,
                           uint8_t reg,
                           uint8_t *value);
size_t databook_i2c_scan(const databook_i2c_dev_t *dev,
                         databook_i2c_found_t *found,
                         size_t max_count);

#ifdef __cplusplus
}
#endif
