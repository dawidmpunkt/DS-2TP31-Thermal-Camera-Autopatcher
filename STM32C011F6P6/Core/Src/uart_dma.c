/*
 * uart_dma.c
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#include "uart_dma.h"
#include "debug.h"
#include "main.h"
#include <string.h>

#define DMA_RX_BUF_SIZE 256

extern UART_HandleTypeDef huart1; // Camera UART

static uint8_t dma_rx_buf[DMA_RX_BUF_SIZE];
static volatile uint16_t dma_rx_head = 0;

void UART_DMA_Flush(void)
{
    // Move the read head to the current write position
    uint16_t dma_tail = DMA_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);
    dma_rx_head = dma_tail;
    dbg_printf("[UART_DMA] RX buffer flushed\n");
}

void UART_DMA_Init(UART_HandleTypeDef *huart)
{
    // Start circular DMA reception
    HAL_UART_Receive_DMA(huart, dma_rx_buf, DMA_RX_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT); // Disable half-transfer interrupt
    dbg_printf("[UART_DMA] Initialized DMA RX buffer (%d bytes)\n", DMA_RX_BUF_SIZE);
}

uint16_t UART_DMA_Available(void)
{
    uint16_t dma_tail = DMA_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);
    return (dma_tail >= dma_rx_head) ?
           (dma_tail - dma_rx_head) :
           (DMA_RX_BUF_SIZE + dma_tail - dma_rx_head);
}

uint8_t UART_DMA_ReadByte(void)
{
    uint8_t ch = dma_rx_buf[dma_rx_head];
    dma_rx_head = (dma_rx_head + 1) % DMA_RX_BUF_SIZE;
    return ch;
}

int UART_DMA_WaitFor(const char *pattern, uint32_t timeout_ms, uint8_t log_enabled)
{
    char match_buf[128] = {0};
   // uint16_t match_len = strlen(pattern);
    uint32_t start = HAL_GetTick();

    uint16_t buf_pos = 0;

    while ((HAL_GetTick() - start) < timeout_ms) {
        while (UART_DMA_Available() > 0) {
            uint8_t ch = UART_DMA_ReadByte();

            if (log_enabled) {
                if (ch >= 32 && ch <= 126)
                    dbg_printf("%c", ch);
                else
                    dbg_printf("\\x%02X", ch);
            }

            // Shift buffer to fit new char
            if (buf_pos < sizeof(match_buf) - 1)
                match_buf[buf_pos++] = ch;
            else {
                memmove(match_buf, match_buf + 1, sizeof(match_buf) - 2);
                match_buf[sizeof(match_buf) - 2] = ch;
            }

            match_buf[buf_pos] = '\0';

            if (strstr(match_buf, pattern) != NULL) {
                if (log_enabled) dbg_printf("\n[UART_DMA] Pattern found: %s\n", pattern);
                return 1;
            }
        }
    }
    if (log_enabled) dbg_printf("\n[UART_DMA] Timeout waiting for: %s\n", pattern);
    return 0;
}
