#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

#include "soc/soc.h"
#include "soc/reg_base.h"

#include "mmio.h"
#include "uart_reg_lab.h"

#define UART0_BASE       (DR_REG_UART_BASE)

#define UART_FIFO_REG0        (UART0_BASE + 0x00)
#define UART_INT_RAW_REG0     (UART0_BASE + 0x04)
#define UART_INT_ST_REG0      (UART0_BASE + 0x08)
#define UART_INT_ENA_REG0     (UART0_BASE + 0x0c)
#define UART_INT_CLR_REG0     (UART0_BASE + 0x10)
#define UART_CLKDIV_REG0      (UART0_BASE + 0x14)
#define UART_RX_FILT_REG0     (UART0_BASE + 0x18)
#define UART_STATUS_REG0      (UART0_BASE + 0x1c)
#define UART_CONF0_REG0       (UART0_BASE + 0x20)
#define UART_CONF1_REG0       (UART0_BASE + 0x24)
#define UART_MEM_CONF_REG0    (UART0_BASE + 0x60)
#define UART_CLK_CONF_REG0    (UART0_BASE + 0x78)
#define UART_DATE_REG0        (UART0_BASE + 0x7c)
#define UART_ID_REG0          (UART0_BASE + 0x80)

static uint32_t uart0_tx_fifo_count(void)
{
    return MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 16, 25);
}

static uint32_t uart0_rx_fifo_count(void)
{
    return MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 0, 9);
}

static void uart0_register_dump(void)
{
    printf("\nUART0 register dump from ESP32-S3 SoC headers:\n");
    printf("  UART0_BASE       = 0x%08" PRIx32 "\n", (uint32_t)UART0_BASE);
    printf("  FIFO       @+0x00 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_FIFO_REG0));
    printf("  INT_RAW    @+0x04 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_INT_RAW_REG0));
    printf("  INT_ST     @+0x08 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_INT_ST_REG0));
    printf("  INT_ENA    @+0x0c = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_INT_ENA_REG0));
    printf("  INT_CLR    @+0x10 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_INT_CLR_REG0));
    printf("  CLKDIV     @+0x14 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_CLKDIV_REG0));
    printf("  RX_FILT    @+0x18 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_RX_FILT_REG0));
    printf("  STATUS     @+0x1c = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_STATUS_REG0));
    printf("  CONF0      @+0x20 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_CONF0_REG0));
    printf("  CONF1      @+0x24 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_CONF1_REG0));
    printf("  MEM_CONF   @+0x60 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_MEM_CONF_REG0));
    printf("  CLK_CONF   @+0x78 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_CLK_CONF_REG0));
    printf("  DATE       @+0x7c = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_DATE_REG0));
    printf("  ID         @+0x80 = 0x%08" PRIx32 "\n", (uint32_t)MMIO_READ(UART_ID_REG0));

    printf("\nHow to read STATUS register:\n");
    printf("  RXFIFO_CNT = %u\n",
           (unsigned int)MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 0, 9));
    printf("  TXFIFO_CNT = %u\n",
           (unsigned int)MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 16, 25));
    printf("  RXD level  = %u\n",
           (unsigned int)((MMIO_READ(UART_STATUS_REG0) >> 15) & 1U));
    printf("  TXD level  = %u\n",
           (unsigned int)((MMIO_READ(UART_STATUS_REG0) >> 31) & 1U));
}

static void uart0_wait_tx_space(void)
{
    for (uint32_t retry = 0; retry < 100000U; retry++) {
        if (uart0_tx_fifo_count() < 126U) {
            return;
        }
    }
}

static void uart0_putc_reg(uint8_t ch)
{
    uart0_wait_tx_space();
    MMIO_WRITE(UART_FIFO_REG0, ch);
}

static void uart0_puts_reg(const char *text)
{
    while (*text != '\0') {
        uart0_putc_reg((uint8_t)*text);
        text++;
    }
}

static void uart0_flush_rx_fifo(void)
{
    MMIO_SET(UART_CONF0_REG0, MMIO_BIT(17));
    MMIO_CLR(UART_CONF0_REG0, MMIO_BIT(17));

    while (uart0_rx_fifo_count() > 0U) {
        (void)MMIO_READ(UART_FIFO_REG0);
    }
}

static void uart0_disable_all_interrupts(void)
{
    printf("UART0 INT_ENA before=%08" PRIx32 "\n",
           (uint32_t)MMIO_READ(UART_INT_ENA_REG0));

    MMIO_WRITE(UART_INT_ENA_REG0, 0U);
    MMIO_WRITE(UART_INT_CLR_REG0, 0xFFFFFU);

    printf("UART0 INT_ENA after =%08" PRIx32 "\n",
           (uint32_t)MMIO_READ(UART_INT_ENA_REG0));
}

void uart_reg_lab_run(void)
{
    uart0_register_dump();
    uart0_disable_all_interrupts();
    uart0_flush_rx_fifo();

    printf("\n[Lab 01] UART RX polling is active.\n");
    printf("Type ASCII in monitor. '6' should print byte=0x36.\n");
    uart0_puts_reg("[UART_REG_LAB] setup done\r\n");
}

uint32_t uart_reg_lab_poll_rx(uint8_t *buffer, uint32_t max_count)
{
    uint32_t count = 0;

    while ((count < max_count) && (uart0_rx_fifo_count() > 0U)) {
        buffer[count] = (uint8_t)MMIO_READ(UART_FIFO_REG0);
        count++;
    }

    return count;
}
