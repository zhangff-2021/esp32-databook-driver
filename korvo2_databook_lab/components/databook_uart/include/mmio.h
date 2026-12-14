#pragma once

#include <stdint.h>

#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

#define MMIO_READ(addr)          MMIO32(addr)
#define MMIO_WRITE(addr, value)  (MMIO32(addr) = (uint32_t)(value))
#define MMIO_SET(addr, mask)     MMIO_WRITE((addr), MMIO_READ(addr) | (uint32_t)(mask))
#define MMIO_CLR(addr, mask)     MMIO_WRITE((addr), MMIO_READ(addr) & ~(uint32_t)(mask))

#define MMIO_BIT(n)              (1UL << (n))
#define MMIO_BITS(start, end)    (((1UL << ((end) - (start) + 1UL)) - 1UL) << (start))
#define MMIO_GET_BITS(value, start, end) \
    (((value) >> (start)) & ((1UL << ((end) - (start) + 1UL)) - 1UL))
