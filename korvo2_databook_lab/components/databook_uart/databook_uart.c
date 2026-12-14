#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "soc/soc.h"
#include "soc/reg_base.h"
#include "soc/gpio_reg.h"
#include "soc/gpio_sig_map.h"
#include "soc/io_mux_reg.h"
#include "soc/system_reg.h"
#include "soc/uart_pins.h"
#include "soc/uart_reg.h"

#include "mmio.h"
#include "databook_uart.h"

#define DATABOOK_UART_FIFO_LEN          128U
#define DATABOOK_UART_TX_SAFE_MAX       126U
#define DATABOOK_UART_INTR_ALL          0x7FFFFU

#define DATABOOK_UART_FIFO_OFFSET       0x00U
#define DATABOOK_UART_INT_RAW_OFFSET    0x04U
#define DATABOOK_UART_INT_ST_OFFSET     0x08U
#define DATABOOK_UART_INT_ENA_OFFSET    0x0cU
#define DATABOOK_UART_INT_CLR_OFFSET    0x10U
#define DATABOOK_UART_CLKDIV_OFFSET     0x14U
#define DATABOOK_UART_RX_FILT_OFFSET    0x18U
#define DATABOOK_UART_STATUS_OFFSET     0x1cU
#define DATABOOK_UART_CONF0_OFFSET      0x20U
#define DATABOOK_UART_CONF1_OFFSET      0x24U
#define DATABOOK_UART_MEM_CONF_OFFSET   0x60U
#define DATABOOK_UART_CLK_CONF_OFFSET   0x78U
#define DATABOOK_UART_DATE_OFFSET       0x7cU
#define DATABOOK_UART_ID_OFFSET         0x80U

#define DATABOOK_UART_CLKDIV_MASK       0x00000FFFU
#define DATABOOK_UART_CLKDIV_FRAG_MASK  0x0000000FU
#define DATABOOK_UART_CLKDIV_FRAG_SHIFT 20U

#define DATABOOK_UART_CONF0_PARITY_BIT  0U
#define DATABOOK_UART_CONF0_PARITY_EN   1U
#define DATABOOK_UART_CONF0_DATA_BITS   2U
#define DATABOOK_UART_CONF0_STOP_BITS   4U
#define DATABOOK_UART_CONF0_RXFIFO_RST  17U
#define DATABOOK_UART_CONF0_TXFIFO_RST  18U
#define DATABOOK_UART_CONF0_LOOPBACK    14U
#define DATABOOK_UART_CONF0_CLK_EN      25U

#define DATABOOK_UART_CLK_SCLK_SEL      20U
#define DATABOOK_UART_CLK_SCLK_EN       22U
#define DATABOOK_UART_CLK_RST_CORE      23U
#define DATABOOK_UART_CLK_SCLK_SEL_MASK (0x3U << DATABOOK_UART_CLK_SCLK_SEL)
#define DATABOOK_UART_CLK_SCLK_EN_MASK  MMIO_BIT(DATABOOK_UART_CLK_SCLK_EN)

#define DATABOOK_UART_PIN_INPUT_ENABLE  2U

static uintptr_t reg_addr(const databook_uart_dev_t *dev, uint32_t offset)
{
    return dev->base + (uintptr_t)offset;
}

static uint32_t reg_read(const databook_uart_dev_t *dev, uint32_t offset)
{
    return MMIO_READ(reg_addr(dev, offset));
}

static void reg_write(const databook_uart_dev_t *dev,
                      uint32_t offset,
                      uint32_t value)
{
    MMIO_WRITE(reg_addr(dev, offset), value);
}

static void reg_modify(const databook_uart_dev_t *dev,
                       uint32_t offset,
                       uint32_t mask,
                       uint32_t value)
{
    uint32_t current = reg_read(dev, offset);

    reg_write(dev, offset, (current & ~mask) | (value & mask));
}

static void reg_write_masked(uintptr_t addr, uint32_t mask, uint32_t value)
{
    MMIO_WRITE(addr, (MMIO_READ(addr) & ~mask) | (value & mask));
}

static uintptr_t uart_base(int uart_num)
{
    switch (uart_num) {
    case 0:
        return DR_REG_UART_BASE;
    case 1:
        return DR_REG_UART1_BASE;
    case 2:
        return DR_REG_UART2_BASE;
    default:
        return 0U;
    }
}

static uint32_t system_clk_mask(int uart_num)
{
    switch (uart_num) {
    case 0:
        return SYSTEM_UART_CLK_EN;
    case 1:
        return SYSTEM_UART1_CLK_EN;
    case 2:
        return SYSTEM_UART2_CLK_EN;
    default:
        return 0U;
    }
}

