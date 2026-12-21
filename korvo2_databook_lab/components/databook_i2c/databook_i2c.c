#include <inttypes.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_sig_map.h"
#include "soc/reg_base.h"

#include "databook_i2c.h"
#include "mmio.h"

#define I2C0_BASE                    (DR_REG_I2C_EXT_BASE)
#define GPIO_BASE                    (DR_REG_GPIO_BASE)
#define IO_MUX_BASE                  (DR_REG_IO_MUX_BASE)
#define SYSTEM_BASE                  (DR_REG_SYSTEM_BASE)

#define SYSTEM_PERIP_CLK_EN0_REG0    (SYSTEM_BASE + 0x18)
#define SYSTEM_PERIP_RST_EN0_REG0    (SYSTEM_BASE + 0x20)

#define I2C_SCL_LOW_PERIOD_REG0      (I2C0_BASE + 0x00)
#define I2C_CTR_REG0                 (I2C0_BASE + 0x04)
#define I2C_SR_REG0                  (I2C0_BASE + 0x08)
#define I2C_TO_REG0                  (I2C0_BASE + 0x0c)
#define I2C_FIFO_ST_REG0             (I2C0_BASE + 0x14)
#define I2C_FIFO_CONF_REG0           (I2C0_BASE + 0x18)
#define I2C_DATA_REG0                (I2C0_BASE + 0x1c)
#define I2C_INT_RAW_REG0             (I2C0_BASE + 0x20)
#define I2C_INT_CLR_REG0             (I2C0_BASE + 0x24)
#define I2C_SDA_HOLD_REG0            (I2C0_BASE + 0x30)
#define I2C_SDA_SAMPLE_REG0          (I2C0_BASE + 0x34)
#define I2C_SCL_HIGH_PERIOD_REG0     (I2C0_BASE + 0x38)
#define I2C_SCL_START_HOLD_REG0      (I2C0_BASE + 0x40)
#define I2C_SCL_RSTART_SETUP_REG0    (I2C0_BASE + 0x44)
#define I2C_SCL_STOP_HOLD_REG0       (I2C0_BASE + 0x48)
#define I2C_SCL_STOP_SETUP_REG0      (I2C0_BASE + 0x4c)
#define I2C_CLK_CONF_REG0            (I2C0_BASE + 0x54)
#define I2C_COMD0_REG0               (I2C0_BASE + 0x58)
#define I2C_COMD1_REG0               (I2C0_BASE + 0x5c)
#define I2C_COMD2_REG0               (I2C0_BASE + 0x60)
#define I2C_COMD3_REG0               (I2C0_BASE + 0x64)
#define I2C_COMD4_REG0               (I2C0_BASE + 0x68)
#define I2C_COMD5_REG0               (I2C0_BASE + 0x6c)
#define I2C_COMD6_REG0               (I2C0_BASE + 0x70)
#define I2C_COMD7_REG0               (I2C0_BASE + 0x74)
#define I2C_SCL_ST_TIME_OUT_REG0     (I2C0_BASE + 0x78)
#define I2C_SCL_MAIN_ST_TIME_OUT_REG0 (I2C0_BASE + 0x7c)
#define I2C_SCL_SP_CONF_REG0         (I2C0_BASE + 0x80)

#define IO_MUX_GPIO17_REG            (IO_MUX_BASE + 0x48)
#define IO_MUX_GPIO18_REG            (IO_MUX_BASE + 0x4c)

#define GPIO_PIN17_REG0              (GPIO_BASE + 0xB8)
#define GPIO_PIN18_REG0              (GPIO_BASE + 0xBC)
#define GPIO_ENABLE_W1TS_REG0        (GPIO_BASE + 0x24)
#define GPIO_FUNC17_OUT_SEL_CFG_REG0 (GPIO_BASE + 0x598)
#define GPIO_FUNC18_OUT_SEL_CFG_REG0 (GPIO_BASE + 0x59C)
#define GPIO_FUNC89_IN_SEL_CFG_REG0  (GPIO_BASE + 0x2B8)
#define GPIO_FUNC90_IN_SEL_CFG_REG0  (GPIO_BASE + 0x2BC)

#define I2C_EXT0_CLK_EN              MMIO_BIT(7)

