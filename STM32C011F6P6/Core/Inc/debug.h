/*
 * debug.h
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#ifndef DEBUG_H
#define DEBUG_H

#include "stm32c0xx_hal.h"
#include <stdarg.h>
#include <stdio.h>

void Debug_Init(UART_HandleTypeDef *huart);
void dbg_printf(const char *fmt, ...);

#endif
