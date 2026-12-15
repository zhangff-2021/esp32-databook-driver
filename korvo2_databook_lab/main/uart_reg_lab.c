#include <stdint.h>
#include <stdio.h>

#include "soc/gpio_sig_map.h"

#include "databook_uart.h"
#include "uart_reg_lab.h"

#define UART1_TX_GPIO 4
#define UART1_RX_GPIO 5

static databook_uart_dev_t s_sdk_uart;
static uint32_t s_loop_tick;
static uint32_t s_loop_count;

void uart_reg_lab_run(void)
{
    databook_uart_config_t config;

    databook_uart_default_config(&config);
    config.pin_mode = DATABOOK_UART_PIN_MODE_GPIO_MATRIX;
    config.tx_gpio = UART1_TX_GPIO;
    config.rx_gpio = UART1_RX_GPIO;
    config.tx_signal = U1TXD_OUT_IDX;
    config.rx_signal = U1RXD_IN_IDX;

    printf("\n[Lab 01] databook_uart SDK init call\n");
    printf("UART1: TX=GPIO%d, RX=GPIO%d, signal=%d\n",
           UART1_TX_GPIO, UART1_RX_GPIO, U1TXD_OUT_IDX);

    if (databook_uart_init(&s_sdk_uart, 1, &config) != 0) {
        printf("[UART_SDK] UART1 init failed\n");
        return;
    }

    databook_uart_dump(&s_sdk_uart);
    databook_uart_disable_interrupts(&s_sdk_uart);
    databook_uart_set_loopback(&s_sdk_uart, true);
    databook_uart_flush_rx_fifo(&s_sdk_uart);

    printf("Internal loopback enabled on UART1; no external wires needed.\n");
    printf("UART1 will send '6abc' twice, once per second.\n");
    printf("Expected RX bytes each round: 36 61 62 63.\n");
    printf("Loopback verification prints 2 rounds only.\n");

    printf("[UART_SDK] init done on UART1; RX poll active on UART1\n");
}

void uart_reg_lab_loopback_tick(void)
{
    uint32_t status;

    if (s_loop_count >= 2U) {
        return;
    }

    s_loop_tick++;
    if ((s_loop_tick % 100U) != 0U) {
        return;
    }

    status = databook_uart_status(&s_sdk_uart);
    printf("[UART1 LOOP] TX=6abc RXD=%u TXD=%u RXFIFO=%u\n",
           (unsigned int)((status >> 15) & 1U),
           (unsigned int)((status >> 31) & 1U),
           (unsigned int)databook_uart_rx_count(&s_sdk_uart));

    databook_uart_write_string(&s_sdk_uart, "6abc");
    s_loop_count++;
}

uint32_t uart_reg_lab_poll_rx(uint8_t *buffer, uint32_t max_count)
{
    return (uint32_t)databook_uart_read(&s_sdk_uart, buffer, (size_t)max_count);
}