#define I2C_CTR_SDA_FORCE_OUT        MMIO_BIT(0)
#define I2C_CTR_SCL_FORCE_OUT        MMIO_BIT(1)
#define I2C_CTR_MS_MODE              MMIO_BIT(4)
#define I2C_CTR_TRANS_START          MMIO_BIT(5)
#define I2C_CTR_FSM_RST              MMIO_BIT(10)
#define I2C_CTR_CONF_UPGATE          MMIO_BIT(11)

#define I2C_FIFO_RX_FIFO_RST         MMIO_BIT(12)
#define I2C_FIFO_TX_FIFO_RST         MMIO_BIT(13)
#define I2C_FIFO_PRT_EN              MMIO_BIT(14)

#define I2C_INT_ARBITRATION_LOST_RAW MMIO_BIT(5)
#define I2C_INT_TRANS_COMPLETE_RAW   MMIO_BIT(7)
#define I2C_INT_TIME_OUT_RAW         MMIO_BIT(8)
#define I2C_INT_NACK_RAW             MMIO_BIT(10)
#define I2C_SCL_ST_TO_RAW            MMIO_BIT(13)
#define I2C_SCL_MAIN_ST_TO_RAW       MMIO_BIT(14)

#define I2C_SR_RXFIFO_CNT_SHIFT      8
#define I2C_SR_RXFIFO_CNT_MASK       MMIO_BITS(8, 13)

#define I2C_CTR_BASE_VALUE \
    (I2C_CTR_SDA_FORCE_OUT | I2C_CTR_SCL_FORCE_OUT | I2C_CTR_MS_MODE)

#define I2C_CMD_RESTART              6U
#define I2C_CMD_WRITE                1U
#define I2C_CMD_READ                 3U
#define I2C_CMD_STOP                 2U
#define I2C_CMD_END                  4U

#define I2C_CMD_ACK_CHECK_EN         MMIO_BIT(8)
#define I2C_CMD_ACK_VALUE            MMIO_BIT(10)
#define I2C_CMD_OP_CODE_MASK         0x7U
#define I2C_CMD_OP_CODE_SHIFT        11

static void short_delay(void)
{
    volatile uint32_t index = 3U;

    while (index > 0U) {
        index--;
        MMIO_READ(I2C_CTR_REG0);
    }
}

static uint32_t i2c_cmd(uint32_t opcode, uint32_t byte_num, uint32_t flags)
{
    return (byte_num & 0xFFU) |
           (flags & (0x7U << 8)) |
           ((opcode & I2C_CMD_OP_CODE_MASK) << I2C_CMD_OP_CODE_SHIFT);
}

static void i2c_clear_interrupts(void)
{
    MMIO_WRITE(I2C_INT_CLR_REG0, 0xFFFFFU);
}

static void i2c_reset_fsm_and_fifo(void)
{
    MMIO_WRITE(I2C_CTR_REG0, I2C_CTR_BASE_VALUE | I2C_CTR_FSM_RST);
    MMIO_WRITE(I2C_CTR_REG0, I2C_CTR_BASE_VALUE);

    MMIO_WRITE(I2C_FIFO_CONF_REG0,
               (MMIO_READ(I2C_FIFO_CONF_REG0) |
                I2C_FIFO_RX_FIFO_RST | I2C_FIFO_TX_FIFO_RST) |
               I2C_FIFO_PRT_EN);
    MMIO_WRITE(I2C_FIFO_CONF_REG0,
               (MMIO_READ(I2C_FIFO_CONF_REG0) &
                ~(I2C_FIFO_RX_FIFO_RST | I2C_FIFO_TX_FIFO_RST)) |
               I2C_FIFO_PRT_EN);
}

static void i2c_start_transaction(void)
{
    short_delay();
    MMIO_SET(I2C_CTR_REG0, I2C_CTR_TRANS_START);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_TRANS_START);
}

