#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/reg_base.h"

#include "mmio.h"
#include "i2c_reg_scan.h"

#define I2C0_BASE (DR_REG_I2C_EXT_BASE)
#define GPIO_BASE (DR_REG_GPIO_BASE)
#define IO_MUX_BASE (DR_REG_IO_MUX_BASE)

#define I2C_SCL_LOW_PERIOD_REG0      (I2C0_BASE + 0x00)
#define I2C_CTR_REG0                 (I2C0_BASE + 0x04)
#define I2C_SCL_HIGH_PERIOD_REG0     (I2C0_BASE + 0x38)
#define I2C_SDA_DUTY_REG0            (I2C0_BASE + 0x3c)
#define I2C_SCL_START_PERIOD_REG0    (I2C0_BASE + 0x40)
#define I2C_SCL_STOP_PERIOD_REG0     (I2C0_BASE + 0x44)
#define I2C_DATA_REG0                (I2C0_BASE + 0x1c)
#define I2C_INT_RAW_REG0             (I2C0_BASE + 0x20)
#define I2C_INT_CLR_REG0             (I2C0_BASE + 0x24)
#define I2C_CLK_CONF_REG0            (I2C0_BASE + 0x54)
#define I2C_COMD0_REG0               (I2C0_BASE + 0x58)
#define I2C_COMD1_REG0               (I2C0_BASE + 0x5c)
#define I2C_COMD2_REG0               (I2C0_BASE + 0x60)

#define IO_MUX_GPIO17_REG            (IO_MUX_BASE + 0x48)
#define IO_MUX_GPIO18_REG            (IO_MUX_BASE + 0x4c)

#define GPIO_ENABLE_W1TS_REG0        (GPIO_BASE + 0x24)
#define GPIO_FUNC17_OUT_SEL_CFG_REG0 (GPIO_BASE + 0x598)
#define GPIO_FUNC18_OUT_SEL_CFG_REG0 (GPIO_BASE + 0x59C)
#define GPIO_FUNC17_IN_SEL_CFG_REG0  (GPIO_BASE + 0x198)
#define GPIO_FUNC18_IN_SEL_CFG_REG0  (GPIO_BASE + 0x19C)

#define I2C_CTR_SDA_FORCE_OUT        MMIO_BIT(0)
#define I2C_CTR_SCL_FORCE_OUT        MMIO_BIT(1)
#define I2C_CTR_MS_MODE              MMIO_BIT(4)
#define I2C_CTR_TRANS_START          MMIO_BIT(5)
#define I2C_CTR_FSM_RST              MMIO_BIT(10)
#define I2C_CTR_CONF_UPGATE          MMIO_BIT(11)
#define I2C_CTR_RX_FIFO_RST          MMIO_BIT(12)
#define I2C_CTR_TX_FIFO_RST          MMIO_BIT(13)
#define I2C_CTR_FIFO_PRT_EN          MMIO_BIT(14)

#define I2C_INT_NACK_RAW             MMIO_BIT(10)
#define I2C_INT_TRANS_COMPLETE_RAW   MMIO_BIT(7)

#define I2C_CMD_RESTART              6U
#define I2C_CMD_WRITE                1U
#define I2C_CMD_READ                 3U
#define I2C_CMD_STOP                 2U
#define I2C_CMD_END                  4U

#define I2C_CMD_ACK_CHECK_EN         MMIO_BIT(8)
#define I2C_CMD_ACK_EXP              MMIO_BIT(9)
#define I2C_CMD_ACK_VALUE            MMIO_BIT(10)
#define I2C_CMD_OP_CODE_MASK         0x7U
#define I2C_CMD_OP_CODE_SHIFT        11

static void short_delay(void)
{
    for (volatile uint32_t index = 0; index < 200U; index++) {
        /* delay between MMIO operations */
    }
}

static uint32_t i2c_cmd(uint32_t opcode, uint32_t byte_num, uint32_t flags)
{
    return (byte_num & 0xFFU) |
           (flags & (0x7U << 8)) |
           ((opcode & I2C_CMD_OP_CODE_MASK) << I2C_CMD_OP_CODE_SHIFT);
}

static void i2c_reset_fsm_and_fifo(void)
{
    MMIO_SET(I2C_CTR_REG0, I2C_CTR_FSM_RST);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_FSM_RST);
    MMIO_SET(I2C_CTR_REG0, I2C_CTR_RX_FIFO_RST | I2C_CTR_TX_FIFO_RST);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_RX_FIFO_RST | I2C_CTR_TX_FIFO_RST);
}

