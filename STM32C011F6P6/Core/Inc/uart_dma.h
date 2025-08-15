/*
 * uart_dma.h
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#ifndef UART_DMA_H
#define UART_DMA_H

#include "stm32c0xx_hal.h"

void UART_DMA_Init(UART_HandleTypeDef *huart);
int UART_DMA_WaitFor(const char *pattern, uint32_t timeout_ms, uint8_t log_enabled);
void UART_DMA_Flush(void);

uint16_t UART_DMA_Available(void);
uint8_t UART_DMA_ReadByte(void);

#endif