static int i2c_wait_for_complete(void)
{
    uint32_t int_raw;
    uint32_t timeout;

    for (timeout = 0; timeout < 2000U; timeout++) {
        int_raw = MMIO_READ(I2C_INT_RAW_REG0);

        if ((int_raw & I2C_INT_NACK_RAW) != 0U) {
            i2c_clear_interrupts();
            return DATABOOK_I2C_ERR_NACK;
        }
        if ((int_raw & I2C_INT_ARBITRATION_LOST_RAW) != 0U) {
            i2c_clear_interrupts();
            return DATABOOK_I2C_ERR_BUS;
        }
        if ((int_raw &
             (I2C_SCL_ST_TO_RAW | I2C_SCL_MAIN_ST_TO_RAW)) != 0U) {
            i2c_clear_interrupts();
            MMIO_WRITE(I2C_SCL_SP_CONF_REG0, MMIO_BIT(0) | (9U << 1));
            return DATABOOK_I2C_ERR_TIMEOUT;
        }
        if ((int_raw & I2C_INT_TIME_OUT_RAW) != 0U) {
            i2c_clear_interrupts();
            return DATABOOK_I2C_ERR_TIMEOUT;
        }
        if ((int_raw & I2C_INT_TRANS_COMPLETE_RAW) != 0U) {
            i2c_clear_interrupts();
            return DATABOOK_I2C_OK;
        }
        if ((timeout % 10U) == 0U) {
            vTaskDelay(1);
        }
    }

    printf("  I2C timeout, INT_RAW=0x%08" PRIx32 "\n",
           MMIO_READ(I2C_INT_RAW_REG0));
    i2c_clear_interrupts();
    return DATABOOK_I2C_ERR_TIMEOUT;
}

static void i2c0_route_pins(void)
{
    MMIO_WRITE(GPIO_PIN17_REG0, MMIO_READ(GPIO_PIN17_REG0) | MMIO_BIT(2));
    MMIO_WRITE(GPIO_PIN18_REG0, MMIO_READ(GPIO_PIN18_REG0) | MMIO_BIT(2));
    MMIO_SET(GPIO_ENABLE_W1TS_REG0, MMIO_BIT(17) | MMIO_BIT(18));

    MMIO_WRITE(IO_MUX_GPIO17_REG,
               (MMIO_READ(IO_MUX_GPIO17_REG) & ~(0x7U << 12)) | (1U << 12));
    MMIO_WRITE(IO_MUX_GPIO18_REG,
               (MMIO_READ(IO_MUX_GPIO18_REG) & ~(0x7U << 12)) | (1U << 12));

    MMIO_WRITE(GPIO_FUNC17_OUT_SEL_CFG_REG0,
               (MMIO_READ(GPIO_FUNC17_OUT_SEL_CFG_REG0) & ~0x1FFU) |
               I2CEXT0_SDA_OUT_IDX);
    MMIO_WRITE(GPIO_FUNC18_OUT_SEL_CFG_REG0,
               (MMIO_READ(GPIO_FUNC18_OUT_SEL_CFG_REG0) & ~0x1FFU) |
               I2CEXT0_SCL_OUT_IDX);

    MMIO_WRITE(GPIO_FUNC89_IN_SEL_CFG_REG0, 18U | MMIO_BIT(7));
    MMIO_WRITE(GPIO_FUNC90_IN_SEL_CFG_REG0, 17U | MMIO_BIT(7));
}

void databook_i2c_default_config(databook_i2c_dev_t *dev)
{
    dev->base = I2C0_BASE;
    dev->sda_gpio = 17;
    dev->scl_gpio = 18;
    dev->initialized = false;
}

int databook_i2c_init(databook_i2c_dev_t *dev)
{
    if (dev == NULL || dev->base != I2C0_BASE) {
        return -1;
    }

    MMIO_SET(SYSTEM_PERIP_CLK_EN0_REG0, I2C_EXT0_CLK_EN);
    MMIO_SET(SYSTEM_PERIP_RST_EN0_REG0, I2C_EXT0_CLK_EN);
    MMIO_CLR(SYSTEM_PERIP_RST_EN0_REG0, I2C_EXT0_CLK_EN);

    i2c0_route_pins();

    MMIO_WRITE(I2C_INT_CLR_REG0, 0xFFFFFU);
    MMIO_WRITE(I2C_CLK_CONF_REG0, MMIO_BIT(21));
    MMIO_WRITE(I2C_SCL_LOW_PERIOD_REG0, 127U);
    MMIO_WRITE(I2C_SCL_HIGH_PERIOD_REG0, 114U | (14U << 9));
    MMIO_WRITE(I2C_SDA_HOLD_REG0, 63U);
    MMIO_WRITE(I2C_SDA_SAMPLE_REG0, 127U);
    MMIO_WRITE(I2C_SCL_START_HOLD_REG0, 127U);
    MMIO_WRITE(I2C_SCL_RSTART_SETUP_REG0, 127U);
    MMIO_WRITE(I2C_SCL_STOP_HOLD_REG0, 127U);
    MMIO_WRITE(I2C_SCL_STOP_SETUP_REG0, 127U);
    MMIO_WRITE(I2C_TO_REG0, 16U | MMIO_BIT(5));
    MMIO_WRITE(I2C_SCL_ST_TIME_OUT_REG0, 23U);
    MMIO_WRITE(I2C_SCL_MAIN_ST_TIME_OUT_REG0, 23U);

    MMIO_WRITE(I2C_CTR_REG0, I2C_CTR_BASE_VALUE);

    MMIO_SET(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);
    MMIO_CLR(I2C_CTR_REG0, I2C_CTR_CONF_UPGATE);

    i2c_reset_fsm_and_fifo();
    dev->initialized = true;
    return 0;
}

