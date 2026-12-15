#include <stdio.h>
#include <inttypes.h>

#include "databook_i2c.h"
#include "i2c_reg_scan.h"

static databook_i2c_dev_t s_i2c;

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
}
