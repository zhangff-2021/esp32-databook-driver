#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "uart_reg_lab.h"
#include "i2c_reg_scan.h"

static void delay_ms(uint32_t milliseconds)
{
    vTaskDelay(pdMS_TO_TICKS(milliseconds));
}

static void print_header(void)
{
    printf("\n========================================\n");
    printf(" ESP32-S3-Korvo-2 Databook Lab\n");
    printf(" register-level, no peripheral driver API\n");
    printf("========================================\n");
}

static void print_lab_plan(void)
{
    printf("\nRecommended lab order:\n");
    printf("  Lab 00  Register access basics\n");
    printf("  Lab 01  UART TX/RX by registers\n");
    printf("  Lab 02  I2C scan by registers\n");
    printf("  Lab 03  ES8311 ID read by I2C\n");
    printf("  Lab 04  I2S sine output by registers\n");
    printf("  Lab 05  ES8311 configuration\n");
    printf("  Lab 06  Oscilloscope verification\n");
    printf("  Lab 07  Speaker output\n");
}

static void print_board_signals(void)
{
    printf("\nKorvo-2 V3.1 key signals:\n");
    printf("  I2C SCL      GPIO18\n");
    printf("  I2C SDA      GPIO17\n");
    printf("  I2S MCLK     GPIO16\n");
    printf("  I2S SCLK     GPIO9\n");
    printf("  I2S LRCK     GPIO45\n");
    printf("  I2S DOUT     GPIO8  -> ES8311 DSDIN\n");
    printf("  PA_CTRL      GPIO48\n");
}

void app_main(void)
{
    uint8_t rx_buffer[64];

    print_header();
    print_lab_plan();
    print_board_signals();

    uart_reg_lab_run();
    i2c_reg_scan_run();

    printf("\n[Lab 01] UART1 RX poll active; loopback stops after 2 rounds.\n");
    printf("UART1 RX bytes are printed here through UART0 console.\n");

    while (1) {
        uart_reg_lab_loopback_tick();
        uint32_t count = uart_reg_lab_poll_rx(rx_buffer, sizeof(rx_buffer));

        for (uint32_t index = 0; index < count; index++) {
            printf("[RX] byte=0x%02" PRIx8 "\n", rx_buffer[index]);
        }

        delay_ms(10);
    }
}