static uint32_t system_rst_mask(int uart_num)
{
    switch (uart_num) {
    case 0:
        return SYSTEM_UART_RST;
    case 1:
        return SYSTEM_UART1_RST;
    case 2:
        return SYSTEM_UART2_RST;
    default:
        return 0U;
    }
}

static uint32_t gpio_out_sel_reg(int gpio)
{
    return GPIO_FUNC0_OUT_SEL_CFG_REG + (uint32_t)gpio * 4U;
}

static uint32_t gpio_input_reg(int gpio)
{
    return GPIO_PIN0_REG + (uint32_t)gpio * 4U;
}

static uint32_t gpio_in_sel_reg(int signal)
{
    return GPIO_FUNC0_IN_SEL_CFG_REG + (uint32_t)signal * 4U;
}

void databook_uart_default_config(databook_uart_config_t *config)
{
    if (config == NULL) {
        return;
    }

    memset(config, 0, sizeof(*config));
    config->baud_rate = 115200U;
    config->sclk = DATABOOK_UART_SCLK_APB;
    config->source_clk_hz = 80000000U;
    config->data_bits = DATABOOK_UART_DATA_BITS_8;
    config->stop_bits = DATABOOK_UART_STOP_BITS_1;
    config->parity = DATABOOK_UART_PARITY_DISABLE;
    config->pin_mode = DATABOOK_UART_PIN_MODE_UART0_DEFAULT;
    config->tx_gpio = U0TXD_GPIO_NUM;
    config->rx_gpio = U0RXD_GPIO_NUM;
    config->tx_signal = U0TXD_OUT_IDX;
    config->rx_signal = U0RXD_IN_IDX;
}

static void set_baudrate(const databook_uart_dev_t *dev,
                         uint32_t baud_rate,
                         uint32_t source_clk_hz)
{
    const uint32_t max_div = DATABOOK_UART_CLKDIV_MASK;
    uint32_t sclk_div = (source_clk_hz + max_div * baud_rate - 1U) /
                        (max_div * baud_rate);
    uint32_t clk_div = (source_clk_hz << 4) / (baud_rate * sclk_div);
    uint32_t clkdiv_value = (clk_div >> 4) & DATABOOK_UART_CLKDIV_MASK;
    uint32_t frag_value = (clk_div & DATABOOK_UART_CLKDIV_FRAG_MASK) <<
                          DATABOOK_UART_CLKDIV_FRAG_SHIFT;

    if (sclk_div == 0U) {
        sclk_div = 1U;
    }
    sclk_div -= 1U;

    reg_write(dev, DATABOOK_UART_CLKDIV_OFFSET, clkdiv_value | frag_value);
    reg_modify(dev, DATABOOK_UART_CLK_CONF_OFFSET,
               0x000000FFU << 12U,
               (sclk_div & 0xFFU) << 12U);
}

