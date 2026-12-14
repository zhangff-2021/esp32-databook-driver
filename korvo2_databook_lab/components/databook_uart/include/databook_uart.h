#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DATABOOK_UART_SCLK_APB = 1,
    DATABOOK_UART_SCLK_RTC = 2,
    DATABOOK_UART_SCLK_XTAL = 3,
} databook_uart_sclk_t;

typedef enum {
    DATABOOK_UART_DATA_BITS_5 = 0,
    DATABOOK_UART_DATA_BITS_6 = 1,
    DATABOOK_UART_DATA_BITS_7 = 2,
    DATABOOK_UART_DATA_BITS_8 = 3,
} databook_uart_data_bits_t;

typedef enum {
    DATABOOK_UART_STOP_BITS_1 = 1,
    DATABOOK_UART_STOP_BITS_1_5 = 2,
    DATABOOK_UART_STOP_BITS_2 = 3,
} databook_uart_stop_bits_t;

typedef enum {
    DATABOOK_UART_PARITY_DISABLE = 0,
    DATABOOK_UART_PARITY_EVEN = 1,
    DATABOOK_UART_PARITY_ODD = 2,
} databook_uart_parity_t;

typedef enum {
    DATABOOK_UART_PIN_MODE_UART0_DEFAULT = 0,
    DATABOOK_UART_PIN_MODE_GPIO_MATRIX = 1,
} databook_uart_pin_mode_t;

typedef struct {
    uint32_t baud_rate;
    databook_uart_sclk_t sclk;
    uint32_t source_clk_hz;
    databook_uart_data_bits_t data_bits;
    databook_uart_stop_bits_t stop_bits;
    databook_uart_parity_t parity;
    databook_uart_pin_mode_t pin_mode;
    int tx_gpio;
    int rx_gpio;
    int tx_signal;
    int rx_signal;
} databook_uart_config_t;

typedef struct {
    uintptr_t base;
    uint32_t source_clk_hz;
    bool initialized;
} databook_uart_dev_t;

void databook_uart_default_config(databook_uart_config_t *config);
int databook_uart_init(databook_uart_dev_t *dev, int uart_num,
                       const databook_uart_config_t *config);

uint32_t databook_uart_rx_count(const databook_uart_dev_t *dev);
uint32_t databook_uart_tx_count(const databook_uart_dev_t *dev);
uint32_t databook_uart_status(const databook_uart_dev_t *dev);
uint32_t databook_uart_get_baudrate(const databook_uart_dev_t *dev);

void databook_uart_dump(const databook_uart_dev_t *dev);
void databook_uart_disable_interrupts(const databook_uart_dev_t *dev);
void databook_uart_flush_rx_fifo(const databook_uart_dev_t *dev);
void databook_uart_set_loopback(const databook_uart_dev_t *dev, bool enable);

size_t databook_uart_write(const databook_uart_dev_t *dev,
                           const uint8_t *data,
                           size_t length);
size_t databook_uart_read(const databook_uart_dev_t *dev,
                          uint8_t *data,
                          size_t max_length);
size_t databook_uart_write_string(const databook_uart_dev_t *dev,
                                  const char *text);

#ifdef __cplusplus
}
#endif
