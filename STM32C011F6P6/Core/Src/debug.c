/*
 * debug.c
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#include "debug.h"

static UART_HandleTypeDef *dbg_uart = NULL;

void Debug_Init(UART_HandleTypeDef *huart) {
    dbg_uart = huart;
}

void dbg_printf(const char *fmt, ...) {
    if (!dbg_uart) return;

    char buf[128];
    va_list args;
    va_start(args, fmt);
    int dbg_len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (dbg_len > 0) {
        HAL_UART_Transmit(dbg_uart, (uint8_t*)buf, dbg_len, HAL_MAX_DELAY);
    }
}