int databook_uart_init(databook_uart_dev_t *dev, int uart_num,
                       const databook_uart_config_t *config)
{
    uintptr_t base;
    uint32_t clk_mask;
    uint32_t rst_mask;
    uint32_t conf0;

    if ((dev == NULL) || (config == NULL)) {
        return -1;
    }

    base = uart_base(uart_num);
    clk_mask = system_clk_mask(uart_num);
    rst_mask = system_rst_mask(uart_num);
    if ((base == 0U) || (clk_mask == 0U) || (rst_mask == 0U) ||
        (config->baud_rate == 0U) || (config->source_clk_hz == 0U)) {
        return -1;
    }

    dev->base = base;
    dev->source_clk_hz = config->source_clk_hz;
    dev->initialized = false;

    MMIO_SET(SYSTEM_PERIP_CLK_EN0_REG, clk_mask);
    MMIO_SET(SYSTEM_PERIP_RST_EN0_REG, rst_mask);
    MMIO_CLR(SYSTEM_PERIP_RST_EN0_REG, rst_mask);

    MMIO_SET(gpio_input_reg(config->tx_gpio),
             MMIO_BIT(DATABOOK_UART_PIN_INPUT_ENABLE));
    MMIO_SET(gpio_input_reg(config->rx_gpio),
             MMIO_BIT(DATABOOK_UART_PIN_INPUT_ENABLE));
    MMIO_SET(GPIO_ENABLE_W1TS_REG,
             MMIO_BIT(config->tx_gpio) | MMIO_BIT(config->rx_gpio));

    if ((uart_num == 0) &&
        (config->pin_mode == DATABOOK_UART_PIN_MODE_UART0_DEFAULT)) {
        reg_write_masked(IO_MUX_GPIO43_REG,
                         0x7U << 12,
                         (uint32_t)FUNC_U0TXD_U0TXD << 12);
        reg_write_masked(IO_MUX_GPIO44_REG,
                         0x7U << 12,
                         (uint32_t)FUNC_U0RXD_U0RXD << 12);
    } else {
        MMIO_WRITE(gpio_out_sel_reg(config->tx_gpio),
                   (MMIO_READ(gpio_out_sel_reg(config->tx_gpio)) & ~0x1FFU) |
                   (uint32_t)config->tx_signal);
        MMIO_WRITE(gpio_in_sel_reg(config->rx_signal),
                   (MMIO_READ(gpio_in_sel_reg(config->rx_signal)) & ~0x7FU) |
                   MMIO_BIT(7) | (uint32_t)config->rx_gpio);
    }

    reg_write(dev, DATABOOK_UART_INT_ENA_OFFSET, 0U);
    reg_write(dev, DATABOOK_UART_INT_CLR_OFFSET, DATABOOK_UART_INTR_ALL);

    reg_modify(dev, DATABOOK_UART_CLK_CONF_OFFSET,
               DATABOOK_UART_CLK_SCLK_SEL_MASK |
               DATABOOK_UART_CLK_SCLK_EN_MASK,
               ((uint32_t)config->sclk << DATABOOK_UART_CLK_SCLK_SEL) |
               MMIO_BIT(DATABOOK_UART_CLK_SCLK_EN));
    set_baudrate(dev, config->baud_rate, config->source_clk_hz);

    conf0 = ((uint32_t)config->parity << DATABOOK_UART_CONF0_PARITY_BIT) |
            (((config->parity != DATABOOK_UART_PARITY_DISABLE) ? 1U : 0U)
             << DATABOOK_UART_CONF0_PARITY_EN) |
            ((uint32_t)config->data_bits << DATABOOK_UART_CONF0_DATA_BITS) |
            ((uint32_t)config->stop_bits << DATABOOK_UART_CONF0_STOP_BITS) |
            MMIO_BIT(DATABOOK_UART_CONF0_CLK_EN);

    reg_write(dev, DATABOOK_UART_CONF0_OFFSET,
              conf0 | MMIO_BIT(DATABOOK_UART_CONF0_RXFIFO_RST) |
              MMIO_BIT(DATABOOK_UART_CONF0_TXFIFO_RST));
    reg_write(dev, DATABOOK_UART_CONF0_OFFSET, conf0);

    reg_modify(dev, DATABOOK_UART_CLK_CONF_OFFSET,
               MMIO_BIT(DATABOOK_UART_CLK_RST_CORE), 0U);

    dev->initialized = true;
    return 0;
}

uint32_t databook_uart_rx_count(const databook_uart_dev_t *dev)
{
    return MMIO_GET_BITS(reg_read(dev, DATABOOK_UART_STATUS_OFFSET), 0, 9);
}

uint32_t databook_uart_tx_count(const databook_uart_dev_t *dev)
{
    return MMIO_GET_BITS(reg_read(dev, DATABOOK_UART_STATUS_OFFSET), 16, 25);
}

uint32_t databook_uart_status(const databook_uart_dev_t *dev)
{
    return reg_read(dev, DATABOOK_UART_STATUS_OFFSET);
}

uint32_t databook_uart_get_baudrate(const databook_uart_dev_t *dev)
{
    uint32_t clkdiv = reg_read(dev, DATABOOK_UART_CLKDIV_OFFSET);
    uint32_t integer = clkdiv & DATABOOK_UART_CLKDIV_MASK;
    uint32_t frag = (clkdiv >> DATABOOK_UART_CLKDIV_FRAG_SHIFT) &
                    DATABOOK_UART_CLKDIV_FRAG_MASK;
    uint32_t sclk_div_num =
        MMIO_GET_BITS(reg_read(dev, DATABOOK_UART_CLK_CONF_OFFSET), 12, 19);
    uint64_t divider = (((uint64_t)integer << 4) | frag) * (sclk_div_num + 1U);

    if (divider == 0U) {
        return 0U;
    }
    return (uint32_t)(((uint64_t)dev->source_clk_hz << 4) / divider);
}

