#pragma once

#include <stdint.h>

void uart_reg_lab_run(void);
void uart_reg_lab_loopback_tick(void);
uint32_t uart_reg_lab_poll_rx(uint8_t *buffer, uint32_t max_count);
