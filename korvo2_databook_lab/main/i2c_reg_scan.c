#include <stdio.h>
#include <inttypes.h>

#include "databook_i2c.h"
#include "i2c_reg_scan.h"

#define ES8311_I2C_ADDR7          0x18U
#define ES8311_CHIP_ID1_REG       0xFDU
#define ES8311_CHIP_ID2_REG       0xFEU
#define ES8311_CHIP_ID1_EXPECTED  0x83U
#define ES8311_CHIP_ID2_EXPECTED  0x11U

static databook_i2c_dev_t s_i2c;

static const char *i2c_result_name(int result)
{
    switch (result) {
    case DATABOOK_I2C_OK:
        return "OK";
    case DATABOOK_I2C_ERR_INVALID_ARG:
        return "INVALID_ARG";
    case DATABOOK_I2C_ERR_NOT_READY:
        return "NOT_READY";
    case DATABOOK_I2C_ERR_NACK:
        return "NACK";
    case DATABOOK_I2C_ERR_TIMEOUT:
        return "TIMEOUT";
    case DATABOOK_I2C_ERR_BUS:
        return "BUS_ERROR";
    case DATABOOK_I2C_ERR_RX_FIFO:
        return "RX_FIFO_EMPTY";
    default:
        return "UNKNOWN";
    }
}

void i2c_reg_scan_run(void)
{
    databook_i2c_found_t found[DATABOOK_I2C_SCAN_MAX_ADDRESSES];
    size_t count;
    size_t index;

    printf("\n[Lab 02] I2C register-level scan\n");
    printf("  databook_i2c SDK scan\n");

    databook_i2c_default_config(&s_i2c);
    if (databook_i2c_init(&s_i2c) != 0) {
        printf("  I2C SDK init failed\n");
        return;
    }

    printf("  SCL = GPIO%d, SDA = GPIO%d\n", s_i2c.scl_gpio, s_i2c.sda_gpio);
    databook_i2c_dump_registers(&s_i2c);

    printf("  Scanning 7-bit addresses 0x01..0x7F\n");
    count = databook_i2c_scan(&s_i2c, found, sizeof(found) / sizeof(found[0]));
    for (index = 0; index < count; index++) {
        printf("  FOUND 7-bit address 0x%02" PRIx8
               " (write 0x%02" PRIx8 ", read 0x%02" PRIx8 ")\n",
               found[index].addr7,
               found[index].addr_write,
               found[index].addr_read);
    }

    printf("  I2C scan finished.\n");

    printf("\n[Lab 03] ES8311 ID read\n");
    printf("  repeated START + READ + RX FIFO\n");
    for (index = 0; index < 3U; index++) {
        uint8_t id1;
        uint8_t id2;
        int result1;
        int result2;

        result1 = databook_i2c_read_reg8(
            &s_i2c, ES8311_I2C_ADDR7, ES8311_CHIP_ID1_REG, &id1);
        if (result1 != DATABOOK_I2C_OK) {
            printf("  read ID1(0xFD) failed: %s (%d)\n",
                   i2c_result_name(result1), result1);
            return;
        }

        result2 = databook_i2c_read_reg8(
            &s_i2c, ES8311_I2C_ADDR7, ES8311_CHIP_ID2_REG, &id2);
        if (result2 != DATABOOK_I2C_OK) {
            printf("  read ID2(0xFE) failed: %s (%d)\n",
                   i2c_result_name(result2), result2);
            return;
        }

        printf("  sample %" PRIu32 ": ID1(0xFD)=0x%02" PRIx8
               ", ID2(0xFE)=0x%02" PRIx8 "\n",
               (uint32_t)index + 1U, id1, id2);

        if (id1 != ES8311_CHIP_ID1_EXPECTED ||
            id2 != ES8311_CHIP_ID2_EXPECTED) {
            printf("  unexpected ID: expected ID1=0x%02X, ID2=0x%02X\n",
                   ES8311_CHIP_ID1_EXPECTED, ES8311_CHIP_ID2_EXPECTED);
            return;
        }
    }

    printf("  ES8311 ID matched and stayed stable for 3 samples.\n");
}