static void i2c0_route_pins(void)
{
    MMIO_SET(GPIO_ENABLE_W1TS_REG0, MMIO_BIT(17) | MMIO_BIT(18));

    MMIO_WRITE(IO_MUX_GPIO17_REG,
               (MMIO_READ(IO_MUX_GPIO17_REG) & ~(0x7U << 12)) | (0U << 12));
    MMIO_WRITE(IO_MUX_GPIO18_REG,
               (MMIO_READ(IO_MUX_GPIO18_REG) & ~(0x7U << 12)) | (0U << 12));

    MMIO_WRITE(GPIO_FUNC17_OUT_SEL_CFG_REG0, 90U);
    MMIO_WRITE(GPIO_FUNC18_OUT_SEL_CFG_REG0, 89U);

    MMIO_WRITE(GPIO_FUNC17_IN_SEL_CFG_REG0,
               (MMIO_READ(GPIO_FUNC17_IN_SEL_CFG_REG0) & ~0x3FU) | 17U);
    MMIO_WRITE(GPIO_FUNC18_IN_SEL_CFG_REG0,
               (MMIO_READ(GPIO_FUNC18_IN_SEL_CFG_REG0) & ~0x3FU) | 18U);
}

static void i2c0_init_reg(void)
{
    MMIO_WRITE(I2C_INT_CLR_REG0, 0xFFFFFU);

    MMIO_WRITE(I2C_SCL_LOW_PERIOD_REG0, 200U);
    MMIO_WRITE(I2C_SCL_HIGH_PERIOD_REG0, 200U);
    MMIO_WRITE(I2C_SDA_DUTY_REG0, 100U);
    MMIO_WRITE(I2C_SCL_START_PERIOD_REG0, 100U);
    MMIO_WRITE(I2C_SCL_STOP_PERIOD_REG0, 100U);

    MMIO_WRITE(I2C_CLK_CONF_REG0, MMIO_BIT(21));

    MMIO_WRITE(I2C_CTR_REG0,
               I2C_CTR_SDA_FORCE_OUT |
               I2C_CTR_SCL_FORCE_OUT |
               I2C_CTR_MS_MODE |
               I2C_CTR_FIFO_PRT_EN);

    MMIO_SET(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);

    i2c_reset_fsm_and_fifo();
}

static void i2c_print_registers(void)
{
    printf("I2C0_BASE = 0x%08" PRIx32 "\n", (uint32_t)I2C0_BASE);
    printf("  CTR      = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(I2C_CTR_REG0));
    printf("  CLKDIV   = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(I2C_CLK_CONF_REG0));
    printf("  INT_RAW  = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(I2C_INT_RAW_REG0));
}

static int i2c_probe_address(uint8_t addr7)
{
    uint8_t addr_write = (uint8_t)(addr7 << 1);
    uint32_t int_raw;
    uint32_t timeout;

    i2c_reset_fsm_and_fifo();
    MMIO_WRITE(I2C_INT_CLR_REG0, 0xFFFFFU);

    MMIO_WRITE(I2C_DATA_REG0, addr_write);

    MMIO_WRITE(I2C_COMD0_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
    MMIO_WRITE(I2C_COMD1_REG0, i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD2_REG0, i2c_cmd(I2C_CMD_STOP, 0, 0));

    short_delay();
    MMIO_SET(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);
    MMIO_SET(I2C_CTR_REG0, I2C_CTR_TRANS_START);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_TRANS_START);

    for (timeout = 0; timeout < 2000U; timeout++) {
        int_raw = MMIO_READ(I2C_INT_RAW_REG0);
        if ((int_raw & I2C_INT_NACK_RAW) != 0U) {
            MMIO_WRITE(I2C_INT_CLR_REG0, I2C_INT_NACK_RAW);
            return 0;
        }
        if ((int_raw & I2C_INT_TRANS_COMPLETE_RAW) != 0U) {
            MMIO_WRITE(I2C_INT_CLR_REG0, I2C_INT_TRANS_COMPLETE_RAW);
            return 1;
        }
        if ((timeout % 100U) == 0U) {
            vTaskDelay(1);
        }
    }

    printf("  probe 0x%02X timeout, INT_RAW=0x%08" PRIx32 "\n",
           (unsigned int)addr7,
           (uint32_t)MMIO_READ(I2C_INT_RAW_REG0));
    return 0;
}

void i2c_reg_scan_run(void)
{
    printf("\n[Lab 02] I2C register-level scan\n");
    printf("  SCL = GPIO18, SDA = GPIO17 (board signal plan)\n");

    i2c0_route_pins();
    i2c0_init_reg();
    i2c_print_registers();

    printf("  Scanning 7-bit addresses 0x01..0x7F\n");

    for (uint16_t addr = 1; addr < 128; addr++) {
        if (i2c_probe_address((uint8_t)addr)) {
            printf("  FOUND 7-bit address 0x%02X (write 0x%02X, read 0x%02X)\n",
                   (unsigned int)addr,
                   (unsigned int)(addr << 1),
                   (unsigned int)((addr << 1) | 1U));
        }
    }

    printf("  I2C scan finished.\n");
}