uint32_t databook_i2c_dump_registers(const databook_i2c_dev_t *dev)
{
    uint32_t system_clk;
    uint32_t system_rst;
    uint32_t ctr_readback;

    if (dev == NULL || dev->base != I2C0_BASE) {
        return 0;
    }

    system_clk = MMIO_READ(SYSTEM_PERIP_CLK_EN0_REG0);
    system_rst = MMIO_READ(SYSTEM_PERIP_RST_EN0_REG0);

    printf("  CLK_WR_TEST before=0x%08" PRIx32 "\n", system_clk);
    MMIO_WRITE(SYSTEM_PERIP_CLK_EN0_REG0, system_clk | I2C_EXT0_CLK_EN);
    printf("  CLK_WR_TEST after =0x%08" PRIx32 "\n",
           MMIO_READ(SYSTEM_PERIP_CLK_EN0_REG0));
    printf("  RST_WR_TEST before=0x%08" PRIx32 "\n", system_rst);
    MMIO_WRITE(SYSTEM_PERIP_RST_EN0_REG0,
               (system_rst | I2C_EXT0_CLK_EN) & ~I2C_EXT0_CLK_EN);
    printf("  RST_WR_TEST after =0x%08" PRIx32 "\n",
           MMIO_READ(SYSTEM_PERIP_RST_EN0_REG0));

    MMIO_WRITE(I2C_CTR_REG0, 0xFFFFFFFFU);
    ctr_readback = MMIO_READ(I2C_CTR_REG0);
    printf("  CTR_WR_TEST       =0x%08" PRIx32 "\n", ctr_readback);
    MMIO_WRITE(I2C_CTR_REG0, I2C_CTR_BASE_VALUE);

    printf("I2C0_BASE = 0x%08" PRIx32 "\n", (uint32_t)dev->base);
    printf("  CTR      = 0x%08" PRIx32 "\n", MMIO_READ(I2C_CTR_REG0));
    printf("  FIFO_CONF= 0x%08" PRIx32 "\n", MMIO_READ(I2C_FIFO_CONF_REG0));
    printf("  FIFO_ST  = 0x%08" PRIx32 "\n", MMIO_READ(I2C_FIFO_ST_REG0));
    printf("  CLKDIV   = 0x%08" PRIx32 "\n", MMIO_READ(I2C_CLK_CONF_REG0));
    printf("  SYS_CLK  = 0x%08" PRIx32 "\n", MMIO_READ(SYSTEM_PERIP_CLK_EN0_REG0));
    printf("  SYS_RST  = 0x%08" PRIx32 "\n", MMIO_READ(SYSTEM_PERIP_RST_EN0_REG0));
    printf("  INT_RAW  = 0x%08" PRIx32 "\n", MMIO_READ(I2C_INT_RAW_REG0));
    printf("  SR       = 0x%08" PRIx32 "\n", MMIO_READ(I2C_SR_REG0));
    printf("  RX_CNT   = %" PRIu32 "\n",
           (MMIO_READ(I2C_SR_REG0) & I2C_SR_RXFIFO_CNT_MASK) >>
           I2C_SR_RXFIFO_CNT_SHIFT);

    return ctr_readback;
}