void databook_uart_dump(const databook_uart_dev_t *dev)
{
    uint32_t status = reg_read(dev, DATABOOK_UART_STATUS_OFFSET);

    printf("\nUART register dump from databook_uart SDK:\n");
    printf("  UART_BASE = 0x%08" PRIx32 "\n", (uint32_t)dev->base);
    printf("  FIFO      @+0x00 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_FIFO_OFFSET));
    printf("  INT_RAW   @+0x04 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_INT_RAW_OFFSET));
    printf("  INT_ST    @+0x08 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_INT_ST_OFFSET));
    printf("  INT_ENA   @+0x0c = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_INT_ENA_OFFSET));
    printf("  INT_CLR   @+0x10 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_INT_CLR_OFFSET));
    printf("  CLKDIV    @+0x14 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_CLKDIV_OFFSET));
    printf("  RX_FILT   @+0x18 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_RX_FILT_OFFSET));
    printf("  STATUS    @+0x1c = 0x%08" PRIx32 "\n", status);
    printf("  CONF0     @+0x20 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_CONF0_OFFSET));
    printf("  CONF1     @+0x24 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_CONF1_OFFSET));
    printf("  MEM_CONF  @+0x60 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_MEM_CONF_OFFSET));
    printf("  CLK_CONF  @+0x78 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_CLK_CONF_OFFSET));
    printf("  DATE      @+0x7c = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_DATE_OFFSET));
    printf("  ID        @+0x80 = 0x%08" PRIx32 "\n", reg_read(dev, DATABOOK_UART_ID_OFFSET));

    printf("\nSTATUS fields:\n");
    printf("  RXFIFO_CNT = %u\n", (unsigned int)databook_uart_rx_count(dev));
    printf("  TXFIFO_CNT = %u\n", (unsigned int)databook_uart_tx_count(dev));
    printf("  RXD level  = %u\n", (unsigned int)((status >> 15) & 1U));
    printf("  TXD level  = %u\n", (unsigned int)((status >> 31) & 1U));
    printf("  Baudrate   = %u\n", (unsigned int)databook_uart_get_baudrate(dev));
}

void databook_uart_disable_interrupts(const databook_uart_dev_t *dev)
{
    printf("UART INT_ENA before=%08" PRIx32 "\n",
           reg_read(dev, DATABOOK_UART_INT_ENA_OFFSET));

    reg_write(dev, DATABOOK_UART_INT_ENA_OFFSET, 0U);
    reg_write(dev, DATABOOK_UART_INT_CLR_OFFSET, DATABOOK_UART_INTR_ALL);

    printf("UART INT_ENA after =%08" PRIx32 "\n",
           reg_read(dev, DATABOOK_UART_INT_ENA_OFFSET));
}

void databook_uart_flush_rx_fifo(const databook_uart_dev_t *dev)
{
    uintptr_t conf0 = reg_addr(dev, DATABOOK_UART_CONF0_OFFSET);
    uint32_t reset_mask = MMIO_BIT(DATABOOK_UART_CONF0_RXFIFO_RST);

    MMIO_SET(conf0, reset_mask);
    MMIO_CLR(conf0, reset_mask);

    while (databook_uart_rx_count(dev) > 0U) {
        (void)reg_read(dev, DATABOOK_UART_FIFO_OFFSET);
    }
}

void databook_uart_set_loopback(const databook_uart_dev_t *dev, bool enable)
{
    if (enable) {
        MMIO_SET(reg_addr(dev, DATABOOK_UART_CONF0_OFFSET),
                 MMIO_BIT(DATABOOK_UART_CONF0_LOOPBACK));
    } else {
        MMIO_CLR(reg_addr(dev, DATABOOK_UART_CONF0_OFFSET),
                 MMIO_BIT(DATABOOK_UART_CONF0_LOOPBACK));
    }
}

static void wait_tx_space(const databook_uart_dev_t *dev)
{
    for (uint32_t retry = 0; retry < 100000U; retry++) {
        if (databook_uart_tx_count(dev) < DATABOOK_UART_TX_SAFE_MAX) {
            return;
        }
    }
}

size_t databook_uart_write(const databook_uart_dev_t *dev,
                           const uint8_t *data,
                           size_t length)
{
    size_t written = 0;

    if ((dev == NULL) || (data == NULL) || !dev->initialized) {
        return 0;
    }

    while (written < length) {
        wait_tx_space(dev);
        reg_write(dev, DATABOOK_UART_FIFO_OFFSET, data[written]);
        written++;
    }

    return written;
}

size_t databook_uart_read(const databook_uart_dev_t *dev,
                          uint8_t *data,
                          size_t max_length)
{
    size_t count = 0;

    if ((dev == NULL) || (data == NULL) || !dev->initialized) {
        return 0;
    }

    while ((count < max_length) && (databook_uart_rx_count(dev) > 0U)) {
        data[count] = (uint8_t)reg_read(dev, DATABOOK_UART_FIFO_OFFSET);
        count++;
    }

    return count;
}

size_t databook_uart_write_string(const databook_uart_dev_t *dev,
                                  const char *text)
{
    size_t count = 0;

    if ((dev == NULL) || (text == NULL) || !dev->initialized) {
        return 0;
    }

    while (text[count] != '\0') {
        wait_tx_space(dev);
        reg_write(dev, DATABOOK_UART_FIFO_OFFSET, (uint8_t)text[count]);
        count++;
    }

    return count;
}