int databook_i2c_probe_address(const databook_i2c_dev_t *dev, uint8_t addr7)
{
    uint8_t addr_write;

    if (dev == NULL || dev->base != I2C0_BASE || !dev->initialized) {
        return 0;
    }
    if (addr7 == 0U || addr7 > 0x7FU) {
        return 0;
    }

    addr_write = (uint8_t)(addr7 << 1);

    i2c_reset_fsm_and_fifo();
    i2c_clear_interrupts();
    MMIO_WRITE(I2C_DATA_REG0, addr_write);

    MMIO_WRITE(I2C_COMD0_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
    MMIO_WRITE(I2C_COMD1_REG0, i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD2_REG0, i2c_cmd(I2C_CMD_STOP, 0, 0));
    MMIO_WRITE(I2C_COMD3_REG0, i2c_cmd(I2C_CMD_END, 0, 0));

    i2c_start_transaction();
    return i2c_wait_for_complete() == DATABOOK_I2C_OK ? 1 : 0;
}

int databook_i2c_write_reg8(const databook_i2c_dev_t *dev,
                            uint8_t addr7,
                            uint8_t reg,
                            uint8_t value)
{
    uint8_t addr_write;
    int result;

    if (dev == NULL || dev->base != I2C0_BASE || !dev->initialized) {
        return DATABOOK_I2C_ERR_NOT_READY;
    }
    if (addr7 == 0U || addr7 > 0x7FU) {
        return DATABOOK_I2C_ERR_INVALID_ARG;
    }

    addr_write = (uint8_t)(addr7 << 1);

    i2c_reset_fsm_and_fifo();
    i2c_clear_interrupts();
    MMIO_WRITE(I2C_DATA_REG0, addr_write);
    MMIO_WRITE(I2C_DATA_REG0, reg);
    MMIO_WRITE(I2C_DATA_REG0, value);

    MMIO_WRITE(I2C_COMD0_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
    MMIO_WRITE(I2C_COMD1_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD2_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD3_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD4_REG0, i2c_cmd(I2C_CMD_STOP, 0, 0));
    MMIO_WRITE(I2C_COMD5_REG0, i2c_cmd(I2C_CMD_END, 0, 0));

    i2c_start_transaction();
    result = i2c_wait_for_complete();
    return result;
}

int databook_i2c_read_reg8(const databook_i2c_dev_t *dev,
                           uint8_t addr7,
                           uint8_t reg,
                           uint8_t *value)
{
    uint8_t addr_write;
    uint8_t addr_read;
    uint32_t rx_count;
    int result;

    if (dev == NULL || dev->base != I2C0_BASE || !dev->initialized) {
        return DATABOOK_I2C_ERR_NOT_READY;
    }
    if (addr7 == 0U || addr7 > 0x7FU || value == NULL) {
        return DATABOOK_I2C_ERR_INVALID_ARG;
    }

    addr_write = (uint8_t)(addr7 << 1);
    addr_read = (uint8_t)(addr_write | 1U);

    i2c_reset_fsm_and_fifo();
    i2c_clear_interrupts();

    MMIO_WRITE(I2C_DATA_REG0, addr_write);
    MMIO_WRITE(I2C_DATA_REG0, reg);
    MMIO_WRITE(I2C_DATA_REG0, addr_read);

    MMIO_WRITE(I2C_COMD0_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
    MMIO_WRITE(I2C_COMD1_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD2_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD3_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
    MMIO_WRITE(I2C_COMD4_REG0,
               i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
    MMIO_WRITE(I2C_COMD5_REG0,
               i2c_cmd(I2C_CMD_READ, 1, I2C_CMD_ACK_VALUE));
    MMIO_WRITE(I2C_COMD6_REG0, i2c_cmd(I2C_CMD_STOP, 0, 0));
    MMIO_WRITE(I2C_COMD7_REG0, i2c_cmd(I2C_CMD_END, 0, 0));

    i2c_start_transaction();
    result = i2c_wait_for_complete();
    if (result != DATABOOK_I2C_OK) {
        return result;
    }

    rx_count = (MMIO_READ(I2C_SR_REG0) & I2C_SR_RXFIFO_CNT_MASK) >>
               I2C_SR_RXFIFO_CNT_SHIFT;
    if (rx_count == 0U) {
        return DATABOOK_I2C_ERR_RX_FIFO;
    }

    *value = (uint8_t)(MMIO_READ(I2C_DATA_REG0) & 0xFFU);
    return DATABOOK_I2C_OK;
}

size_t databook_i2c_scan(const databook_i2c_dev_t *dev,
                         databook_i2c_found_t *found,
                         size_t max_count)
{
    size_t count = 0;
    uint16_t addr;

    if (dev == NULL || found == NULL || max_count == 0U) {
        return 0;
    }

    for (addr = 1; addr <= 0x7FU; addr++) {
        if (databook_i2c_probe_address(dev, (uint8_t)addr)) {
            found[count].addr7 = (uint8_t)addr;
            found[count].addr_write = (uint8_t)(addr << 1);
            found[count].addr_read = (uint8_t)((addr << 1) | 1U);
            count++;
            if (count >= max_count) {
                break;
            }
        }
    }

    return count;
}
